package app.clover.shell

import android.annotation.SuppressLint
import android.media.AudioFormat
import android.media.AudioRecord
import android.media.MediaRecorder
import kotlin.concurrent.thread
import kotlin.math.abs
import kotlin.math.exp
import kotlin.math.floor
import kotlin.math.ln
import kotlin.math.log10
import kotlin.math.max
import kotlin.math.min
import kotlin.math.sqrt

/**
 * Phone microphone analysis for Music (1.7). Instead of reacting to every bass bump, it keeps a beat grid:
 *
 * * every 10 ms: an onset strength from the rise in bass (kick) and overall level, and the loudness in dB;
 * * every 0.5 s: the tempo, from the autocorrelation of the last 6 s of onset strength (60 to 180 bpm), and it only
 *   changes when a new tempo has won three times running, so one odd bar can't move it;
 * * every 0.1 s: the beat phase, the offset that best lines the grid up with the last four beats, followed gently;
 * * per beat: the loudness of that beat against the song so far (10th to 95th percentile of the last 30 s),
 *   a section (calm, build, peak) from the last 2 s against the last 15 s with a 3 s hold, and an accent flag
 *   for an onset far above the usual.
 *
 * About 20 times a second it sends `mfeed l=<0..100> b=<0|1> t=<bpm> bpm=<bpm x 10> ph=<0..999> tr=<0..2> ac=<0..100>`.
 * The board turns that into strokes on the grid. Older firmware reads only l, b and t.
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
        worker = thread(isDaemon = true, name = "clover-mic") { try { r.startRecording(); Analyzer(sr).run(r) } catch (_: Exception) { } finally { try { r.stop() } catch (_: Exception) {}; r.release() } }
        return true
    }
    fun stop() { running = false; worker = null }
    val isRunning get() = running

    private inner class Analyzer(val sr: Int) {
        val hop = sr / 100                                      // 10 ms
        val FPS = 100
        val oHist = FloatArray(600)                             // onset strength, 6 s
        val dbHist = FloatArray(300)                            // loudness every 0.1 s, 30 s
        var n = 0L; var dbN = 0
        var lp1 = 0f; var lp2 = 0f
        val alp = (1 - exp(-2 * Math.PI * 150 / sr)).toFloat()
        var bassPrev = FloatArray(3); var fullPrev = FloatArray(3)
        var bpm = 0f; var cand = 0f; var candWins = 0
        var period = 0f                                         // frames per beat
        var phase = 0f                                          // 0..1 of the current beat
        var lastBeatFrame = 0L
        var beatDbSum = 0f; var beatDbN = 0; var beatLevel = 0f
        var shortDb = -60f; var longDb = -60f; var tier = 1; var tierCand = 1; var tierSince = 0L
        var quietFrames = 0
        var accent = 0
        var floorDb = -70f

        fun run(r: AudioRecord) {
            val block = ShortArray(hop)
            var sendAcc = 0
            while (running) {
                var got = 0
                while (got < hop && running) { val k = r.read(block, got, hop - got); if (k <= 0) break; got += k }
                if (got < hop) continue
                frame(block)
                if (++sendAcc >= 5) { sendAcc = 0; emit() }      // 20 Hz to the board
            }
        }

        var beatFlag = 0
        fun frame(b: ShortArray) {
            var sum = 0.0; var bsum = 0.0
            for (i in b.indices) { val x = b[i] / 32768f; sum += (x * x).toDouble(); lp1 += alp * (x - lp1); lp2 += alp * (lp1 - lp2); bsum += (lp2 * lp2).toDouble() }
            val db = (10 * log10(sum / b.size + 1e-12)).toFloat()
            val bdb = (10 * log10(bsum / b.size + 1e-12)).toFloat()
            // onset strength: how far bass (mostly) and overall level rose above the last 30 ms
            val bAvg = bassPrev.average().toFloat(); val fAvg = fullPrev.average().toFloat()
            val o = 0.75f * max(0f, bdb - bAvg) + 0.25f * max(0f, db - fAvg)
            bassPrev[(n % 3).toInt()] = bdb; fullPrev[(n % 3).toInt()] = db
            oHist[(n % oHist.size).toInt()] = o
            // loudness bookkeeping
            if (db < floorDb) floorDb = db else floorDb += 0.002f
            if (db < floorDb + 8) quietFrames++ else quietFrames = 0
            beatDbSum += db; beatDbN++
            if (n == 0L) { shortDb = db; longDb = db }
            shortDb += (db - shortDb) * (1f / (2f * FPS)); longDb += (db - longDb) / min(n + 1, 15L * FPS).toFloat()
            if (n % 10 == 0L) { dbHist[dbN % dbHist.size] = db; dbN++ }
            if (n % 50 == 0L && n >= 300) tempo()
            if (period > 0) {
                if (n % 10 == 0L) phaseFit()
                val before = phase
                phase += 1f / period
                if (phase >= 1f) { phase -= floor(phase); onBeat() }
                if (before > phase) { /* wrapped */ }
            }
            // accent: an onset far above this song's usual
            if (n % 2 == 0L) {
                val thr = percentile(oHist, min(n + 1, oHist.size.toLong()).toInt(), 0.97f) * (1.6f - 0.8f * sens / 100f)
                if (o > thr && o > 3f) accent = 100
            }
            n++
        }

        fun onBeat() {
            beatFlag = 1
            val bd = if (beatDbN > 0) beatDbSum / beatDbN else -60f
            beatDbSum = 0f; beatDbN = 0
            val cnt = min(dbN, dbHist.size)
            if (cnt > 20) {
                val lo = percentile(dbHist, cnt, 0.10f); var hi = percentile(dbHist, cnt, 0.95f); if (hi - lo < 12f) hi = lo + 12f
                beatLevel = ((bd - lo) / (hi - lo)).coerceIn(0f, 1f)
            } else beatLevel = 0.5f
            // section with a hold so it doesn't flicker
            val t = if (shortDb > longDb + 2.5f) 2 else if (shortDb < longDb - 3f) 0 else 1
            if (t != tierCand) { tierCand = t; tierSince = n }
            if (tierCand != tier && n - tierSince > 3 * FPS) tier = tierCand
        }

        fun tempo() {
            val len = oHist.size; val cnt = min(n, len.toLong()).toInt(); if (cnt < 300) return
            // mean removed onset strength, oldest first
            val x = FloatArray(cnt); var mean = 0f
            for (i in 0 until cnt) { x[i] = oHist[((n - cnt + i) % len).toInt()]; mean += x[i] }
            mean /= cnt; for (i in 0 until cnt) x[i] -= mean
            var best = -1f; var bestLag = 0
            val minLag = (60f * FPS / 180f).toInt(); val maxLag = (60f * FPS / 60f).toInt()
            val ac = FloatArray(maxLag + 2)
            for (lag in minLag - 1..maxLag + 1) { var acc = 0f; for (i in lag until cnt) acc += x[i] * x[i - lag]; ac[lag] = acc / (cnt - lag) }
            for (lag in minLag..maxLag) {
                val acc = ac[lag]
                val b = 60f * FPS / lag
                val prior = exp(-0.5f * sq(ln(b / 120f) / 0.45f))                      // mild preference for 90 to 160 bpm
                val keep = if (bpm > 0) 1f + 0.6f * exp(-0.5f * sq(ln(b / bpm) / 0.04f)) else 1f   // and for the tempo we have
                val score = acc * prior * keep
                if (score > best) { best = score; bestLag = lag }
            }
            if (best <= 0f || bestLag == 0) return
            val y0 = ac[bestLag - 1]; val y1 = ac[bestLag]; val y2 = ac[bestLag + 1]; val den = y0 - 2 * y1 + y2
            val fine = if (den < 0f) (bestLag + 0.5f * (y0 - y2) / den).coerceIn(bestLag - 0.5f, bestLag + 0.5f) else bestLag.toFloat()   // between whole frames
            var b = 60f * FPS / fine
            if (bpm > 0) { val ratio = b / bpm; if (abs(ratio - 2f) < 0.08f) b /= 2f; else if (abs(ratio - 0.5f) < 0.04f) b *= 2f }   // octave slips keep the old tempo
            if (bpm == 0f) { bpm = b; period = 60f * FPS / bpm; return }
            if (abs(b - bpm) / bpm < 0.03f) { bpm += (b - bpm) * 0.3f; period = 60f * FPS / bpm; candWins = 0; return }
            if (abs(b - cand) / max(cand, 1f) < 0.03f) candWins++ else { cand = b; candWins = 1 }
            if (candWins >= 3) { bpm = cand; period = 60f * FPS / bpm; candWins = 0 }
        }

        fun phaseFit() {
            // the offset (in frames back from now) that puts the most onset strength on the last four beats
            val len = oHist.size; val p = period.toInt(); if (p < 4) return
            var best = -1f; var bestOff = 0
            for (off in 0 until p) {
                var acc = 0f
                for (k in 0 until 4) { val back = off + (k * period).toInt(); if (back >= min(n, len.toLong())) break; acc += oHist[((n - back + len * 4) % len).toInt()] }
                if (acc > best) { best = acc; bestOff = off }
            }
            val measured = (bestOff / period)                    // phase now: how far past the last beat we are
            var e = measured - phase; if (e > 0.5f) e -= 1f; if (e < -0.5f) e += 1f
            phase += 0.15f * e; if (phase < 0) phase += 1f; if (phase >= 1f) phase -= 1f
        }

        fun emit() {
            val quiet = quietFrames > 200                        // 2 s of near silence
            val bp10 = if (quiet || bpm == 0f) 0 else (bpm * 10).toInt()
            val l = if (quiet) 0 else (beatLevel * 100).toInt()
            send("mfeed l=$l b=$beatFlag t=${if (bp10 > 0) (bpm + 0.5f).toInt() else 0} bpm=$bp10 ph=${(phase * 1000).toInt().coerceIn(0, 999)} tr=$tier ac=$accent")
            beatFlag = 0; accent = 0
        }
    }
}

private fun sq(x: Float) = x * x
private fun percentile(a: FloatArray, count: Int, q: Float): Float {
    if (count <= 0) return 0f
    val c = a.copyOf(count); c.sort(); return c[((count - 1) * q).toInt().coerceIn(0, count - 1)]
}
