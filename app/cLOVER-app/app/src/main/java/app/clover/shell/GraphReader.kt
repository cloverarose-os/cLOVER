package app.clover.shell

import android.graphics.Bitmap
import kotlin.math.abs
import kotlin.math.max
import kotlin.math.min
import kotlin.math.roundToInt

/**
 * Reads the motion graph burned into trainer videos. Second design, built to survive the ways people draw them:
 * it no longer needs two framing lines or a white curve. The two things every design shares are a light dot
 * near the middle of the picture (where the curve is read) and a thin curve running through it. So:
 *   1. find the dot: a compact light blob near the horizontal centre (erode a brightness mask so thin lines vanish);
 *   2. starting at the dot, walk the curve left and right one column at a time, following the strongest thin
 *      line pixel near the predicted height (an isotropic ridge score, so steep parts count too). Horizontal
 *      lines across the picture are masked out first, so framing lines and video edges do not capture the walk;
 *   3. the curve's own extremes across the visible width give the range, smoothed over frames;
 *   4. value = where the dot sits in that range, lookahead = the curve a little to the right of the dot.
 * Prototyped on three clips (white curve with two lines, white curve with text behind it, purple curve with one line).
 */
class GraphReader {
    /** traj: the curve at lookaheadS + k * trajDtS for k in 0 until TRAJ_N, 0..1 with 1 = top, before the flip. */
    class Reading(val found: Boolean, val pos: Float, val ahead: Float, val pxPerS: Float, val dotX: Int, val dotY: Int, val lo: Float, val hi: Float, val valid: Float, val traj: FloatArray, val profile: FloatArray? = null)
    /** User calibration, fractions of the frame: the graph's top and bottom rows and the dot's column. Null = find everything alone. */
    class Cal(val top: Float, val bottom: Float, val dotX: Float, val dotY: Float)
    var cal: Cal? = null
    /** rectangles (fractions) the reader must ignore: the overlay's own handles, which are in the capture */
    var exclude: List<FloatArray> = emptyList()
    /** sampled dot colours (packed rgb); empty = any light blob */
    val dotColors = ArrayList<Int>()
    private fun excluded(x: Int, y: Int, w: Int, h: Int): Boolean { for (e in exclude) if (x >= e[0] * w && x < e[2] * w && y >= e[1] * h && y < e[3] * h) return true; return false }
    private fun colorOk(c: Int): Boolean { if (dotColors.isEmpty()) return true; for (k in dotColors) if (cdist(c, k) < 110) return true; return false }
    val TRAJ_N = 6; val trajDtS = 0.1f

    private var prevProfile: FloatArray? = null
    private var prevMs = 0L
    private var speed = 0f
    private var loS = Float.NaN; private var hiS = Float.NaN       // learned range: grows fast, shrinks very slowly
    private val recent = FloatArray(3); private var nRecent = 0       // median of three
    private var dotX = -1; private var dotY = -1; private var dotR = 0; private var dotMs = 0L
    private val hist = IntArray(16)
    var lookaheadS = 0.15f
    var topIsHome = true; private set
    var flipMode = 0
    private var px = IntArray(0); private var ridge = IntArray(0); private var seen = BooleanArray(0); private var mask = BooleanArray(0)
    private var blur = IntArray(0); private val noiseBuf = IntArray(40000); private var ii = IntArray(0)

    private fun gray(c: Int) = ((c shr 16 and 255) + (c shr 8 and 255) + (c and 255)) / 3
    private fun sat(c: Int): Int { val r = c shr 16 and 255; val g = c shr 8 and 255; val b = c and 255; return max(r, max(g, b)) - min(r, min(g, b)) }
    private fun cdist(a: Int, b: Int) = abs((a shr 16 and 255) - (b shr 16 and 255)) + abs((a shr 8 and 255) - (b shr 8 and 255)) + abs((a and 255) - (b and 255))

