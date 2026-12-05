package app.clover.shell

import android.Manifest
import android.content.Context
import android.content.pm.PackageManager
import android.net.nsd.NsdManager
import android.net.nsd.NsdServiceInfo
import android.net.wifi.WifiManager
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.view.View
import android.view.WindowManager
import android.webkit.PermissionRequest
import android.webkit.WebChromeClient
import android.webkit.WebResourceError
import android.webkit.WebResourceRequest
import android.webkit.WebView
import android.webkit.WebViewClient
import android.webkit.JavascriptInterface
import android.content.Intent
import android.net.Uri
import androidx.activity.result.contract.ActivityResultContracts
import android.widget.Button
import android.widget.EditText
import android.widget.TextView
import androidx.appcompat.app.AppCompatActivity
import androidx.core.app.ActivityCompat
import androidx.core.content.ContextCompat

/**
 * cLOVER app, the Android shell. One job: load the app the machine serves, from the machine,
 * with the microphone permission a plain browser will not grant on a http:// address.
 * Nothing of the page lives in this app, so it never goes stale.
 */
class MainActivity : AppCompatActivity() {
    private lateinit var web: WebView
    private lateinit var finder: View
    private lateinit var status: TextView
    private lateinit var addr: EditText
    private val main = Handler(Looper.getMainLooper())
    private var nsd: NsdManager? = null
    private var discovery: NsdManager.DiscoveryListener? = null
    private var multicast: WifiManager.MulticastLock? = null
    private var pendingMic: PermissionRequest? = null
    private var loaded = false
    private var host: String? = null
    private lateinit var scene: SceneSupport
    private var fileCb: android.webkit.ValueCallback<Array<Uri>>? = null
    private val pickFiles = registerForActivityResult(ActivityResultContracts.StartActivityForResult()) { r ->
        fileCb?.onReceiveValue(WebChromeClient.FileChooserParams.parseResult(r.resultCode, r.data)); fileCb = null
    }
    private var signInDone: (() -> Unit)? = null
    private val signInFlow = registerForActivityResult(ActivityResultContracts.StartActivityForResult()) { signInDone?.invoke(); signInDone = null }
    private var fullView: View? = null; private var fullCb: WebChromeClient.CustomViewCallback? = null
    private val pickVideo = registerForActivityResult(ActivityResultContracts.OpenDocument()) { uri ->
        if (uri != null) startActivity(Intent(this, DuetActivity::class.java).setData(uri).putExtra("host", host).addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION))
    }
    private var link: BoardLink? = null
    private val mic = MicBeat { msg -> link?.send(msg) }
    private var wantListen = false
    /** What the page sees as window.CloverShell. Every method is called on a WebView thread, so UI work is posted. */
    inner class Bridge {
        @JavascriptInterface fun version() = "1.8.1"
        /** Scene: the address of the bundled Scene page (the Chrome extension's), or "" when this phone's WebView is too old for it. */
        @JavascriptInterface fun sceneUrl(): String = if (scene.supported) scene.sceneUrl(host) else ""
        /** Opens a link outside the app (Chrome or whatever handles it). Used for app updates: the APK downloads there and Android offers to install it. */
        @JavascriptInterface fun openExternal(u: String) { main.post { openOutside(u) } }
        @JavascriptInterface fun duetUrl(u: String) { main.post { startActivity(Intent(this@MainActivity, DuetActivity::class.java).putExtra("url", u).putExtra("host", host)) } }
        @JavascriptInterface fun duetFile() { main.post { try { pickVideo.launch(arrayOf("video/*")) } catch (_: Exception) {} } }
        /** Phone microphone music: the app records and streams mfeed to the board itself. Returns at once; the page reads the result from the board's state. */
        @JavascriptInterface fun listen(on: Boolean, sens: Int) { main.post { mic.sens = sens; if (on) startListening() else { wantListen = false; mic.stop() } } }
        @JavascriptInterface fun setSens(sens: Int) { mic.sens = sens }
        @JavascriptInterface fun listening() = mic.isRunning
    }
    private fun startListening() {
        if (ContextCompat.checkSelfPermission(this, Manifest.permission.RECORD_AUDIO) == PackageManager.PERMISSION_GRANTED) {
            if (!mic.start()) web.evaluateJavascript("window.cloverMic&&cloverMic('fail')", null)
        } else { wantListen = true; ActivityCompat.requestPermissions(this, arrayOf(Manifest.permission.RECORD_AUDIO), 8) }
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_main)
        window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        web = findViewById(R.id.web); finder = findViewById(R.id.finder)
        status = findViewById(R.id.status); addr = findViewById(R.id.addr)
        findViewById<Button>(R.id.go).setOnClickListener {
            val a = addr.text.toString().trim().removePrefix("http://").removeSuffix("/")
            if (a.isNotEmpty()) open(a)
        }
        setupWeb()
        val saved = prefs().getString("host", null)
        if (saved != null) { addr.setText(saved); open(saved) }
        startDiscovery()
    }

    private fun prefs() = getSharedPreferences("clover", Context.MODE_PRIVATE)

    private fun setupWeb() {
        with(web.settings) {
            javaScriptEnabled = true; domStorageEnabled = true; databaseEnabled = true
            mediaPlaybackRequiresUserGesture = false
            userAgentString = "$userAgentString CloverShell/1.8.1"
        }
        web.addJavascriptInterface(Bridge(), "CloverShell")
        scene = SceneSupport(this, web, { done -> signInDone = done; signInFlow.launch(Intent(this, SignInActivity::class.java)) }, { u -> openOutside(u) })
        scene.install()
        web.setBackgroundColor(0xFF0C0B10.toInt())
        // a download the page starts (the app update, the extension) is handed to the phone's browser, which can save and install it
        web.setDownloadListener { url, _, _, _, _ -> openOutside(url) }
        web.webViewClient = object : WebViewClient() {
            override fun shouldInterceptRequest(view: WebView, req: WebResourceRequest): android.webkit.WebResourceResponse? = scene.intercept(req)
            override fun onPageFinished(view: WebView, url: String) {
                loaded = true
                finder.visibility = View.GONE; web.visibility = View.VISIBLE
            }
            override fun onReceivedError(view: WebView, req: WebResourceRequest, err: WebResourceError) {
                if (req.isForMainFrame) {
                    loaded = false
                    web.visibility = View.GONE; finder.visibility = View.VISIBLE
                    status.text = "Could not reach ${req.url.host}. Is the machine on and on this Wi-Fi?"
                    startDiscovery()
                }
            }
        }
        web.webChromeClient = object : WebChromeClient() {
            override fun onShowFileChooser(view: WebView, cb: android.webkit.ValueCallback<Array<Uri>>, params: FileChooserParams): Boolean {
                fileCb?.onReceiveValue(null); fileCb = cb
                return try { pickFiles.launch(params.createIntent()); true } catch (_: Exception) { fileCb = null; false }
            }
            override fun onShowCustomView(view: View, cb: CustomViewCallback) {   // a video going full screen
                fullView?.let { onHideCustomView() }
                fullView = view; fullCb = cb
                (window.decorView as android.widget.FrameLayout).addView(view, android.widget.FrameLayout.LayoutParams(-1, -1))
                requestedOrientation = android.content.pm.ActivityInfo.SCREEN_ORIENTATION_SENSOR
            }
            override fun onHideCustomView() {
                fullView?.let { (window.decorView as android.widget.FrameLayout).removeView(it) }
                fullView = null; fullCb?.onCustomViewHidden(); fullCb = null
                requestedOrientation = android.content.pm.ActivityInfo.SCREEN_ORIENTATION_PORTRAIT
            }
            override fun onPermissionRequest(request: PermissionRequest) {
                val wantsMic = request.resources.contains(PermissionRequest.RESOURCE_AUDIO_CAPTURE)
                if (!wantsMic) { request.deny(); return }
                if (ContextCompat.checkSelfPermission(this@MainActivity, Manifest.permission.RECORD_AUDIO) == PackageManager.PERMISSION_GRANTED) {
                    request.grant(arrayOf(PermissionRequest.RESOURCE_AUDIO_CAPTURE))
                } else {
                    pendingMic = request
                    ActivityCompat.requestPermissions(this@MainActivity, arrayOf(Manifest.permission.RECORD_AUDIO), 7)
                }
            }
        }
    }

    private fun openOutside(u: String) {
        try { startActivity(Intent(Intent.ACTION_VIEW, Uri.parse(u)).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)) }
        catch (_: Exception) { web.evaluateJavascript("window.cloverToast&&cloverToast('No app on this phone can open that link')", null) }
    }

    override fun onRequestPermissionsResult(code: Int, perms: Array<out String>, results: IntArray) {
        super.onRequestPermissionsResult(code, perms, results)
        if (code == 8) {
            if (results.isNotEmpty() && results[0] == PackageManager.PERMISSION_GRANTED) { if (wantListen) startListening() }
            else { wantListen = false; web.evaluateJavascript("window.cloverMic&&cloverMic('denied')", null) }
            return
        }
        val req = pendingMic ?: return
        pendingMic = null
        if (code == 7 && results.isNotEmpty() && results[0] == PackageManager.PERMISSION_GRANTED)
            req.grant(arrayOf(PermissionRequest.RESOURCE_AUDIO_CAPTURE)) else req.deny()
    }

    private fun open(host: String) {
        prefs().edit().putString("host", host).apply()
        if (this.host != host) { link?.close(); link = BoardLink(host) { }.also { it.start() } }
        this.host = host
        status.text = "Opening $host..."
        web.loadUrl("http://$host/")
    }

    // The board announces _http._tcp as "clover". Android's own resolver finds it
    // even on phones whose browser cannot resolve .local names.
    private fun startDiscovery() {
        if (discovery != null) return
        val wifi = applicationContext.getSystemService(Context.WIFI_SERVICE) as WifiManager
        multicast = wifi.createMulticastLock("clover").apply { setReferenceCounted(false); acquire() }
        nsd = getSystemService(Context.NSD_SERVICE) as NsdManager
        val listener = object : NsdManager.DiscoveryListener {
            override fun onDiscoveryStarted(t: String) {}
            override fun onDiscoveryStopped(t: String) {}
            override fun onStartDiscoveryFailed(t: String, e: Int) { stopDiscovery() }
            override fun onStopDiscoveryFailed(t: String, e: Int) {}
            override fun onServiceLost(s: NsdServiceInfo) {}
            override fun onServiceFound(s: NsdServiceInfo) {
                if (!s.serviceName.lowercase().contains("clover")) return
                nsd?.resolveService(s, object : NsdManager.ResolveListener {
                    override fun onResolveFailed(si: NsdServiceInfo, e: Int) {}
                    override fun onServiceResolved(si: NsdServiceInfo) {
                        val host = si.host?.hostAddress ?: return
                        val port = si.port
                        val h = if (port == 80) host else "$host:$port"
                        main.post {
                            if (!loaded) { addr.setText(h); open(h) }
                            else prefs().edit().putString("host", h).apply()   // keep the address fresh for next time
                            stopDiscovery()
                        }
                    }
                })
            }
        }
        discovery = listener
        try { nsd?.discoverServices("_http._tcp.", NsdManager.PROTOCOL_DNS_SD, listener) } catch (e: Exception) { discovery = null }
    }

    private fun stopDiscovery() {
        discovery?.let { try { nsd?.stopServiceDiscovery(it) } catch (_: Exception) {} }
        discovery = null
        multicast?.let { if (it.isHeld) it.release() }
    }

    override fun onPause() { super.onPause(); if (mic.isRunning) { mic.stop(); link?.send("music off") } }
    override fun onDestroy() { mic.stop(); link?.close(); stopDiscovery(); super.onDestroy() }

    @Deprecated("Deprecated in Java")
    override fun onBackPressed() { if (fullView != null) { web.webChromeClient?.onHideCustomView(); return }; if (web.visibility == View.VISIBLE && web.canGoBack()) web.goBack() else super.onBackPressed() }
}
