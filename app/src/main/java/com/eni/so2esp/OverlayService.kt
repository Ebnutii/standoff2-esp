package com.eni.so2esp

import android.content.Context
import android.graphics.*
import android.view.SurfaceHolder

class OverlayService : android.app.Service() {
    private var surface: SurfaceHolder? = null
    private var paint = Paint().apply { color = Color.RED; strokeWidth = 2f; style = Paint.Style.STROKE }

    private val runnable = object : Runnable {
        override fun run() {
            val canvas = surface?.lockCanvas() ?: return
            canvas.drawColor(Color.TRANSPARENT, PorterDuff.Mode.CLEAR)
            for (i in 0 until getEntryCount()) {
                val e = getEntry(i)
                val x = e[0]; val y = e[1]; val dist = e[2]; val hp = e[3]
                paint.color = if (hp > 0) Color.RED else Color.GRAY
                canvas.drawRect(x - 24f, y - 48f, x + 24f, y + 48f, paint)
                paint.style = Paint.Style.FILL
                paint.textSize = 22f
                canvas.drawText("HP $hp | ${"%.0f".format(dist)}m", x - 40f, y - 56f, paint)
                paint.style = Paint.Style.STROKE
            }
            surface?.unlockCanvasAndPost(canvas)
            handler.postDelayed(this, 16)
        }
    }
    private val handler = android.os.Handler(android.os.Looper.getMainLooper())

    override fun onStartCommand(intent: Intent?, flags: Int, startId: Int): Int {
        createOverlayWindow()
        handler.post(runnable)
        return START_STICKY
    }

    private fun createOverlayWindow() {
        val wm = getSystemService(Context.WINDOW_SERVICE) as android.view.WindowManager
        val params = android.view.WindowManager.LayoutParams(
            android.view.WindowManager.LayoutParams.MATCH_PARENT,
            android.view.WindowManager.LayoutParams.MATCH_PARENT,
            android.view.WindowManager.LayoutParams.TYPE_APPLICATION_OVERLAY,
            android.view.WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE
                or android.view.WindowManager.LayoutParams.FLAG_NOT_TOUCHABLE
                or android.view.WindowManager.LayoutParams.FLAG_LAYOUT_IN_SCREEN,
            android.graphics.PixelFormat.TRANSLUCENT
        )
        // Прицепить SurfaceView как цель отрисовки
    }

    external fun updateEsp(sw: Int, sh: Int)
    external fun getEntryCount(): Int
    external fun getEntry(i: Int): FloatArray

    companion object {
        init { System.loadLibrary("so2esp") }
    }
}
