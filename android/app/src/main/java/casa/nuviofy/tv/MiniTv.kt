package casa.nuviofy.tv

import android.graphics.Bitmap
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Paint
import android.graphics.Rect
import android.media.MediaCodec
import android.media.MediaCodecInfo
import android.media.MediaCodecList
import android.media.MediaFormat
import android.net.Uri
import android.os.Handler
import android.os.HandlerThread
import android.os.SystemClock
import android.util.Log
import androidx.media3.common.util.UnstableApi
import androidx.media3.datasource.DataSource
import androidx.media3.datasource.DataSpec
import androidx.media3.datasource.HttpDataSource
import androidx.media3.exoplayer.MediaExtractorCompat
import androidx.media3.extractor.DefaultExtractorsFactory
import java.io.InterruptedIOException
import java.nio.ByteBuffer
import java.util.concurrent.atomic.AtomicInteger

// Casa (2026-12-27): the decoding side of the thumbnails made by the TV; the rules (when, for which files) are in
// src/miniloc.h. One keyframe of the file being watched, on a second connection, with a SOFTWARE decoder only: the
// hardware one belongs to the film. miniloc.c sends one request at a time and always gets one answer. The file stays
// open for a short while after the last request, because opening it is the slow part; the decoder goes as soon as the
// scrub ends. The film's address is never logged.
@UnstableApi
object MiniTv {
    private const val TAG = "nuvio"
    private const val W = 320
    private const val H = 180
    // Same numbers as in miniloc.c.
    private const val OK = 0
    private const val SEM_IMAGEM = 1
    private const val CANCELADO = 2
    private const val ARQUIVO_NAO = 3
    // The decoder keeps some 1080p pictures in memory: below this the film would be the one to pay.
    private const val MEM_ABRIR_MB = 200L
    private const val MEM_MIN_MB = 120L
    private const val OCIOSO_MS = 30_000L
    // A file without an index cannot be searched: every point would give its beginning, i.e. the wrong scene.
    private const val LONGE_US = 60_000_000L

    private val epoca = AtomicInteger()   // moves on when the scrub ends or the film closes: what is running stops
    private val fio: Handler by lazy {
        val t = HandlerThread("nv-mini-tv", android.os.Process.THREAD_PRIORITY_LESS_FAVORABLE)
        t.start()
        Handler(t.looper)
    }

    // Worker thread only.
    private var aberto = ""
    private var ex: MediaExtractorCompat? = null
    private var fmt: MediaFormat? = null
    private var nomes: List<String> = emptyList()
    private var codec: MediaCodec? = null
    private var feitas = 0
    private var somaMs = 0L
    private var vez = 0            // epoch of the request being served
    private var cortada = false    // a read was cut short: the extractor took it for the end of the file
    private var semIndice = false
    private var semFaixa = false   // the server ignores Range: reaching a point would mean downloading all that precedes it
    private val largar = Runnable { fecharArquivo() }

    // The network side. The scrub is over = the film plays again and the network is its own, so every read stops there.
    private class Rede(private val http: HttpDataSource) : DataSource by http {
        override fun open(dataSpec: DataSpec): Long {
            parou()
            // From the first byte media3 sends no Range: asked for here, the answer tells at once if the server honours it.
            val n = http.open(if (dataSpec.position == 0L) dataSpec.withAdditionalHeaders(mapOf("Range" to "bytes=0-")) else dataSpec)
            if (http.responseCode != 206) { semFaixa = true; http.close(); throw InterruptedIOException("no range") }
            return n
        }
        override fun read(buffer: ByteArray, offset: Int, length: Int): Int { parou(); return http.read(buffer, offset, length) }
        private fun parou() { if (vez != epoca.get()) { cortada = true; throw InterruptedIOException("stopped") } }
    }

    // px = W * H RGB565 pixels, null without a picture.
    @JvmStatic private external fun nativePronto(ger: Int, balde: Int, st: Int, px: ByteArray?)