    fun read(bm: Bitmap, nowMs: Long): Reading {
        val w = bm.width; val h = bm.height; val n = w * h
        if (px.size != n) { px = IntArray(n); ridge = IntArray(n); seen = BooleanArray(n); mask = BooleanArray(n) }
        bm.getPixels(px, 0, w, 0, 0, w, h)

        // ---- 1. the dot (in the user's column when calibrated) ----
        val c = cal
        val okDot = findDot(w, h, c)
        if (!okDot) {
            if (c != null && dotX < 0) { dotX = (c.dotX * w).toInt(); dotY = (c.dotY * h).toInt(); dotR = 6 }   // start from where the user put it
            else if (nowMs - dotMs > 1200 && c == null) return miss(nowMs)
        }
        val dx = dotX; var dy = dotY; val r = dotR + 2

        // ---- 2. ridge score inside the band (on a 3x3 blurred copy, so grain is not a ridge) ----
        val band = (h * 0.45f).toInt()
        val y0 = if (c != null) max(3, (c.top * h).toInt() - 4) else max(3, dy - band)
        val y1 = if (c != null) min(h - 4, (c.bottom * h).toInt() + 4) else min(h - 4, dy + band)
        if (blur.size != n) blur = IntArray(n)
        for (y in max(1, y0 - 4)..min(h - 2, y1 + 4)) for (x in 1 until w - 1) {
            var r = 0; var g = 0; var b = 0
            for (yy in y - 1..y + 1) for (xx in x - 1..x + 1) { val c = px[yy * w + xx]; r += c shr 16 and 255; g += c shr 8 and 255; b += c and 255 }
            blur[y * w + x] = ((r / 9) shl 16) or ((g / 9) shl 8) or (b / 9)
        }
        for (y in y0..y1) for (x in 3 until w - 3) {
            val c = blur[y * w + x]
            val up = cdist(c, blur[(y - 3) * w + x]); val dn = cdist(c, blur[(y + 3) * w + x])
            val lf = cdist(c, blur[y * w + x - 3]); val rt = cdist(c, blur[y * w + x + 3])
            ridge[y * w + x] = max(min(up, dn), min(lf, rt))
        }
        for (e in exclude) { val ex0 = (e[0] * w).toInt().coerceIn(0, w); val ex1 = (e[2] * w).toInt().coerceIn(0, w); val ey0 = (e[1] * h).toInt().coerceIn(y0, y1 + 1); val ey1 = (e[3] * h).toInt().coerceIn(y0, y1 + 1); for (y in ey0 until ey1) for (x in ex0 until ex1) ridge[y * w + x] = 0 }
        // noise floor of the band: the threshold for "this is a line" adapts to grainy video
        var ns = 0; var y = y0
        while (y <= y1) { var x = 3; while (x < w - 3) { noiseBuf[min(ns, noiseBuf.size - 1)] = ridge[y * w + x]; ns++; x += 3 }; y += 3 }
        ns = min(ns, noiseBuf.size); java.util.Arrays.sort(noiseBuf, 0, ns)
        val thr = max(40, 3 * (if (ns > 0) noiseBuf[ns / 2] else 0))
        var lineTop = -1; var lineBot = -1
        for (y in y0..y1) {
            var cnt = 0
            for (x in 3 until w - 3) if (ridge[y * w + x] > thr) cnt++
            if (cnt > (w - 6) * 0.45f) {
                if (y < dy - 4) lineTop = y else if (y > dy + 4 && lineBot < 0) lineBot = y
                for (x in 0 until w) ridge[y * w + x] = 0
            }
        }
        val xMin = (w * 0.02f).toInt(); val xMax = (w * 0.98f).toInt()

        // calibrated and no dot this frame: start the walk where the curve crosses the user's column instead
        if (!okDot && c != null) {
            var bestY = -1; var bestS = thr
            for (yy in y0..y1) { val sv = ridge[yy * w + dx]; if (sv > bestS) { bestS = sv; bestY = yy } }
            if (bestY >= 0) dy = bestY
        }
        // ---- 3. walk the curve out from the dot, both ways ----
        val prof = FloatArray(w) { Float.NaN }
        fun walk(xStart: Int, step: Int) {
            var y = dy.toFloat(); var vy = 0f; var col = -1; var miss = 0; var x = xStart; var first = true
            while (x in xMin until xMax) {
                val pred = y + vy * 0.7f
                val lo = max(y0, (pred - 14).toInt()); val hi = min(y1, (pred + 14).toInt())
                if (hi <= lo) break
                var bestY = -1; var bestSc = -1e9f; var bestS = 0
                for (yy in lo..hi) {
                    val s = ridge[yy * w + x]
                    var sc = s - abs(yy - pred) * 2.5f
                    if (col >= 0) sc -= 0.06f * cdist(px[yy * w + x], col)
                    if (sc > bestSc) { bestSc = sc; bestY = yy; bestS = s }
                }
                if (bestS < thr) { miss++; if (miss > 6) break; x += step; y = pred; continue }
                miss = 0
                val a = if (bestY > 0) ridge[(bestY - 1) * w + x] else 0; val b = bestS; val c = if (bestY + 1 < h) ridge[(bestY + 1) * w + x] else 0
                val den = (a - 2 * b + c).toFloat()
                val off = if (den != 0f) (0.5f * (a - c) / den).coerceIn(-0.5f, 0.5f) else 0f
                val ny = bestY + off
                vy = if (first) 0f else 0.6f * vy + 0.4f * (ny - y); first = false
                y = ny; prof[x] = y
                val c0 = px[ny.roundToInt().coerceIn(0, h - 1) * w + x]
                col = if (col < 0) c0 else blend(col, c0)
                x += step
            }
        }
        walk(dx + r, +1); walk(dx - r, -1)
        var nValid = 0; for (x in 0 until w) if (!prof[x].isNaN()) nValid++
        if (nValid < w * 0.2f && c == null) return miss(nowMs)
        if (nValid < 8 && !okDot) return miss(nowMs)

        // ---- 4. range from the curve's extremes (1.5 and 98.5 percentiles), smoothed ----
        val vals = FloatArray(nValid); var k = 0; for (x in 0 until w) if (!prof[x].isNaN()) vals[k++] = prof[x]
        var lo: Float; var hi: Float
        if (c != null) { lo = c.top * h; hi = c.bottom * h }                 // the user's bars are the range, full stop
        else {
            vals.sort()
            lo = min(vals[(nValid * 0.01f).toInt().coerceIn(0, nValid - 1)], dy.toFloat()); hi = max(vals[(nValid * 0.99f).toInt().coerceIn(0, nValid - 1)], dy.toFloat())
            if (loS.isNaN()) { loS = lo; hiS = hi } else {
                loS = if (lo < loS) lo else loS + (lo - loS) * 0.002f
                hiS = if (hi > hiS) hi else hiS + (hi - hiS) * 0.002f
            }
            lo = loS; hi = hiS
            // framing lines above and below, with the curve living inside them, are the bar's real range
            if (lineTop >= 0 && lineBot >= 0 && lineBot - lineTop > 10 && lineTop <= lo + 3 && lineBot >= hi - 3 && (lineBot - lineTop) < 2.5f * max(1f, hi - lo)) { lo = lineTop + 1.5f; hi = lineBot - 1.5f }
        }
        val span = max(4f, hi - lo)

        // ---- 5. scroll speed from the future side of the dot ----
        val pp = prevProfile
        if (pp != null && prevMs > 0 && nowMs > prevMs) {
            var best = -1; var bestErr = Float.MAX_VALUE
            val xEnd = w - w / 5 - 1
            for (s in 0..(w / 5)) {
                var e = 0f; var cnt = 0; var x = dx + r
                while (x < xEnd) { val a = prof[x]; val b = pp[x + s]; if (!a.isNaN() && !b.isNaN()) { e += abs(a - b); cnt++ }; x += 2 }
                if (cnt > 20) { e /= cnt; if (e < bestErr) { bestErr = e; best = s } }
            }
            if (best >= 0) { val inst = best / ((nowMs - prevMs) / 1000f); speed = if (speed == 0f) inst else speed * 0.85f + inst * 0.15f }
        }
        prevProfile = prof; prevMs = nowMs

        // ---- 6. value at the dot and a little ahead ----
        fun at(col: Int): Float {
            for (d in 0..6) for (x in intArrayOf(col + d, col - d)) if (x in 0 until w && !prof[x].isNaN()) return ((hi - prof[x]) / span).coerceIn(0f, 1f)
            return Float.NaN
        }
        var raw = ((hi - dy) / span).coerceIn(0f, 1f)
        val near = at(dx + r + 2)
        if (!okDot && !near.isNaN()) raw = near                              // no dot this frame: the curve beside the column is the value
        else if (!near.isNaN() && abs(near - raw) > 0.25f) raw = near       // dot mis-sized or hidden: trust the curve beside it
        recent[nRecent % 3] = raw; nRecent++
        val pos = if (nRecent >= 3) { val a = recent[0]; val b = recent[1]; val c = recent[2]; max(min(a, b), min(max(a, b), c)) } else raw
        val aheadPx = (speed * lookaheadS).roundToInt()
        var ahead = at(dx + r + 2 + aheadPx); if (ahead.isNaN()) ahead = pos
        val traj = FloatArray(TRAJ_N) { k -> val v = if (speed > 1f) at(dx + r + 2 + (speed * (lookaheadS + k * trajDtS)).roundToInt()) else Float.NaN; if (v.isNaN()) ahead else v }
        hist[(pos * 15).roundToInt()]++
        if (flipMode == 0) { var l = 0; var hh = 0; for (i in 0..3) l += hist[i]; for (i in 12..15) hh += hist[i]; if (l + hh > 60) topIsHome = hh >= l } else topIsHome = flipMode == 1
        return Reading(true, pos, ahead, speed, dx, dy, lo, hi, nValid.toFloat() / w, traj, prof)
    }

