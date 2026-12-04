package app.clover.shell

import java.io.DataInputStream
import java.io.OutputStream
import java.net.InetSocketAddress
import java.net.Socket
import java.security.SecureRandom
import java.util.concurrent.LinkedBlockingQueue
import kotlin.concurrent.thread

/**
 * The thinnest possible WebSocket client for the board's text channel (ws://host:81/).
 * One socket, text frames out, text frames in. Reconnects on its own. No library, so the
 * APK stays small and the build needs nothing from the network.
 */
class BoardLink(private val host: String, private val onState: (String) -> Unit) {
    @Volatile private var out: OutputStream? = null
    @Volatile private var closed = false
    private val queue = LinkedBlockingQueue<String>()
    private val rnd = SecureRandom()
    @Volatile var connected = false; private set

    fun start() {
        thread(isDaemon = true, name = "clover-ws") { while (!closed) { runOnce(); if (!closed) Thread.sleep(1500) } }
        thread(isDaemon = true, name = "clover-ws-out") {
            while (!closed) { val m = queue.take(); val o = out ?: continue; try { synchronized(o) { o.write(frame(m)); o.flush() } } catch (_: Exception) { } }
        }
    }
    fun send(msg: String) { if (queue.size < 50) queue.offer(msg) }
    fun close() { closed = true; try { out?.close() } catch (_: Exception) {}; queue.offer("") }

    private fun runOnce() {
        val h = host.substringBefore(':'); val p = 81
        try {
            Socket().use { s ->
                s.tcpNoDelay = true
                s.connect(InetSocketAddress(h, p), 4000)
                val o = s.getOutputStream(); val i = DataInputStream(s.getInputStream())
                val key = ByteArray(16).also { rnd.nextBytes(it) }
                val k = android.util.Base64.encodeToString(key, android.util.Base64.NO_WRAP)
                o.write(("GET / HTTP/1.1\r\nHost: $h:$p\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Key: $k\r\nSec-WebSocket-Version: 13\r\nOrigin: http://$h\r\n\r\n").toByteArray()); o.flush()
                // read the handshake
                val sb = StringBuilder(); var last4 = 0
                while (true) { val c = i.read(); if (c < 0) return; sb.append(c.toChar()); last4 = ((last4 shl 8) or c) and 0xffffffff.toInt(); if (last4 == 0x0d0a0d0a) break; if (sb.length > 4096) return }
                if (!sb.startsWith("HTTP/1.1 101")) return
                out = o; connected = true
                while (!closed) {
                    val b0 = i.read(); if (b0 < 0) break
                    val op = b0 and 0x0f
                    val b1 = i.read(); if (b1 < 0) break
                    var len = (b1 and 0x7f).toLong()
                    if (len == 126L) len = i.readUnsignedShort().toLong() else if (len == 127L) len = i.readLong()
                    val masked = (b1 and 0x80) != 0
                    val mask = if (masked) ByteArray(4).also { i.readFully(it) } else null
                    if (len > 1_000_000) break
                    val data = ByteArray(len.toInt()); i.readFully(data)
                    if (mask != null) for (n in data.indices) data[n] = (data[n].toInt() xor mask[n and 3].toInt()).toByte()
                    when (op) {
                        1 -> onState(String(data, Charsets.UTF_8))
                        8 -> break
                        9 -> synchronized(o) { o.write(frame(data, 0xA)); o.flush() }   // ping -> pong
                    }
                }
            }
        } catch (_: Exception) { } finally { out = null; connected = false }
    }

    private fun frame(text: String) = frame(text.toByteArray(Charsets.UTF_8), 0x1)
    private fun frame(data: ByteArray, op: Int): ByteArray {
        val mask = ByteArray(4).also { rnd.nextBytes(it) }
        val n = data.size
        val head = when {
            n < 126 -> byteArrayOf((0x80 or op).toByte(), (0x80 or n).toByte())
            n < 65536 -> byteArrayOf((0x80 or op).toByte(), (0x80 or 126).toByte(), (n shr 8).toByte(), n.toByte())
            else -> ByteArray(10).also { it[0] = (0x80 or op).toByte(); it[1] = (0x80 or 127).toByte(); for (j in 0 until 8) it[2 + j] = (n.toLong() shr (56 - 8 * j)).toByte() }
        }
        val body = ByteArray(n) { (data[it].toInt() xor mask[it and 3].toInt()).toByte() }
        return head + mask + body
    }
}