    @JvmStatic fun pedir(url: ByteArray, cab: ByteArray, ger: Int, balde: Int, posMs: Long) {
        val minha = epoca.get()
        fio.post {
            fio.removeCallbacks(largar)
            var st = SEM_IMAGEM
            var px: ByteArray? = null
            val velha = { minha != epoca.get() }
            vez = minha; cortada = false
            try {
                if (velha()) st = CANCELADO
                else {
                    val ini = SystemClock.elapsedRealtime()
                    st = abrir(url.toString(Charsets.UTF_8), cab.toString(Charsets.UTF_8))
                    if (st == OK) {
                        px = quadro(posMs, velha)
                        st = if (px != null) OK else if (velha()) CANCELADO else if (semIndice || semFaixa) ARQUIVO_NAO else SEM_IMAGEM
                        if (px != null) { feitas++; somaMs += SystemClock.elapsedRealtime() - ini }
                    }
                }
            } catch (e: Exception) {
                diz("point failed: ${nomeDe(e)}")
                st = if (velha()) CANCELADO else if (semFaixa) ARQUIVO_NAO else SEM_IMAGEM
                fecharArquivo()   // an expired link or a dead decoder: the next request starts clean
            } catch (_: OutOfMemoryError) {
                diz("out of memory"); fecharArquivo(); px = null; st = ARQUIVO_NAO
            }
            if (st == ARQUIVO_NAO || cortada) fecharArquivo() else {
                if (velha()) soltarCodec()
                fio.postDelayed(largar, OCIOSO_MS)
            }
            nativePronto(ger, balde, st, px)
        }
    }

    // End of the scrub (the decoder goes) or of the film (the file too).
    @JvmStatic fun parar(tudo: Boolean) {
        epoca.incrementAndGet()
        fio.post { if (tudo) fecharArquivo() else soltarCodec() }
    }

    private fun diz(s: String) { Log.i(TAG, "[mini-tv] $s") }

    // An exception text can carry the address: only its kind is logged.
    private fun nomeDe(e: Throwable): String = e.javaClass.simpleName +
        (if (e is MediaCodec.CodecException) " ${e.diagnosticInfo}" else "")

    private fun soltarCodec() {
        MiniProva.soltar(codec); codec = null
        if (feitas > 0) diz("$feitas pictures, ${somaMs / feitas} ms each, MemAvailable=${MiniProva.memLivreMb()}MB")
        feitas = 0; somaMs = 0L
    }

    private fun fecharArquivo() {
        fio.removeCallbacks(largar)
        soltarCodec()
        try { ex?.release() } catch (_: Exception) { }
        ex = null; fmt = null; nomes = emptyList(); aberto = ""
        semFaixa = false; semIndice = false
    }

