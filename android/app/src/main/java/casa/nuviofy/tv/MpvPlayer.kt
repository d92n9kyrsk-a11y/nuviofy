package casa.nuviofy.tv

import android.content.Context
import android.os.Handler
import android.os.HandlerThread
import android.os.Looper
import android.os.SystemClock
import android.util.Base64
import android.util.Log
import android.view.Surface
import android.view.SurfaceHolder
import android.view.SurfaceView
import java.io.File
import java.security.KeyStore
import java.security.cert.X509Certificate
import java.security.interfaces.ECPublicKey
import java.security.interfaces.RSAPublicKey
import java.util.Locale
import java.util.concurrent.CountDownLatch
import java.util.concurrent.TimeUnit

// Casa (2026-12-22): R15, SECOND PLAYER (mpv), off by default. Asked on Reddit. Media3 stays the player of the
// app: it is the one with Dolby Vision, HDR, passthrough and the parallel download. mpv earns its place on the
// files Media3 cannot show because the box has no decoder for them (10-bit H.264, VC-1, DivX/AVI, RealVideo):
// it decodes them in software and draws them with OpenGL. NvPlayer decides when it is used (passarAoMpv).
//
// What it does NOT do here: HDR and Dolby Vision come out as SDR, the sound is always decoded (no bitstream to
// the receiver), and night mode, dialogue volume, the parallel download, the seek cache and the preparation of the
// next episode belong to Media3.
//
// THREADS. Every call into libmpv happens on `fio`, because setting a property waits for the mpv core and the
// main thread must never wait for the network. Events arrive on libmpv's own event thread, which destroy() joins:
// they only store a value and post, never block. Everything Ouvinte receives is on the main thread, and nothing is
// delivered after fechar().
internal class MpvPlayer(
    contexto: Context,
    private val sv: SurfaceView,
    private val pedido: Pedido,
    private val ouvinte: Ouvinte
) {
    class Pedido(
        val url: String, val cabecalhos: String,
        val inicioMs: Int,             // 0 = from the start
        val fracao: Int,               // hundredths of a percent, only when inicioMs is 0
        val hardware: Boolean,         // false = Media3 already failed with the hardware decoder
        val estereo: Boolean, val poucaRam: Boolean,
        val tocar: Boolean, val ganhoPct: Int, val velocidade: Float, val atrasoAudioMs: Int, val atrasoLegMs: Int
    )

    class Faixa(val id: Int, val lingua: String, val titulo: String, val codec: String, val canais: Int,
                val padrao: Boolean, val forcada: Boolean, val sdh: Boolean, val selecionada: Boolean)

    interface Ouvinte {
        fun mpvArquivo(audios: List<Faixa>, legendas: List<Faixa>, fps: Float)   // file read, or its tracks changed
        fun mpvPronto(posMs: Long, durMs: Long, w: Int, h: Int)                  // first picture
        fun mpvDuracao(durMs: Long)
        fun mpvTamanho(w: Int, h: Int)
        fun mpvPausa(pausado: Boolean)
        fun mpvBuffer(esperando: Boolean)
        fun mpvLegenda(texto: String)
        fun mpvDecoder(nome: String)
        fun mpvFim()
        fun mpvFalhou(motivo: String, tocou: Boolean, rede: Boolean)   // tocou = a picture had already been shown; rede = worth reconnecting
    }

    companion object {
        private const val TAG = "NvPlayer"
        private const val FORMATO_TEXTO = 1
        private const val FORMATO_FLAG = 3
        private const val FORMATO_INT = 4
        private const val FORMATO_DOUBLE = 5
        private const val EV_ARQUIVO = 8          // MPV_EVENT_FILE_LOADED
        private const val EV_RECOMECOU = 21       // MPV_EVENT_PLAYBACK_RESTART
        private const val FIM_ERRO = 4            // MPV_END_FILE_REASON_ERROR
        private const val FAIXAS_MAX = 64
        private const val PRAZO_PRONTO_MS = 20_000L
        private const val PRAZO_SUPERFICIE_MS = 1_500L
        private const val FIM_FOLGA_MS = 30_000L
        private const val CA_VALIDADE_MS = 30L * 24L * 3600_000L
        // The library could not be loaded or started on this box: not tried again until the app restarts.
        @Volatile var quebrado = false
            private set

        private fun seg(ms: Long) = String.format(Locale.ROOT, "%.3f", ms / 1000.0)

        /** Text subtitles go to the app's own subtitle layer; ASS and pictures are drawn by mpv on the video. */
        fun legendaDeTexto(codec: String) = codec !in setOf("ass", "ssa", "hdmv_pgs_subtitle", "dvd_subtitle",
            "dvb_subtitle", "xsub", "dvb_teletext", "arib_caption")

        // Same names Media3 and the Matroska reader give the C side.
        fun mimeAudio(codec: String) = when {
            codec == "ac3" -> "audio/ac3"
            codec == "eac3" -> "audio/eac3"
            codec == "dts" -> "audio/vnd.dts"
            codec == "truehd" -> "audio/true-hd"
            codec == "aac" -> "audio/mp4a-latm"
            codec == "mp3" -> "audio/mpeg"
            codec.startsWith("pcm") -> "audio/raw"
            codec.isEmpty() -> ""
            else -> "audio/$codec"
        }
        fun nomeLegenda(codec: String) = when (codec) {
            "ass", "ssa" -> "S_TEXT/ASS"
            "hdmv_pgs_subtitle" -> "S_HDMV/PGS"
            "dvd_subtitle" -> "S_VOBSUB"
            else -> ""
        }
    }

    private val app = contexto.applicationContext
    private val principal = Handler(Looper.getMainLooper())
    private val linha = HandlerThread("nv-mpv").also { it.start() }
    private val fio = Handler(linha.looper)

    // Written by the event thread, read by the 250 ms tick.
    @Volatile var posMs = pedido.inicioMs.toLong()
        private set
    @Volatile var bufferFimMs = 0L
        private set
    @Volatile var durMs = 0L
        private set
    @Volatile private var fechado = false
    @Volatile var tocar = pedido.tocar    // what NvPlayer asked for last
        private set

    // `fio` only.
    private var lib: MpvLib? = null
    private var anexada = false
    private var carregou = false
    private var legendaDesenhada = false

    // Main thread only.
    private var pronto = false
    private var cacheVazio = false
    private var buscando = false
    private var esperando = false
    private var acabou = false
    private var falhou = false
    private var recarregando = false
    private var fimAnteriorMs = -1L
    private var w = 0
    private var h = 0

    private val prazo = Runnable { if (!pronto) falhar("no picture in ${PRAZO_PRONTO_MS / 1000} s") }

    private val superficie = object : SurfaceHolder.Callback {
        override fun surfaceCreated(s: SurfaceHolder) { val f = s.surface; fio.post { anexar(f) } }
        override fun surfaceChanged(s: SurfaceHolder, f: Int, largura: Int, altura: Int) {
            val sup = s.surface
            fio.post { anexar(sup); medir(largura, altura) }
        }
        // The Surface dies when this returns: mpv must have let go of it. The wait has a limit, because a frozen
        // main thread is worse than an EGL error in the log.
        override fun surfaceDestroyed(s: SurfaceHolder) {
            val fim = CountDownLatch(1)
            if (fio.post { try { soltarSuperficie() } finally { fim.countDown() } })
                try { if (!fim.await(PRAZO_SUPERFICIE_MS, TimeUnit.MILLISECONDS)) Log.w(TAG, "[mpv] surface not released in time") }
                catch (_: InterruptedException) { Thread.currentThread().interrupt() }
        }
    }

    // --- asked by NvPlayer (main thread) ---------------------------------------

    fun pausar(p: Boolean) { tocar = !p; naLib { it.setPropertyBoolean("pause", p) } }
    fun buscar(ms: Long) { acabou = false; posMs = ms; naLib { it.command(arrayOf("seek", seg(ms), "absolute+exact")) } }
    fun ganho(pct: Int) = naLib { it.setPropertyDouble("volume", volumeMpv(pct)) }
    fun velocidade(v: Float) = naLib { it.setPropertyDouble("speed", v.toDouble()) }
    fun atrasoAudio(ms: Int) = naLib { it.setPropertyDouble("audio-delay", ms / 1000.0) }
    fun atrasoLegenda(ms: Int) = naLib { it.setPropertyDouble("sub-delay", ms / 1000.0) }
    fun audio(f: Faixa) = naLib { it.setPropertyInt("aid", f.id) }
    fun legenda(f: Faixa?) = naLib {
        // Off first, so the old line does not stay up while the new track is being read.
        it.setPropertyString("sid", "no")
        legendaDesenhada = f != null && !legendaDeTexto(f.codec)
        it.setPropertyBoolean("sub-visibility", legendaDesenhada)
        if (f != null) it.setPropertyInt("sid", f.id)
    }
    /** The network dropped: the same address again, from where the film stands. Tracks and pause are options of the
     *  core and survive the reload. */
    fun recarregar() {
        if (falhou) { ouvinte.mpvFalhou("never started", false, false); return }
        acabou = false
        recarregando = true
        esperando = true
        ouvinte.mpvBuffer(true)
        val de = posMs
        naLib { carregar(it, de, 0) }
    }

    /** Ends everything off the main thread; `depois` runs on `fio` when the core and its audio output are gone. */
    fun fechar(depois: () -> Unit) {
        if (fechado) return
        fechado = true
        principal.removeCallbacks(prazo)
        sv.holder.removeCallback(superficie)
        fio.post {
            val ini = SystemClock.elapsedRealtime()
            try {
                lib?.let { m ->
                    try { m.command(arrayOf("stop")) } catch (e: Throwable) { Log.w(TAG, "[mpv] stop: $e") }
                    try { soltarSuperficie() } catch (e: Throwable) { Log.w(TAG, "[mpv] surface: $e") }
                    m.destroy()
                }
                Log.i(TAG, "[mpv] closed in ${SystemClock.elapsedRealtime() - ini} ms")
            } catch (e: Throwable) { Log.w(TAG, "[mpv] close: $e") }
            finally { lib = null; try { depois() } finally { linha.quitSafely() } }
        }
    }

    // --- on `fio` ---------------------------------------------------------------

    private fun naLib(f: (MpvLib) -> Unit) {
        fio.post {
            val m = lib
            if (m != null && !fechado) try { f(m) } catch (e: Throwable) { Log.w(TAG, "[mpv] ${e.javaClass.simpleName}") }
        }
    }

    // mpv's volume is cubic (gain = (v/100)^3); ours is the amplitude itself, as in ExoPlayer.
    private fun volumeMpv(pct: Int) =
        100.0 * Math.cbrt((GanhoMath.volumePlayer(pct) * GanhoMath.reforco(pct)).toDouble())

    private fun criar() {
        if (fechado) return
        try {
            val m = MpvLib.create(app, eventos)
            lib = m
            for ((nome, valor) in opcoes()) {
                val r = m.setOptionString(nome, valor)
                if (r < 0) Log.w(TAG, "[mpv] option $nome refused ($r)")
            }
            m.init()
            cabecalhos(m)
            m.observeProperty("time-pos", FORMATO_DOUBLE)
            m.observeProperty("duration", FORMATO_DOUBLE)
            m.observeProperty("demuxer-cache-time", FORMATO_DOUBLE)
            m.observeProperty("pause", FORMATO_FLAG)
            m.observeProperty("paused-for-cache", FORMATO_FLAG)
            m.observeProperty("seeking", FORMATO_FLAG)
            m.observeProperty("eof-reached", FORMATO_FLAG)
            m.observeProperty("dwidth", FORMATO_INT)
            m.observeProperty("dheight", FORMATO_INT)
            m.observeProperty("track-list/count", FORMATO_INT)
            m.observeProperty("sub-text", FORMATO_TEXTO)
            m.observeProperty("hwdec-current", FORMATO_TEXTO)
        } catch (e: Throwable) {   // UnsatisfiedLinkError and NoClassDefFoundError included
            Log.w(TAG, "[mpv] could not start: $e")
            quebrado = true
            val m = lib
            lib = null
            try { m?.destroy() } catch (_: Throwable) {}
            principal.post { falhar("could not start") }
        }
    }

    private fun opcoes(): List<Pair<String, String>> {
        val pasta = File(app.filesDir, "mpv").apply { mkdirs() }
        prepararFonte(pasta)
        val ca = certificados(pasta)
        val mib = 1024L * 1024L
        return listOf(
            // Our private folder, never one a person can write to; it only holds the fallback font and the caches.
            "config" to "yes", "config-dir" to pasta.path,
            "tls-verify" to "yes", "tls-ca-file" to ca.path,
            "vo" to "gpu", "gpu-context" to "android", "opengl-es" to "yes", "profile" to "fast",
            "hwdec" to if (pedido.hardware) "mediacodec,mediacodec-copy" else "no",
            "hwdec-codecs" to "h264,hevc,mpeg4,mpeg2video,vp8,vp9,av1",
            "ao" to "audiotrack,opensles", "audio-channels" to if (pedido.estereo) "stereo" else "auto-safe",
            // NvPlayer sizes the SurfaceView to the picture (bars and zoom are its business).
            "keepaspect" to "no", "force-window" to "no",
            "idle" to "yes", "keep-open" to "yes", "keep-open-pause" to "no",
            "volume-max" to "130", "volume" to String.format(Locale.ROOT, "%.2f", volumeMpv(pedido.ganhoPct)),
            "speed" to String.format(Locale.ROOT, "%.2f", pedido.velocidade),
            "audio-delay" to seg(pedido.atrasoAudioMs.toLong()), "sub-delay" to seg(pedido.atrasoLegMs.toLong()),
            "pause" to if (pedido.tocar) "no" else "yes",
            "cache" to "yes", "cache-pause-initial" to "no", "network-timeout" to "30",
            "demuxer-max-bytes" to ((if (pedido.poucaRam) 64L else 150L) * mib).toString(),
            "demuxer-max-back-bytes" to ((if (pedido.poucaRam) 16L else 32L) * mib).toString(),
            "sid" to "no", "sub-visibility" to "no", "sub-auto" to "no", "audio-file-auto" to "no",
            "sub-ass-override" to "no", "ordered-chapters" to "no",
            "ytdl" to "no", "load-scripts" to "no", "osc" to "no", "osd-level" to "0",
            "input-default-bindings" to "no", "input-vo-keyboard" to "no"
        )
    }

    // libass has no system fonts to look at on Android: this one draws whatever the file does not bring along.
    private fun prepararFonte(pasta: File) {
        // Casa (2026-12-29): the font the person chose for subtitles, when there is one.
        val de = AssLegenda.arquivoEscolhido() ?: File(app.filesDir, "res/fonts/Roboto-Regular.ttf")
        val para = File(pasta, "subfont.ttf")
        if (!de.exists()) return
        try {
            if (para.length() == de.length() && para.readBytes().contentEquals(de.readBytes())) return
            de.copyTo(para, true)
        } catch (e: Exception) { Log.w(TAG, "[mpv] font: $e") }
    }

    // mpv's TLS does not know Android's certificates: the system ones are written to a file. FFmpeg refuses the
    // whole file when a single certificate in it cannot be read, so only the ordinary key types go in. If the file
    // cannot be made, https simply fails: a connection is never opened without checking who answers.
    private fun certificados(pasta: File): File {
        val arq = File(pasta, "cacert.pem")
        val idade = System.currentTimeMillis() - arq.lastModified()
        if (arq.length() > 0 && idade in 0..CA_VALIDADE_MS) return arq
        try {
            val ks = KeyStore.getInstance("AndroidCAStore").apply { load(null) }
            val sb = StringBuilder()
            var n = 0
            for (nome in ks.aliases()) {
                if (!nome.startsWith("system:")) continue   // like the app: certificates added by hand are not trusted
                val c = ks.getCertificate(nome) as? X509Certificate ?: continue
                val chave = c.publicKey
                val serve = (chave is RSAPublicKey && chave.modulus.bitLength() in 2048..4096) ||
                    (chave is ECPublicKey && chave.params.curve.field.fieldSize in setOf(256, 384, 521))
                if (!serve || !c.sigAlgName.uppercase(Locale.ROOT).startsWith("SHA")) continue
                sb.append("-----BEGIN CERTIFICATE-----\n")
                    .append(Base64.encodeToString(c.encoded, Base64.NO_WRAP).chunked(64).joinToString("\n"))
                    .append("\n-----END CERTIFICATE-----\n")
                n++
            }
            if (n > 0) {
                val tmp = File(pasta, "cacert.tmp")
                tmp.writeText(sb.toString())
                if (!tmp.renameTo(arq)) Log.w(TAG, "[mpv] certificates: rename failed")
            }
            Log.i(TAG, "[mpv] certificates: $n")
        } catch (e: Exception) { Log.w(TAG, "[mpv] certificates: $e") }
        return arq
    }

    private fun cabecalhos(m: MpvLib) {
        var ua = if (TipoMidia.querNavegador(pedido.url)) TipoMidia.NAVEGADOR else System.getProperty("http.agent") ?: ""
        for (l in pedido.cabecalhos.split('\n')) {
            val i = l.indexOf(':')
            if (i <= 0) continue
            val nome = l.substring(0, i).trim()
            val valor = l.substring(i + 1).trim()   // also drops a \r
            if (nome.isEmpty() || nome.equals("Range", true)) continue
            if (nome.equals("User-Agent", true)) ua = valor
            // "append" takes the value whole: a comma inside it is not a separator.
            else m.command(arrayOf("change-list", "http-header-fields", "append", "$nome: $valor"))
        }
        if (ua.isNotEmpty()) m.setPropertyString("user-agent", ua)
    }

    private fun anexar(s: Surface) {
        val m = lib ?: return
        if (fechado || anexada || !s.isValid) return
        try {
            m.attachSurface(s)
            anexada = true
            m.setPropertyString("force-window", "yes")
            m.setPropertyString("vo", "gpu")
            if (!carregou) { carregou = true; carregar(m, pedido.inicioMs.toLong(), pedido.fracao) }
        } catch (e: Throwable) {
            Log.w(TAG, "[mpv] surface: $e")
            principal.post { falhar("surface") }
        }
    }

    private fun medir(largura: Int, altura: Int) {
        if (largura <= 1 || altura <= 1 || fechado) return
        try { lib?.setPropertyString("android-surface-size", "${largura}x$altura") }
        catch (e: Throwable) { Log.w(TAG, "[mpv] surface size: $e") }
    }

    private fun soltarSuperficie() {
        val m = lib ?: return
        if (!anexada) return
        anexada = false
        m.setPropertyString("vo", "null")
        m.setPropertyString("force-window", "no")
        m.detachSurface()
    }

    private fun carregar(m: MpvLib, ms: Long, fracao: Int) {
        val url = if (pedido.url.startsWith("http", true)) pedido.url.substringBefore('#') else pedido.url
        val inicio = when {
            ms > 0 -> "start=${seg(ms)},"
            fracao > 0 -> "start=${fracao / 100}.${"%02d".format(Locale.ROOT, fracao % 100)}%,"
            else -> ""
        }
        // hr-seek=no only for the start: the picture comes from the key frame before the saved point at once, instead
        // of decoding every frame up to it (as aoQuadroChave does for Media3).
        m.command(arrayOf("loadfile", url, "replace", "-1", "${inicio}hr-seek=no"))
    }

    private fun lerFaixas() {
        val m = lib ?: return
        val audios = ArrayList<Faixa>()
        val legendas = ArrayList<Faixa>()
        val n = (m.getPropertyInt("track-list/count") ?: 0).coerceAtMost(200)
        for (i in 0 until n) {
            val p = "track-list/$i"
            val tipo = m.getPropertyString("$p/type") ?: continue
            if (tipo != "audio" && tipo != "sub") continue
            val lista = if (tipo == "audio") audios else legendas
            if (lista.size >= FAIXAS_MAX) continue
            lista.add(Faixa(m.getPropertyInt("$p/id") ?: continue,
                m.getPropertyString("$p/lang") ?: "", m.getPropertyString("$p/title") ?: "",
                m.getPropertyString("$p/codec") ?: "",
                if (tipo == "audio") m.getPropertyInt("$p/demux-channel-count") ?: 0 else 0,
                m.getPropertyBoolean("$p/default") == true, m.getPropertyBoolean("$p/forced") == true,
                m.getPropertyBoolean("$p/hearing-impaired") == true, m.getPropertyBoolean("$p/selected") == true))
        }
        val fps = m.getPropertyDouble("container-fps")?.toFloat() ?: -1f
        naTela { ouvinte.mpvArquivo(audios, legendas, fps) }
    }

    // --- events -----------------------------------------------------------------

    private inline fun naTela(crossinline f: () -> Unit) { principal.post { if (!fechado && !falhou) f() } }

    private val eventos = object : MpvLib.Ouvinte {
        override fun event(eventId: Int) {
            if (eventId == EV_ARQUIVO) naLib { lerFaixas() }
            else if (eventId == EV_RECOMECOU) naLib { m ->
                val larg = m.getPropertyInt("dwidth") ?: 0
                val alt = m.getPropertyInt("dheight") ?: 0
                val pos = ((m.getPropertyDouble("time-pos") ?: 0.0) * 1000).toLong()
                naTela { recomecou(pos, larg, alt) }
            }
        }
        override fun eventEndFile(reason: Int, error: Int) {
            if (reason == FIM_ERRO) naTela { falhar("end of file, error $error") }
        }
        override fun eventProperty(property: String, value: Double) {
            val ms = (value * 1000).toLong()
            when (property) {
                "time-pos" -> posMs = ms
                "demuxer-cache-time" -> bufferFimMs = ms
                "duration" -> { durMs = ms; naTela { if (pronto) ouvinte.mpvDuracao(ms) } }
            }
        }
        override fun eventProperty(property: String, value: Boolean) {
            when (property) {
                "pause" -> naTela { if (pronto) ouvinte.mpvPausa(value) }
                "paused-for-cache" -> naTela { cacheVazio = value; avisarEspera() }
                "seeking" -> naTela { buscando = value; avisarEspera() }
                "eof-reached" -> if (value) naTela { fim() }
            }
        }
        override fun eventProperty(property: String, value: Long) {
            when (property) {
                "dwidth" -> naTela { w = value.toInt(); tamanho() }
                "dheight" -> naTela { h = value.toInt(); tamanho() }
                // A transport stream can announce a track late.
                "track-list/count" -> naLib { lerFaixas() }
            }
        }
        override fun eventProperty(property: String, value: String) {
            when (property) {
                "sub-text" -> naLib { if (!legendaDesenhada) naTela { ouvinte.mpvLegenda(value.trim()) } }
                "hwdec-current" -> naTela { ouvinte.mpvDecoder(if (value.isEmpty() || value == "no") "mpv: software" else "mpv: $value") }
            }
        }
        override fun eventProperty(property: String) {   // became unavailable
            if (property == "sub-text") naTela { ouvinte.mpvLegenda("") }
        }
    }

    private fun recomecou(pos: Long, larg: Int, alt: Int) {
        if (pronto) {
            if (!recarregando) return
            // Back after recarregar(): the C side waits for "buffer full" and "playing", as Media3 says them.
            recarregando = false
            esperando = false
            ouvinte.mpvBuffer(false)
            ouvinte.mpvPausa(!tocar)
            avisarEspera()
            return
        }
        // Sound without a picture is not what was asked: mpv has no decoder for this video either.
        if (larg <= 0 || alt <= 0) { falhar("no picture"); return }
        pronto = true
        w = larg; h = alt
        principal.removeCallbacks(prazo)
        ouvinte.mpvPronto(pos, durMs, larg, alt)
    }

    private fun tamanho() { if (pronto && w > 0 && h > 0) ouvinte.mpvTamanho(w, h) }

    private fun avisarEspera() {
        val e = cacheVazio || buscando
        if (!pronto || recarregando || e == esperando) return
        esperando = e
        ouvinte.mpvBuffer(e)
    }

    // keep-open also reports the end when the network cut the file short. Taken for the real end, the episode would be
    // marked as watched: with more than 30 s missing (or a length nobody knows) it is a drop, and the C side
    // reconnects. The same point twice means the file really stops there: with a tenth of it still missing that is a
    // broken source, never a finished episode.
    private fun fim() {
        if (!pronto || acabou) return
        acabou = true
        val pos = posMs
        val dur = durMs
        val repetido = fimAnteriorMs >= 0 && Math.abs(pos - fimAnteriorMs) < 5_000L
        fimAnteriorMs = pos
        val falta = dur - pos
        if ((dur <= 0 || falta > FIM_FOLGA_MS) && !repetido) {
            Log.w(TAG, "[mpv] stream ended at $pos of $dur ms")
            ouvinte.mpvFalhou("stream cut", true, true)
        } else if (dur > 0 && falta > maxOf(FIM_FOLGA_MS, dur / 10)) {
            Log.w(TAG, "[mpv] the file stops at $pos of $dur ms")
            ouvinte.mpvFalhou("file cut short", true, false)
        } else ouvinte.mpvFim()
    }

    private fun falhar(motivo: String) {
        if (fechado || falhou) return
        // After the first picture the C side may ask to reconnect on this same core: only a first opening is final.
        // It may be playing sound over nothing: silent until NvPlayer closes it.
        if (!pronto) { falhou = true; principal.removeCallbacks(prazo); pausar(true) }
        Log.w(TAG, "[mpv] failed: $motivo (played=$pronto)")
        ouvinte.mpvFalhou(motivo, pronto, true)
    }

    // Last in the class on purpose: `fio` starts using the fields above (eventos too) while this still runs.
    init {
        fio.post { criar() }
        sv.holder.addCallback(superficie)
        val s = sv.holder.surface
        if (s != null && s.isValid) {
            val q = sv.holder.surfaceFrame
            fio.post { anexar(s); medir(q.width(), q.height()) }
        }
        principal.postDelayed(prazo, PRAZO_PRONTO_MS)
    }
}
