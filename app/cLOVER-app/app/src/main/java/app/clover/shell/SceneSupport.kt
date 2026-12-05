package app.clover.shell

import android.app.Activity
import android.content.Intent
import android.net.Uri
import android.os.Handler
import android.os.Looper
import android.util.Base64
import android.webkit.CookieManager
import android.webkit.WebResourceRequest
import android.webkit.WebResourceResponse
import android.webkit.WebSettings
import android.webkit.WebView
import androidx.webkit.JavaScriptReplyProxy
import androidx.webkit.WebMessageCompat
import androidx.webkit.WebViewAssetLoader
import androidx.webkit.WebViewCompat
import androidx.webkit.WebViewFeature
import org.json.JSONObject
import java.io.ByteArrayInputStream
import java.io.ByteArrayOutputStream
import java.net.HttpURLConnection
import java.net.URL
import java.util.concurrent.ConcurrentHashMap
import java.util.concurrent.Executors

/**
 * Scene in the app: the Chrome extension's own Scene page (app.html, app.js, background.js), bundled in the APK and
 * shown in the board page's Scene tab exactly as the extension shows it in Chrome.
 *
 * * The page is served from http://appassets.androidplatform.net/ext/ (assets/ext/), so it can open the board's
 *   plain ws:// socket without mixed content trouble.
 * * Requests it makes to other sites (EroScripts, script files) come here through CloverNet, a message channel that only
 *   that origin can see. They carry the app's cookies, so one EroScripts sign in inside the app is enough.
 * * Video sites that refuse to be framed are allowed for the sites Scene asks for, by fetching their frame document
 *   here and dropping the headers that forbid framing, with the site's own Referer (what the extension's header rule does).
 * * The extension's content script runs in every frame of the player (document start), with a small stand in for
 *   chrome.runtime that talks to the Scene page by postMessage.
 */
class SceneSupport(private val act: Activity, private val web: WebView, private val onSignIn: (done: () -> Unit) -> Unit, private val openOutside: (String) -> Unit) {
    companion object {
        const val ORIGIN = "http://appassets.androidplatform.net"
        const val VERSION = "__EXT_VERSION__"
    }
    private val main = Handler(Looper.getMainLooper())
    private val pool = Executors.newFixedThreadPool(4)
    private val frameHosts = ConcurrentHashMap<String, String>()   // host -> origin to send as Referer
    private val ua: String = try { WebSettings.getDefaultUserAgent(act) } catch (_: Exception) { "Mozilla/5.0 (Linux; Android) cLOVER" }
    val supported = WebViewFeature.isFeatureSupported(WebViewFeature.WEB_MESSAGE_LISTENER) && WebViewFeature.isFeatureSupported(WebViewFeature.DOCUMENT_START_SCRIPT)

    private val assets = WebViewAssetLoader.Builder().setDomain("appassets.androidplatform.net").setHttpAllowed(true)
        .addPathHandler("/ext/") { path ->
            try {
                val clean = path.substringBefore('?')
                val mime = when { clean.endsWith(".html") -> "text/html"; clean.endsWith(".js") -> "application/javascript"; clean.endsWith(".css") -> "text/css"; clean.endsWith(".png") -> "image/png"; clean.endsWith(".svg") -> "image/svg+xml"; clean.endsWith(".json") -> "application/json"; else -> "application/octet-stream" }
                WebResourceResponse(mime, "utf-8", act.assets.open("ext/$clean"))
            } catch (_: Exception) { null }
        }.build()

    fun sceneUrl(host: String?) = "$ORIGIN/ext/app.html?host=${Uri.encode(host ?: "clover.local")}"

    fun install() {
        if (!supported) return
        CookieManager.getInstance().setAcceptCookie(true)
        CookieManager.getInstance().setAcceptThirdPartyCookies(web, true)
        WebViewCompat.addWebMessageListener(web, "CloverNet", setOf(ORIGIN)) { _, message, _, _, reply -> handle(message, reply) }
        val frameJs = act.assets.open("ext/frame.js").bufferedReader().readText()
        WebViewCompat.addDocumentStartJavaScript(web, frameJs, setOf("*"))
    }