    private fun miss(nowMs: Long): Reading { prevProfile = null; return Reading(false, 0f, 0f, speed, dotX, dotY, loS, hiS, 0f, FloatArray(TRAJ_N)) }
    private fun blend(a: Int, b: Int): Int {
        fun ch(s: Int) = (((a shr s and 255) * 9 + (b shr s and 255)) / 10) and 255
        return (ch(16) shl 16) or (ch(8) shl 8) or ch(0)
    }

    /** A filled light disc, 3 to 24 px across, brighter than the ring around it, near the horizontal centre.
     *  Integral image of a lightness mask: inner square mostly light, surrounding ring mostly not. Thin curves and
     *  text fail the inner test, big light areas fail the ring test, so small dots survive where erosion killed them. */
    private fun findDot(w: Int, h: Int, c: Cal?): Boolean {
        val n = w * h
        if (ii.size != (w + 1) * (h + 1)) ii = IntArray((w + 1) * (h + 1))
        val W1 = w + 1
        for (y in 0 until h) {
            var row = 0
            for (x in 0 until w) {
                val c = px[y * w + x]; val g = gray(c); val sa = sat(c)
                if (((g > 185 && sa < 80) || (g > 120 && sa > 150)) && colorOk(c) && !excluded(x, y, w, h)) row++
                ii[(y + 1) * W1 + x + 1] = ii[y * W1 + x + 1] + row
            }
        }
        fun box(y0: Int, y1: Int, x0: Int, x1: Int) = ii[y1 * W1 + x1] - ii[y0 * W1 + x1] - ii[y1 * W1 + x0] + ii[y0 * W1 + x0]
        // search window: the middle half of the picture, or a narrow strip around the user's column inside the bars
        val xs0 = if (c != null) ((c.dotX - 0.035f) * w).toInt().coerceAtLeast(0) else (w * 0.25f).toInt()
        val xs1 = if (c != null) ((c.dotX + 0.035f) * w).toInt().coerceAtMost(w) else (w * 0.75f).toInt()
        val ys0 = if (c != null) ((c.top * h).toInt() - 6).coerceAtLeast(0) else (h * 0.2f).toInt()
        val ys1 = if (c != null) ((c.bottom * h).toInt() + 6).coerceAtMost(h) else h
        val cxRef = if (c != null) c.dotX * w else w / 2f
        var bestTotal = -1e9f; var bx = -1; var by = -1; var bsz = 0
        for (sz in intArrayOf(3, 4, 5, 6, 8, 10, 12, 14, 17, 20, 24)) {
            val ring = max(2, sz / 2)
            val area = sz * sz; val ringArea = (sz + 2 * ring) * (sz + 2 * ring) - area
            var bestSc = -1e9f; var bxx = 0; var byy = 0; var bInner = 0f; var bOuter = 0f
            var y0 = max(ys0, ring)
            while (y0 < min(ys1, h - sz - ring)) {
                var x0 = max(xs0, ring)
                while (x0 < min(xs1, w - sz - ring)) {
                    val inner = box(y0, y0 + sz, x0, x0 + sz).toFloat() / area
                    if (inner >= 0.7f) {
                        val outer = (box(y0 - ring, y0 + sz + ring, x0 - ring, x0 + sz + ring) - box(y0, y0 + sz, x0, x0 + sz)).toFloat() / ringArea
                        val sc = inner - 1.6f * outer
                        if (sc > bestSc) { bestSc = sc; bxx = x0; byy = y0; bInner = inner; bOuter = outer }
                    }
                    x0 += if (sz >= 10) 2 else 1
                }
                y0 += if (sz >= 10) 2 else 1
            }
            if (bxx == 0 && byy == 0 || bOuter > 0.45f) continue
            val cx = bxx + sz / 2f; val cy = byy + sz / 2f
            val total = bestSc + 0.015f * sz - abs(cx - cxRef) / w * 1.5f + (if (dotX >= 0 && abs(cx - dotX) + abs(cy - dotY) < 8) 0.15f else 0f)
            if (total > bestTotal) { bestTotal = total; bx = cx.toInt(); by = cy.toInt(); bsz = sz / 2 + 2 }
        }
        if (bx < 0) return false
        dotX = bx; dotY = by; dotR = bsz; dotMs = System.currentTimeMillis()
        return true
    }

    fun resetFlip() { hist.fill(0) }
    fun resetDot() { dotX = -1; dotY = -1; dotMs = 0; prevProfile = null; loS = Float.NaN; hiS = Float.NaN }
    fun toTravel(v: Float) = if (topIsHome) 1f - v else v
}
