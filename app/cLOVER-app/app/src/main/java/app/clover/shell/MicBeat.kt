package app.clover.shell

import android.annotation.SuppressLint
import android.media.AudioFormat
import android.media.AudioRecord
import android.media.MediaRecorder
import kotlin.concurrent.thread
import kotlin.math.exp
import kotlin.math.log10
import kotlin.math.max
import kotlin.math.min
import kotlin.math.sqrt

/**
 * Phone microphone beat and loudness, the same algorithm the page used in JavaScript, moved here because
 * a WebView only exposes the microphone to secure pages and the board serves plain HTTP.
 * Every 50 ms: loudness 0..100 (auto ranged, 20 dB minimum span), a beat flag from a 150 Hz two pole
 * low pass against an adaptive threshold (sensitivity 0..100), bpm as the median of the last 8 intervals
 * folded to 60..180. Output goes straight to the board as `mfeed l= b= t=`.
 */
class MicBeat(private val send: (String) -> Unit) {
    @Volatile var sens = 50
    @Volatile private var running = false
    private var worker: Thread? = null

    @SuppressLint("MissingPermission")
    fun start(): Boolean {
        if (running) return true
        val sr = 16000
        val minBuf = AudioRecord.getMinBufferSize(sr, AudioFormat.CHANNEL_IN_MONO, AudioFormat.ENCODING_PCM_16BIT)
        val rec = try { AudioRecord(MediaRecorder.AudioSource.UNPROCESSED, sr, AudioFormat.CHANNEL_IN_MONO, AudioFormat.ENCODING_PCM_16BIT, max(minBuf, sr)) } catch (e: Exception) { null }
        val r = if (rec != null && rec.state == AudioRecord.STATE_INITIALIZED) rec else try {
            rec?.release(); AudioRecord(MediaRecorder.AudioSource.MIC, sr, AudioFormat.CHANNEL_IN_MONO, AudioFormat.ENCODING_PCM_16BIT, max(minBuf, sr))
        } catch (e: Exception) { return false }
        if (r.state != AudioRecord.STATE_INITIALIZED) { r.release(); return false }
        running = true
        worker = thread(isDaemon = true, name = "clover-mic") {
            val block = ShortArray(sr / 20)                       // 50 ms
            val alp = (1 - exp(-2 * Math.PI * 150 / sr)).toFloat()
            var lp1 = 0f; var lp2 = 0f; var bassSlow = 0f; var bassDev = 0f
            var dbFloor = -60f; var dbCeil = -30f; var last = 0L; val ibi = ArrayList<Long>(); var bpm = 0
            try {
                r.startRecording()
                while (running) {
                    var got = 0
                    while (got < block.size && running) { val n = r.read(block, got, block.size - got); if (n <= 0) break; got += n }
                    if (got < block.size) continue
                    var sum = 0.0; var bsum = 0.0
                    for (i in 0 until got) { val x = block[i] / 32768f; sum += (x * x).toDouble(); lp1 += alp * (x - lp1); lp2 += alp * (lp1 - lp2); bsum += (lp2 * lp2).toDouble() }
                    val rms = sqrt(sum / got).toFloat(); val db = if (rms > 0) 20 * log10(rms) else -120f
                    if (db < dbFloor) dbFloor = db else dbFloor += 0.02f
                    if (db > dbCeil) dbCeil = db else dbCeil -= 0.015f
                    if (dbCeil - dbFloor < 20) dbCeil = dbFloor + 20
                    val inten = ((db - dbFloor) / (dbCeil - dbFloor)).coerceIn(0f, 1f)
                    val bass = sqrt(bsum / got).toFloat()
                    bassSlow += (bass - bassSlow) * 0.04f; bassDev += (kotlin.math.abs(bass - bassSlow) - bassDev) * 0.04f
                    val k = 3.2f - 2.4f * (sens / 100f); val t = System.currentTimeMillis(); var beat = 0
                    if (db > dbFloor + 10 && bass > bassSlow + k * bassDev + 1e-6f && t - last > 250) {
                        if (last != 0L) { ibi.add(t - last); if (ibi.size > 8) ibi.removeAt(0) }
                        last = t; beat = 1
                        if (ibi.size >= 3) { val v = ibi.sorted(); var b = 60000f / v[v.size / 2]; while (b > 180) b /= 2; while (b < 60) b *= 2; bpm = b.toInt() }
                    }
                    if (t - last > 4000) bpm = 0
                    send("mfeed l=${(inten * 100).toInt()} b=$beat t=$bpm")
                }
            } catch (_: Exception) { } finally { try { r.stop() } catch (_: Exception) {}; r.release() }
        }
        return true
    }
    fun stop() { running = false; worker = null }
    val isRunning get() = running
}
