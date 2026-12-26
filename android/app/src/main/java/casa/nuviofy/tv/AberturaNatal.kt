package casa.nuviofy.tv

import android.graphics.PixelFormat
import android.os.Handler
import android.os.Looper
import android.util.Log
import android.view.SurfaceHolder
import android.view.SurfaceView
import android.view.View
import android.view.ViewGroup
import android.widget.RelativeLayout

/**
 * Casa (2026-12-26): the Christmas opening (request G584). A surface of its own above the app: the C core holds its
 * drawing thread for seconds while Home loads, and an animation drawn there would freeze (see src/natal.h).
 * The view only lives during the start. Everything else, dates and setting included, is in src/natal_android.c.
 */
object AberturaNatal {
    private const val CONFERE_MS = 100L

    /** Main thread, in onCreate, after the native libraries are loaded. Does nothing outside the period. */
    fun mostrar(pai: ViewGroup, dados: String, arte: String) {
        try {
            if (!nativeQuer(dados, arte)) return
        } catch (e: UnsatisfiedLinkError) {
            Log.w("nuvio", "[natal] $e")
            return
        }
        val vista = SurfaceView(pai.context)
        vista.setZOrderOnTop(true)
        vista.holder.setFormat(PixelFormat.TRANSLUCENT)
        vista.isFocusable = false
        vista.isFocusableInTouchMode = false
        vista.importantForAccessibility = View.IMPORTANT_FOR_ACCESSIBILITY_NO
        vista.holder.addCallback(object : SurfaceHolder.Callback {
            override fun surfaceCreated(h: SurfaceHolder) {}
            // Not in surfaceCreated: here the size is already known.
            override fun surfaceChanged(h: SurfaceHolder, f: Int, w: Int, a: Int) = nativeSuperficie(h.surface)
            override fun surfaceDestroyed(h: SurfaceHolder) = nativeParar()
        })
        pai.addView(vista, RelativeLayout.LayoutParams(
            ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT))
        val fio = Handler(Looper.getMainLooper())
        fio.postDelayed(object : Runnable {
            override fun run() {
                if (nativeAcabou()) pai.removeView(vista) else fio.postDelayed(this, CONFERE_MS)
            }
        }, CONFERE_MS)
    }

    @JvmStatic private external fun nativeQuer(dados: String, arte: String): Boolean
    @JvmStatic private external fun nativeSuperficie(s: android.view.Surface)
    @JvmStatic private external fun nativeParar()
    @JvmStatic private external fun nativeAcabou(): Boolean
}