    private fun abrir(url: String, cab: String): Int {
        val mem = MiniProva.memLivreMb()
        if (mem in 0 until (if (url != aberto) MEM_ABRIR_MB else MEM_MIN_MB)) { diz("only ${mem}MB free: no pictures"); return ARQUIVO_NAO }
        if (url == aberto) return OK
        fecharArquivo()
        val t0 = SystemClock.elapsedRealtime()
        val http = QuadroSoft.fabricaHttp(cab)
        val e = MediaExtractorCompat(DefaultExtractorsFactory(), DataSource.Factory { Rede(http.createDataSource()) })
        ex = e   // from here fecharArquivo releases it, whatever happens
        e.setDataSource(Uri.parse(url.substringBefore('#')), 0)
        var faixa = -1
        var f: MediaFormat? = null
        for (i in 0 until e.trackCount) {
            val t = e.getTrackFormat(i)
            val m = t.getString(MediaFormat.KEY_MIME) ?: continue
            if (!m.startsWith("video/")) continue
            if (m == "video/dolby-vision") { diz("Dolby Vision: no pictures"); return ARQUIVO_NAO }
            if (faixa < 0) { faixa = i; f = t }
        }
        if (f == null) { diz("no readable video track"); return ARQUIVO_NAO }
        val mime = f.getString(MediaFormat.KEY_MIME)!!
        val w = f.getInteger(MediaFormat.KEY_WIDTH); val h = f.getInteger(MediaFormat.KEY_HEIGHT)
        // On the Mi Box the software decoders gave up on 4K 10-bit HEVC (QuadroSoft): not tried here until measured.
        if (w > 1920 || h > 1088 || QuadroSoft.dezBits(f)) { diz("$mime ${w}x$h: too heavy, no pictures"); return ARQUIVO_NAO }
        f.setInteger(MediaFormat.KEY_MAX_INPUT_SIZE, (w * h * 3 / 4).coerceIn(1 shl 20, 6 shl 20))
        f.setInteger(MediaFormat.KEY_COLOR_FORMAT, MediaCodecInfo.CodecCapabilities.COLOR_FormatYUV420Flexible)
        f.setInteger(MediaFormat.KEY_PRIORITY, 1)   // best effort: the film's decoder is the real-time one
        nomes = MediaCodecList(MediaCodecList.REGULAR_CODECS).codecInfos
            .filter { c -> !c.isEncoder && (c.name.startsWith("c2.android.") || c.name.startsWith("OMX.google.")) &&
                c.supportedTypes.any { it.equals(mime, true) } }
            .map { it.name }.distinct()
        if (nomes.isEmpty()) { diz("$mime: no software decoder"); return ARQUIVO_NAO }
        e.selectTrack(faixa)
        fmt = f; aberto = url
        diz("file open in ${SystemClock.elapsedRealtime() - t0} ms: $mime ${w}x$h")
        return OK
    }

    private fun quadro(posMs: Long, velha: () -> Boolean): ByteArray? {
        val e = ex ?: return null
        val f = fmt ?: return null
        e.seekTo(posMs * 1000L, MediaExtractorCompat.SEEK_TO_PREVIOUS_SYNC)
        if (velha()) return null
        val t = e.sampleTime
        if (t >= 0 && kotlin.math.abs(t - posMs * 1000L) > LONGE_US) {
            diz("asked ${posMs / 1000} s, got ${t / 1000000} s: no index, no pictures"); semIndice = true; return null
        }
        if (codec == null) codec = nomes.firstNotNullOfOrNull { MiniProva.abrirCodec(it, f) }
        val c = codec ?: return null
        val q = MiniProva.quadroChave(c, e, f, velha) {}
        val b = q?.invoke()
        // flush gives every buffer back and makes the decoder ready for the next point. With no picture out it may
        // have lost its configuration with the flush, so a new one is opened next time.
        if (q == null) soltarCodec() else c.flush()
        if (b == null) return null
        try { return if (QuadroSoft.ruidoso(b)) null else emCartao(b, f) } finally { b.recycle() }
    }

    // The whole picture inside the 16:9 card, black around it when the film has another shape.
    private fun emCartao(b: Bitmap, f: MediaFormat): ByteArray {
        val sw = if (f.containsKey("sar-width")) f.getInteger("sar-width") else 1
        val sh = if (f.containsKey("sar-height")) f.getInteger("sar-height") else 1
        val larg = b.width.toFloat() * (if (sw > 0 && sh > 0) sw.toFloat() / sh else 1f)
        val k = minOf(W / larg, H / b.height.toFloat())
        val lw = (larg * k + 0.5f).toInt().coerceIn(1, W); val lh = (b.height * k + 0.5f).toInt().coerceIn(1, H)
        val d = Bitmap.createBitmap(W, H, Bitmap.Config.RGB_565)
        val cv = Canvas(d)
        cv.drawColor(Color.BLACK)
        val x = (W - lw) / 2; val y = (H - lh) / 2
        cv.drawBitmap(b, null, Rect(x, y, x + lw, y + lh), Paint(Paint.FILTER_BITMAP_FLAG))
        val px = ByteArray(W * H * 2)
        d.copyPixelsToBuffer(ByteBuffer.wrap(px))
        d.recycle()
        return px
    }
}