    /** From WebViewClient.shouldInterceptRequest (any thread). */
    fun intercept(req: WebResourceRequest): WebResourceResponse? {
        assets.shouldInterceptRequest(req.url)?.let { return it }
        if (req.isForMainFrame || req.method != "GET") return null
        val host = req.url.host ?: return null
        val origin = frameHosts[host] ?: frameHosts.entries.firstOrNull { host.endsWith("." + it.key) }?.value ?: return null
        val accept = req.requestHeaders["Accept"] ?: req.requestHeaders["accept"] ?: ""
        if (!accept.contains("text/html")) return null                     // only the frame's page itself
        return try {
            val h = HashMap<String, String>(); req.requestHeaders.forEach { (k, v) -> if (!k.equals("Referer", true)) h[k] = v }
            h["Referer"] = "$origin/"
            val r = request(req.url.toString(), "GET", h, null)
            val ct = r.headers["content-type"] ?: "text/html"
            val mime = ct.substringBefore(';').trim().ifEmpty { "text/html" }
            val cs = Regex("charset=([^;]+)", RegexOption.IGNORE_CASE).find(ct)?.groupValues?.get(1)?.trim() ?: "utf-8"
            val keep = r.headers.filterKeys { k -> k != "x-frame-options" && !k.startsWith("content-security-policy") && k != "content-type" && k != "content-length" && k != "content-encoding" && k != "set-cookie" && k != "transfer-encoding" }
            val code = if (r.status in 200..299) r.status else 200
            WebResourceResponse(mime, cs, code, r.reason.ifEmpty { "OK" }, keep, ByteArrayInputStream(r.body))
        } catch (_: Exception) { null }
    }

    private fun handle(message: WebMessageCompat, reply: JavaScriptReplyProxy) {
        val m = try { JSONObject(message.data ?: return) } catch (_: Exception) { return }
        val id = m.optInt("id")
        fun answer(o: JSONObject) { o.put("id", id); main.post { try { reply.postMessage(o.toString()) } catch (_: Exception) {} } }
        when (m.optString("cmd")) {
            "fetch" -> pool.execute {
                try {
                    val hdr = HashMap<String, String>(); m.optJSONObject("headers")?.let { j -> j.keys().forEach { k -> hdr[k] = j.getString(k) } }
                    val body = if (m.isNull("body")) null else m.optString("body")
                    val r = request(m.getString("url"), m.optString("method", "GET"), hdr, body)
                    val hs = JSONObject(); r.headers.forEach { (k, v) -> if (k != "set-cookie") hs.put(k, v) }
                    answer(JSONObject().put("status", r.status).put("statusText", r.reason).put("headers", hs).put("body", Base64.encodeToString(r.body, Base64.NO_WRAP)))
                } catch (e: Exception) { answer(JSONObject().put("error", e.message ?: e.toString())) }
            }
            "frameRule" -> {
                try { val o = Uri.parse(m.getString("origin")); val host = o.host; if (host != null) frameHosts[host.removePrefix("www.")] = "${o.scheme}://${o.host}" } catch (_: Exception) {}
                answer(JSONObject().put("ok", true))
            }
            "openExternal" -> { main.post { openOutside(m.optString("url")) }; answer(JSONObject().put("ok", true)) }
            "signIn" -> main.post { onSignIn { answer(JSONObject().put("ok", true)) } }
        }
    }

    class Res(val status: Int, val reason: String, val headers: Map<String, String>, val body: ByteArray)

    /** A plain HTTP request with the app's cookies (read and written), following redirects across hosts. */
    fun request(url0: String, method0: String, headers: Map<String, String>, body: String?): Res {
        var url = url0; var method = method0; var sendBody = body
        val cm = CookieManager.getInstance()
        repeat(8) {
            val c = URL(url).openConnection() as HttpURLConnection
            c.instanceFollowRedirects = false; c.connectTimeout = 15000; c.readTimeout = 30000; c.requestMethod = method
            c.setRequestProperty("User-Agent", ua)
            headers.forEach { (k, v) -> if (!k.equals("Cookie", true) && !k.equals("Host", true) && !k.equals("Content-Length", true)) c.setRequestProperty(k, v) }
            cm.getCookie(url)?.let { c.setRequestProperty("Cookie", it) }
            if (sendBody != null && method != "GET" && method != "HEAD") { c.doOutput = true; c.outputStream.use { it.write(sendBody!!.toByteArray()) } }
            val code = c.responseCode
            c.headerFields["Set-Cookie"]?.forEach { cm.setCookie(url, it) }
            c.headerFields["set-cookie"]?.forEach { cm.setCookie(url, it) }
            if (code in 300..399 && c.getHeaderField("Location") != null) {
                url = URL(URL(url), c.getHeaderField("Location")).toString()
                if (code == 303 || ((code == 301 || code == 302) && method == "POST")) { method = "GET"; sendBody = null }
                c.disconnect(); return@repeat
            }
            val stream = try { if (code >= 400) c.errorStream else c.inputStream } catch (_: Exception) { c.errorStream }
            val out = ByteArrayOutputStream()
            stream?.use { s -> val buf = ByteArray(16384); var total = 0; while (true) { val n = s.read(buf); if (n < 0) break; total += n; if (total > 25_000_000) break; out.write(buf, 0, n) } }
            val hs = HashMap<String, String>()
            c.headerFields.forEach { (k, v) -> if (k != null) hs[k.lowercase()] = v.joinToString(", ") }
            cm.flush()
            return Res(code, c.responseMessage ?: "", hs, out.toByteArray())
        }
        throw java.io.IOException("too many redirects")
    }
}
