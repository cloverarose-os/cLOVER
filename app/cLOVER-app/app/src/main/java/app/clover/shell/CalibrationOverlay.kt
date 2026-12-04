package app.clover.shell

import android.content.Context
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.DashPathEffect
import android.graphics.Paint
import android.graphics.Path
import android.util.AttributeSet
import android.view.MotionEvent
import android.view.View
import kotlin.math.abs
import kotlin.math.hypot

/**
 * The Duet calibration overlay, drawn over the full screen video. Three handles the user drags into place:
 * the top bar (top of the graph = one end of the depth range), the bottom bar (the other end), and the dot
 * (the column where the graph is read). Everything is stored as fractions of the view so it survives rotation.
 * It also draws what the reader found (small ring on the detected dot, the traced curve) and where the machine
 * is right now on the same scale, so a correct setup shows the machine marker riding the dot.
 */
class CalibrationOverlay @JvmOverloads constructor(ctx: Context, attrs: AttributeSet? = null) : View(ctx, attrs) {
    var top = 0.78f; var bottom = 0.97f; var dotX = 0.5f; var dotY = 0.90f
    var onChanged: (() -> Unit)? = null
    /** feedback from the reader and the board, in fractions of the view */
    var foundX = Float.NaN; var foundY = Float.NaN
    var machineY = Float.NaN; var targetY = Float.NaN
    var trace: FloatArray? = null       // y fraction per x fraction step, NaN where none
    var traceX0 = 0f; var traceStep = 0f
    var showHandles = true
    private var grab = 0                 // 0 none, 1 top, 2 bottom, 3 dot
    private val line = Paint(Paint.ANTI_ALIAS_FLAG).apply { style = Paint.Style.STROKE; strokeWidth = 3f }
    private val fill = Paint(Paint.ANTI_ALIAS_FLAG)
    private val text = Paint(Paint.ANTI_ALIAS_FLAG).apply { color = Color.WHITE; textSize = 28f; setShadowLayer(4f, 0f, 0f, Color.BLACK) }
    private val dash = DashPathEffect(floatArrayOf(14f, 10f), 0f)

    override fun onDraw(c: Canvas) {
        val w = width.toFloat(); val h = height.toFloat()
        val ty = top * h; val by = bottom * h; val dx = dotX * w; val dy = dotY * h
        if (showHandles) {
            line.color = 0xFFFF4FA3.toInt(); line.pathEffect = dash; line.strokeWidth = 3f
            c.drawLine(0f, ty, w, ty, line); c.drawLine(0f, by, w, by, line)
            line.pathEffect = null
            c.drawText("top of graph", 16f, ty - 10f, text); c.drawText("bottom of graph", 16f, by + 32f, text)
            // dot handle: a ring with a vertical guide for the read column
            line.color = 0xFFFFD166.toInt(); line.strokeWidth = 3f
            c.drawCircle(dx, dy, 26f, line)
            c.drawText("dot", dx - 18f, ty - 10f, text)
        }
        // Diagnostics live in an inset at the top left, never inside the band the reader analyses, because the
        // reader sees this overlay in its capture. The inset shows the traced curve, the found dot, the target and
        // the machine on the graph's own scale: everything should line up with the dot in the inset.
        val iw = w * 0.34f; val ih = iw * (bottom - top) * h / w + 24f; val ix = 12f; val iy = 112f
        fill.color = 0xAA000000.toInt(); c.drawRect(ix, iy, ix + iw, iy + ih, fill)
        line.color = 0xFFFF4FA3.toInt(); line.strokeWidth = 2f; line.pathEffect = null
        c.drawLine(ix, iy + 12f, ix + iw, iy + 12f, line); c.drawLine(ix, iy + ih - 12f, ix + iw, iy + ih - 12f, line)
        fun gy(yFrac: Float) = iy + 12f + ((yFrac - top) / (bottom - top)).coerceIn(0f, 1f) * (ih - 24f)
        trace?.let { tr ->
            line.color = 0xFFFF3B30.toInt(); line.strokeWidth = 3f
            val p = Path(); var pen = false
            for (i in tr.indices) { val yv = tr[i]; val xv = ix + (traceX0 + i * traceStep) * iw; if (yv.isNaN()) { pen = false; continue }; if (!pen) { p.moveTo(xv, gy(yv)); pen = true } else p.lineTo(xv, gy(yv)) }
            c.drawPath(p, line)
        }
        val cx = ix + dotX * iw
        line.color = 0x66FFFFFF.toInt(); line.strokeWidth = 1f; c.drawLine(cx, iy + 12f, cx, iy + ih - 12f, line)
        if (!foundX.isNaN()) { fill.color = 0xFF34C759.toInt(); c.drawCircle(ix + foundX * iw, gy(foundY), 6f, fill) }
        if (!targetY.isNaN()) { fill.color = 0xCCFFFFFF.toInt(); c.drawCircle(cx - 10f, gy(targetY), 4f, fill) }
        if (!machineY.isNaN()) { fill.color = 0xFF34C759.toInt(); val my = gy(machineY); val p = Path(); p.moveTo(cx + 8f, my); p.lineTo(cx + 22f, my - 9f); p.lineTo(cx + 22f, my + 9f); p.close(); c.drawPath(p, fill) }
        text.textSize = 20f; c.drawText("green dot: found   red: curve   triangle: machine", ix + 6f, iy + ih + 22f, text); text.textSize = 28f
    }

    override fun onTouchEvent(e: MotionEvent): Boolean {
        if (!showHandles) return false
        val w = width.toFloat(); val h = height.toFloat()
        when (e.actionMasked) {
            MotionEvent.ACTION_DOWN -> {
                val dDot = hypot(e.x - dotX * w, e.y - dotY * h)
                val dTop = abs(e.y - top * h); val dBot = abs(e.y - bottom * h)
                grab = when {
                    dDot < 70f -> 3
                    dTop < 50f && dTop <= dBot -> 1
                    dBot < 50f -> 2
                    else -> 0
                }
                if (grab != 0) parent?.requestDisallowInterceptTouchEvent(true)
                return grab != 0
            }
            MotionEvent.ACTION_MOVE -> {
                if (grab == 0) return false
                val yf = (e.y / h).coerceIn(0.02f, 0.995f); val xf = (e.x / w).coerceIn(0.05f, 0.95f)
                when (grab) {
                    1 -> top = minOf(yf, bottom - 0.03f)
                    2 -> bottom = maxOf(yf, top + 0.03f)
                    3 -> { dotX = xf; dotY = yf.coerceIn(top, bottom) }
                }
                invalidate(); return true
            }
            MotionEvent.ACTION_UP, MotionEvent.ACTION_CANCEL -> { if (grab != 0) { grab = 0; onChanged?.invoke(); return true }; return false }
        }
        return false
    }
}
