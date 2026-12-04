package app.clover.shell

import android.annotation.SuppressLint
import android.graphics.Bitmap
import android.graphics.Rect
import android.net.Uri
import android.os.Bundle
import android.os.Handler
import android.os.HandlerThread
import android.os.Looper
import android.view.PixelCopy
import android.view.SurfaceView
import android.view.View
import android.view.ViewGroup
import android.view.WindowManager
import android.view.inputmethod.EditorInfo
import android.webkit.WebChromeClient
import android.webkit.WebResourceRequest
import android.webkit.WebSettings
import android.webkit.WebView
import android.webkit.WebViewClient
import android.widget.Button
import android.widget.EditText
import android.widget.FrameLayout
import android.widget.TextView
import androidx.appcompat.app.AppCompatActivity
import kotlin.math.max
import kotlin.math.roundToInt

/**
 * Duet: a player with the follow controls on top. One WebView plays everything (a direct video link,
 * a page with the video somewhere on it, or a file on the phone). The screen is captured a few times a
 * second, GraphReader finds the motion bar, and the board gets `track p=<mm>` targets.
 */
class DuetActivity : AppCompatActivity() {
    private lateinit var web: WebView
    private lateinit var root: FrameLayout
    private lateinit var bar: View
    private lateinit var url: EditText
    private lateinit var status: TextView
    private lateinit var follow: Button
    private lateinit var syncText: TextView
    private lateinit var flipBtn: Button
    private var customView: View? = null
    private var customCallback: WebChromeClient.CustomViewCallback? = null
    private var link: BoardLink? = null
    private val reader = GraphReader()
    private val main = Handler(Looper.getMainLooper())
    private val worker = HandlerThread("duet-read").apply { start() }
    private val bg = Handler(worker.looper)
    private var bitmap: Bitmap? = null
    private var capturing = false
    private var following = false
    private var syncMs = 0
    private var duetLo = 0f; private var duetHi = 223.5f      // Duet's own depth range, from the board
    private var lastSent = 0L
    private var lastFound = 0L
    private var busy = false
    private var barHidden = false
    private lateinit var overlay: CalibrationOverlay
    private lateinit var hintFs: TextView
    private var machineMm = Float.NaN
    private var mediaRect: Rect? = null      // the video picture inside the WebView, in view pixels
    private var mediaMs = 0L
    private val RECT_JS = "(function(){try{var vs=[].slice.call(document.querySelectorAll('video')).filter(function(v){return v.videoWidth>0&&v.getBoundingClientRect().width>80});if(!vs.length)return '';vs.sort(function(a,b){var ra=a.getBoundingClientRect(),rb=b.getBoundingClientRect();return rb.width*rb.height-ra.width*ra.height});var r=vs[0].getBoundingClientRect();return [r.left,r.top,r.width,r.height,window.devicePixelRatio||1].join(',')}catch(e){return ''}})()"

    @SuppressLint("SetJavaScriptEnabled")
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_duet)
        window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        root = findViewById(R.id.droot); web = findViewById(R.id.dweb); bar = findViewById(R.id.dbar)
        url = findViewById(R.id.durl); status = findViewById(R.id.dstatus); follow = findViewById(R.id.dfollow)
        syncText = findViewById(R.id.dsync); flipBtn = findViewById(R.id.dflip)
        overlay = findViewById(R.id.doverlay); hintFs = findViewById(R.id.dhintfs)
        prefs().let { overlay.top = it.getFloat("calTop", 0.78f); overlay.bottom = it.getFloat("calBot", 0.97f); overlay.dotX = it.getFloat("calX", 0.5f); overlay.dotY = it.getFloat("calY", 0.9f) }
        overlay.onChanged = { prefs().edit().putFloat("calTop", overlay.top).putFloat("calBot", overlay.bottom).putFloat("calX", overlay.dotX).putFloat("calY", overlay.dotY).apply(); reader.resetDot(); pushCal(); sampleDot = true }
        pushCal()
        overlay.addOnLayoutChangeListener { _, _, _, _, _, _, _, _, _ -> pushCal() }
        showControls(false)
        val host = intent.getStringExtra("host") ?: "clover.local"
        with(web.settings) {
            javaScriptEnabled = true; domStorageEnabled = true; databaseEnabled = true
            mediaPlaybackRequiresUserGesture = false; allowContentAccess = true; allowFileAccess = true
            mixedContentMode = WebSettings.MIXED_CONTENT_ALWAYS_ALLOW
            loadWithOverviewMode = true; useWideViewPort = true; builtInZoomControls = true; displayZoomControls = false
        }
        web.setBackgroundColor(0xFF000000.toInt())
        web.webViewClient = object : WebViewClient() {
            override fun shouldOverrideUrlLoading(view: WebView, request: WebResourceRequest) = false
            override fun onPageFinished(view: WebView, u: String) { if (!u.startsWith("content:")) url.setText(u) }
        }
        web.webChromeClient = object : WebChromeClient() {
            override fun onShowCustomView(view: View, callback: CustomViewCallback) {
                customView?.let { callback.onCustomViewHidden(); return }
                customView = view; customCallback = callback
                root.addView(view, 0, FrameLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT))
                web.visibility = View.GONE
                reader.resetDot(); showControls(true)
            }
            override fun onHideCustomView() {
                if (following) setFollow(false)
                customView?.let { root.removeView(it) }; customView = null
                customCallback?.onCustomViewHidden(); customCallback = null
                web.visibility = View.VISIBLE
                showControls(false)
            }
        }
        findViewById<View>(R.id.dback).setOnClickListener { finish() }
        findViewById<View>(R.id.dgo).setOnClickListener { openTyped() }
        url.setOnEditorActionListener { _, id, _ -> if (id == EditorInfo.IME_ACTION_GO || id == EditorInfo.IME_ACTION_DONE) { openTyped(); true } else false }
        follow.setOnClickListener { setFollow(!following) }
        findViewById<View>(R.id.dstop).setOnClickListener { setFollow(false); link?.send("stop") }
        findViewById<View>(R.id.dminus).setOnClickListener { syncMs -= 50; syncUI() }
        findViewById<View>(R.id.dplus).setOnClickListener { syncMs += 50; syncUI() }
        flipBtn.setOnClickListener { reader.flipMode = (reader.flipMode + 1) % 3; reader.resetFlip(); flipUI() }
        findViewById<View>(R.id.dhide).setOnClickListener { barHidden = true; bar.visibility = View.GONE; findViewById<View>(R.id.dshow).visibility = View.VISIBLE }
        findViewById<View>(R.id.dshow).setOnClickListener { barHidden = false; bar.visibility = View.VISIBLE; findViewById<View>(R.id.dshow).visibility = View.GONE }
        syncUI(); flipUI()
        link = BoardLink(host) { json -> parseState(json) }.also { it.start() }
        val target = intent.getStringExtra("url"); val uri = intent.data
        when {
            uri != null -> { try { contentResolver.takePersistableUriPermission(uri, android.content.Intent.FLAG_GRANT_READ_URI_PERMISSION) } catch (_: Exception) {}; url.setText(uri.lastPathSegment ?: "file"); web.loadUrl(uri.toString()) }
            target != null -> { url.setText(target); web.loadUrl(normalize(target)) }
        }
        startCapture()
    }

    /** Duet's controls and the calibration overlay exist only in full screen; before that, the player is just a browser. */
    private fun showControls(fs: Boolean) {
        overlay.visibility = if (fs) View.VISIBLE else View.GONE
        hintFs.visibility = if (fs) View.GONE else View.VISIBLE
        findViewById<View>(R.id.drow2).visibility = if (fs) View.VISIBLE else View.GONE
        status.visibility = if (fs) View.VISIBLE else View.GONE
        if (fs && !barHidden) bar.visibility = View.VISIBLE
    }
    private fun prefs() = getSharedPreferences("duet", android.content.Context.MODE_PRIVATE)
    private fun pushCal() {
        reader.cal = GraphReader.Cal(overlay.top, overlay.bottom, overlay.dotX, overlay.dotY)
        val w = overlay.width.toFloat().coerceAtLeast(1f); val h = overlay.height.toFloat().coerceAtLeast(1f)
        // what the overlay draws, as rectangles the reader must ignore: the handle ring and its label, the inset and its caption
        reader.exclude = listOf(
            floatArrayOf(overlay.dotX - 34f / w, overlay.dotY - 34f / h, overlay.dotX + 34f / w, overlay.dotY + 34f / h),
            floatArrayOf(overlay.dotX - 40f / w, overlay.top - 48f / h, overlay.dotX + 60f / w, overlay.top),
            floatArrayOf(0f, 100f / h, 0.36f, (112f + w * 0.34f * (overlay.bottom - overlay.top) * h / w + 60f) / h))
    }
    private var sampleDot = false
    private var capturePath = "?"
    private fun normalize(u: String): String { val t = u.trim(); return if (t.startsWith("http://") || t.startsWith("https://") || t.startsWith("content://") || t.startsWith("file://")) t else "https://$t" }
    private fun openTyped() { val u = url.text.toString().trim(); if (u.isNotEmpty()) web.loadUrl(normalize(u)) }

    private fun parseState(json: String) {
        // only the depth and the track state are needed here; a regex keeps it dependency free
        Regex("\"dk\":\\[([0-9.]+),([0-9.]+)").find(json)?.let { duetLo = it.groupValues[1].toFloatOrNull() ?: duetLo; duetHi = it.groupValues[2].toFloatOrNull() ?: duetHi }
        Regex("\"p\":(-?[0-9.]+)").find(json)?.let { v -> v.groupValues[1].toFloatOrNull()?.let { mm -> machineMm = mm; main.post { drawMachine() } } }
        Regex("\"tk\":\\[(\\d)").find(json)?.let { val m = it.groupValues[1].toInt(); if (m == 0 && following) main.post { if (following) setFollow(false, tellBoard = false) } }
    }

    /** the machine's position mapped back onto the graph: travel 0..1 -> graph value -> row between the bars */
    private fun drawMachine() {
        if (machineMm.isNaN() || overlay.visibility != View.VISIBLE) return
        val travel = ((machineMm - duetLo) / max(1f, duetHi - duetLo)).coerceIn(0f, 1f)
        val v = if (reader.topIsHome) 1f - travel else travel
        overlay.machineY = overlay.bottom - v * (overlay.bottom - overlay.top)
        overlay.invalidate()
    }
    private fun setFollow(on: Boolean, tellBoard: Boolean = true) {
        following = on
        follow.text = if (on) "FOLLOWING" else "FOLLOW"
        follow.setBackgroundColor(if (on) 0xFFC2187F.toInt() else 0xFF3A2A38.toInt())
        if (tellBoard) link?.send(if (on) "track on" else "track off")
        if (!on) status.text = "off"
    }
    private fun syncUI() { syncText.text = (if (syncMs > 0) "+" else "") + "$syncMs ms"; reader.lookaheadS = 0.15f + syncMs / 1000f }
    private fun flipUI() { flipBtn.text = when (reader.flipMode) { 1 -> "TOP=HOME"; 2 -> "BOTTOM=HOME"; else -> "FLIP AUTO" } }

    // ---- capture: PixelCopy of the window area under the bar, about 12 times a second ----
    private val tick = object : Runnable { override fun run() { if (capturing) { grab(); main.postDelayed(this, 80) } } }
    private fun startCapture() { capturing = true; main.postDelayed(tick, 500) }
    private fun grab() {
        if (busy) return
        val cv = customView
        val src: View = cv ?: web
        if (src.width < 64 || src.height < 64) return
        if (cv == null) askMediaRect()
        // the area to read: the video picture when the page tells us where it is, else the whole view
        if (cv == null) return                                   // Duet reads only in full screen
        val mr: Rect? = null
        val area = mr ?: Rect(0, 0, src.width, src.height)
        if (area.width() < 64 || area.height() < 32) return
        val bw = 960; val bh = (area.height() * 960f / area.width()).roundToInt().coerceIn(32, 1400)
        var bm = bitmap
        if (bm == null || bm.width != bw || bm.height != bh) { bm = Bitmap.createBitmap(bw, bh, Bitmap.Config.ARGB_8888); bitmap = bm }
        busy = true
        val done = PixelCopy.OnPixelCopyFinishedListener { res -> if (res == PixelCopy.SUCCESS) bg.post { analyse(bm) } else busy = false }
        try {
            val sv = findSurface(cv)
            capturePath = if (sv != null) "surface" else "window"
            if (sv != null) PixelCopy.request(sv, bm, done, main)
            else { val loc = IntArray(2); src.getLocationInWindow(loc); PixelCopy.request(window, Rect(loc[0] + area.left, loc[1] + area.top, loc[0] + area.right, loc[1] + area.bottom), bm, done, main) }
        } catch (e: Exception) { busy = false }
    }
    private fun askMediaRect() {
        web.evaluateJavascript(RECT_JS) { res ->
            val t = res?.trim('"') ?: ""
            if (t.isEmpty() || t == "null") return@evaluateJavascript
            val p = t.split(',').mapNotNull { it.toFloatOrNull() }
            if (p.size < 5) return@evaluateJavascript
            val d = p[4]
            // the whole player box, not just the picture: some sites draw the graph past the picture into the
            // letterbox band, so keep a margin around it and a generous one below
            val padX = p[2] * 0.08f; val padTop = p[3] * 0.08f; val padBottom = p[3] * 0.35f
            val r = Rect(((p[0] - padX) * d).roundToInt(), ((p[1] - padTop) * d).roundToInt(), ((p[0] + p[2] + padX) * d).roundToInt(), ((p[1] + p[3] + padBottom) * d).roundToInt())
            if (r.intersect(0, 0, web.width, web.height)) { mediaRect = r; mediaMs = System.currentTimeMillis() }
        }
    }
    private fun findSurface(v: View?): SurfaceView? {
        if (v == null) return null
        if (v is SurfaceView) return v
        if (v is ViewGroup) for (i in 0 until v.childCount) findSurface(v.getChildAt(i))?.let { return it }
        return null
    }
    private fun analyse(bm: Bitmap) {
        val now = System.currentTimeMillis()
        if (sampleDot) {   // the user just placed the ring: remember the colour under it as the dot's colour (plus earlier samples)
            sampleDot = false
            val sx = (overlay.dotX * bm.width).toInt().coerceIn(2, bm.width - 3); val sy = (overlay.dotY * bm.height).toInt().coerceIn(2, bm.height - 3)
            var best = 0; var bestG = -1
            for (yy in sy - 2..sy + 2) for (xx in sx - 2..sx + 2) { val c = bm.getPixel(xx, yy); val g = ((c shr 16 and 255) + (c shr 8 and 255) + (c and 255)) / 3; if (g > bestG) { bestG = g; best = c } }
            if (bestG > 150) { if (reader.dotColors.size >= 4) reader.dotColors.removeAt(0); reader.dotColors.add(best and 0xFFFFFF) }
        }
        val r = try { reader.read(bm, now) } catch (e: Exception) { null }
        main.post {
            busy = false
            if (r == null || !r.found) {
                overlay.foundX = Float.NaN; overlay.trace = null; overlay.invalidate()
                if (now - lastFound > 1500) status.text = "no dot and no curve in the marked column: move the yellow ring onto the dot"
                return@post
            }
            // overlay feedback: detected dot, traced curve, target
            overlay.foundX = r.dotX / bm.width.toFloat(); overlay.foundY = r.dotY / bm.height.toFloat()
            r.profile?.let { prof -> val step = 4; val n = prof.size / step; val tr = FloatArray(n) { i -> val v = prof[i * step]; if (v.isNaN()) Float.NaN else v / bm.height }; overlay.trace = tr; overlay.traceX0 = 0f; overlay.traceStep = step / bm.width.toFloat() }
            overlay.targetY = overlay.bottom - r.ahead * (overlay.bottom - overlay.top)
            overlay.invalidate()
            lastFound = now
            val travel = reader.toTravel(r.ahead)
            val mm = duetLo + travel * (duetHi - duetLo)
            val pct = (travel * 100).roundToInt()
            status.text = (if (following) "following  " else "ready  ") + "value $pct%  scroll ${r.pxPerS.roundToInt()} px/s  curve ${(r.valid * 100).roundToInt()}%  ${if (reader.topIsHome) "top=home" else "bottom=home"}  machine ${if (machineMm.isNaN()) "?" else "%.0f mm".format(machineMm)}  capture $capturePath  dot colours ${reader.dotColors.size}"
            if (following && now - lastSent >= 60) {
                lastSent = now
                // the next half second of the curve, as mm from home, so the board follows a smooth path with a known velocity
                val pts = r.traj.joinToString(",") { v -> "%.1f".format(duetLo + reader.toTravel(v) * (duetHi - duetLo)) }
                link?.send("track t=$pts dt=${(reader.trajDtS * 1000).toInt()}")
            }
        }
    }

    override fun onPause() { super.onPause(); if (following) setFollow(false); web.onPause() }
    override fun onResume() { super.onResume(); web.onResume() }
    override fun onDestroy() { capturing = false; link?.send("track off"); link?.close(); worker.quitSafely(); web.destroy(); super.onDestroy() }
    @Deprecated("Deprecated in Java")
    override fun onBackPressed() {
        when {
            customView != null -> web.webChromeClient?.onHideCustomView()
            web.canGoBack() -> web.goBack()
            else -> super.onBackPressed()
        }
    }
}
