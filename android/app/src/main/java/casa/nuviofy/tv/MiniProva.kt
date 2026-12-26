package casa.nuviofy.tv

import android.graphics.Bitmap
import android.media.MediaCodec
import android.media.MediaCodecInfo
import android.media.MediaCodecList
import android.media.MediaFormat
import android.net.Uri
import android.os.SystemClock
import android.util.Log
import androidx.media3.common.util.UnstableApi
import androidx.media3.datasource.DataSource
import androidx.media3.datasource.DataSpec
import androidx.media3.datasource.DefaultHttpDataSource
import androidx.media3.datasource.TransferListener
import androidx.media3.exoplayer.MediaExtractorCompat
import androidx.media3.extractor.DefaultExtractorsFactory
import java.io.File
import java.util.concurrent.atomic.AtomicInteger
import java.util.concurrent.atomic.AtomicLong

// Casa (2026-12-26): MEASURING TOOL, not a feature. The owner asked for seek-bar thumbnails made by the TV when Seekr
// has none (G508); before writing them we need to know what one costs on the Mi Box while a film plays. Only keyframes
// are decoded, on a second connection, with one decoder kept open for the whole run, as the real thing would do.
//
// Armed by a link (see deeplink.c), and only where `setprop debug.nuviofy.testes 1` was run:
//   nuviofy://debug/miniature[/auto|hw|sw[/N]]   N points spread over the film (default 20, at most 200)
//   nuviofy://debug/miniature/stop
// It is armed BEFORE opening the film: a link delivered during playback pauses the activity and would spoil the
// measure. The run waits for the film, lets one minute go by as the yardstick, then starts. Nothing is shown and
// nothing is saved; the results are the `[mini-prova]` lines in the log. The film's address is never logged.
@UnstableApi
object MiniProva {
    private const val TAG = "nuvio"
    private const val ESPERA_FILME_MS = 15 * 60_000L
    private const val CONTROLE_MS = 60_000L
    private const val QUADRO_TETO_MS = 8_000L
    private const val MEM_MIN_MB = 120L
    private const val DUR_MIN_MS = 5 * 60_000L   // shorter: a trailer
    private val geracao = AtomicInteger()
    private var fio: Thread? = null   // UI thread only (armar)

    // "kind\ndurationMs\nplaying\nbufferingMs\nurl\nheaders", UTF-8; null with nothing open.
    // kind: 1 = plain file; 0 = live, one-connection account or local torrent, never touched by this test.
    @JvmStatic private external fun nativeFilme(): ByteArray?

    private class Filme(val serve: Boolean, val durMs: Long, val toca: Boolean, val esperaMs: Long,
                        val url: String, val cab: String)

    private fun filme(): Filme? {
        val p = (nativeFilme() ?: return null).toString(Charsets.UTF_8).split('\n', limit = 6)
        if (p.size < 6) return null
        return Filme(p[0] == "1", p[1].toLongOrNull() ?: 0L, p[2] == "1", p[3].toLongOrNull() ?: 0L, p[4], p[5])
    }

    private fun diz(s: String) { Log.i(TAG, "[mini-prova] $s") }

    // An exception text can carry the address: only its kind is logged.
    private fun nomeDe(e: Throwable): String = e.javaClass.simpleName +
        (if (e is MediaCodec.CodecException) " ${e.diagnosticInfo}" else "")

    private fun memLivreMb(): Long = try {
        File("/proc/meminfo").useLines { ls ->
            ls.firstOrNull { it.startsWith("MemAvailable:") }?.filter { it.isDigit() }?.toLongOrNull()?.div(1024) ?: -1L
        }
    } catch (_: Exception) { -1L }

    @JvmStatic fun armar(pedido: String) {
        val minha = geracao.incrementAndGet()   // a new request, or "stop", ends the run in progress
        val p = pedido.split('/').filter { it.isNotEmpty() }
        if (p.firstOrNull() == "stop") { diz("fermata"); return }
        val modo = p.firstOrNull() ?: "auto"
        if (modo != "auto" && modo != "hw" && modo != "sw") { diz("modo sconosciuto"); return }
        val pontos = (p.getOrNull(1)?.toIntOrNull() ?: 20).coerceIn(1, 200)
        diz("armata: decodificatore=$modo punti=$pontos, aspetto un film")
        val anterior = fio
        fio = Thread({
            android.os.Process.setThreadPriority(android.os.Process.THREAD_PRIORITY_BACKGROUND)
            try { anterior?.join(15_000) } catch (_: InterruptedException) { }   // its decoder must be gone
            try { correr(minha, modo, pontos) }
            catch (e: Exception) { diz("interrotta: ${nomeDe(e)}") }
            catch (_: OutOfMemoryError) { diz("interrotta: memoria finita") }
        }, "nv-mini-prova").also { it.start() }
    }

    private fun correr(minha: Int, modo: String, pontos: Int) {
        val velha = { minha != geracao.get() }
        // The film: long enough, playing and with an address of its own.
        val limite = SystemClock.elapsedRealtime() + ESPERA_FILME_MS
        var f: Filme? = null
        while (!velha() && SystemClock.elapsedRealtime() < limite) {
            f = filme()?.takeIf { it.toca && it.durMs >= DUR_MIN_MS }
            if (f != null) break
            SystemClock.sleep(1000)
        }
        if (velha()) return
        val alvo = f ?: run { diz("nessun film aperto in 15 minuti"); return }
        if (!alvo.serve) { diz("diretta, IPTV o torrent: la prova non si fa"); return }
        diz("film da ${alvo.durMs / 60000} min: un minuto di confronto senza miniature, MemAvailable=${memLivreMb()}MB")
        val outro = { filme()?.url != alvo.url }
        val fimControle = SystemClock.elapsedRealtime() + CONTROLE_MS
        while (SystemClock.elapsedRealtime() < fimControle) {
            if (velha() || outro()) { diz("film chiuso o cambiato: fine"); return }
            SystemClock.sleep(1000)
        }
        diz("confronto finito, comincio. MemAvailable=${memLivreMb()}MB")
        medir(alvo, modo, pontos, velha) { velha() || outro() }
    }

    private fun medir(f: Filme, modo: String, pontos: Int, velha: () -> Boolean, parar: () -> Boolean) {
        val baixados = AtomicLong()
        val conta = object : TransferListener {
            override fun onTransferInitializing(source: DataSource, dataSpec: DataSpec, isNetwork: Boolean) {}
            override fun onTransferStart(source: DataSource, dataSpec: DataSpec, isNetwork: Boolean) {}
            override fun onBytesTransferred(source: DataSource, dataSpec: DataSpec, isNetwork: Boolean, bytesTransferred: Int) {
                baixados.addAndGet(bytesTransferred.toLong())
            }
            override fun onTransferEnd(source: DataSource, dataSpec: DataSpec, isNetwork: Boolean) {}
        }
        // Same connection as QuadroSoft.
        val http = DefaultHttpDataSource.Factory().setAllowCrossProtocolRedirects(true)
            .setConnectTimeoutMs(6000).setReadTimeoutMs(6000)
        val props = HashMap<String, String>()
        for (l in f.cab.split('\n')) {
            val i = l.indexOf(':'); if (i <= 0) continue
            val nome = l.substring(0, i).trim(); val valor = l.substring(i + 1).trim()
            if (nome.equals("User-Agent", true)) http.setUserAgent(valor) else if (nome.isNotEmpty()) props[nome] = valor
        }
        http.setDefaultRequestProperties(props)
        val fabrica = DataSource.Factory { http.createDataSource().also { it.addTransferListener(conta) } }
        val ex = MediaExtractorCompat(DefaultExtractorsFactory(), fabrica)
        var codec: MediaCodec? = null
        try {
            val t0 = SystemClock.elapsedRealtime()
            ex.setDataSource(Uri.parse(f.url.substringBefore('#')), 0)
            var faixa = -1
            var fmt: MediaFormat? = null
            for (i in 0 until ex.trackCount) {
                val t = ex.getTrackFormat(i)
                val m = t.getString(MediaFormat.KEY_MIME) ?: continue
                if (!m.startsWith("video/") || m == "video/dolby-vision") continue
                faixa = i; fmt = t
            }
            if (fmt == null) { diz("nessuna traccia video leggibile"); return }
            ex.selectTrack(faixa)
            val w = fmt.getInteger(MediaFormat.KEY_WIDTH); val h = fmt.getInteger(MediaFormat.KEY_HEIGHT)
            fmt.setInteger(MediaFormat.KEY_MAX_INPUT_SIZE, (w * h * 3 / 4).coerceIn(1 shl 20, 6 shl 20))
            fmt.setInteger(MediaFormat.KEY_COLOR_FORMAT, MediaCodecInfo.CodecCapabilities.COLOR_FormatYUV420Flexible)
            val mime = fmt.getString(MediaFormat.KEY_MIME)!!
            diz("file aperto in ${SystemClock.elapsedRealtime() - t0}ms, ${baixados.get() / 1024}KB: $mime ${w}x$h")

            val soft = { n: String -> n.startsWith("c2.android.") || n.startsWith("OMX.google.") }
            val todos = MediaCodecList(MediaCodecList.REGULAR_CODECS).codecInfos
                .filter { c -> !c.isEncoder && !c.name.contains("secure") && c.supportedTypes.any { it.equals(mime, true) } }
            for (c in todos) diz("disponibile: ${c.name}, istanze dichiarate=" +
                try { c.getCapabilitiesForType(mime).maxSupportedInstances.toString() } catch (_: Exception) { "?" })
            val hardPrimeiro = w > 1920 || h > 1088
            val nomes = todos.map { it.name }.distinct()
                .filter { modo == "auto" || soft(it) == (modo == "sw") }
                .sortedBy { if (soft(it) != hardPrimeiro) 0 else 1 }.take(3)
            // THE FIRST QUESTION: does the box open one more decoder while the film holds its own?
            var nome = ""
            for (n in nomes) {
                if (parar()) return
                val t = SystemClock.elapsedRealtime()
                val c = abrirCodec(n, fmt)
                diz("apertura di $n: ${if (c != null) "riuscita" else "rifiutata"} in ${SystemClock.elapsedRealtime() - t}ms")
                if (c != null) { codec = c; nome = n; break }
            }
            if (nome.isEmpty()) { diz("nessun decodificatore si apre insieme al film: fine"); return }

            var bons = 0; var falhas = 0; var seguidas = 0
            var soma = 0L; var pior = 0L; var kb = 0L; var memMin = Long.MAX_VALUE
            for (i in 0 until pontos) {
                if (parar()) { diz("film chiuso o prova fermata"); break }
                val mem = memLivreMb()
                if (mem in 0 until MEM_MIN_MB) { diz("solo ${mem}MB liberi: fine"); memMin = minOf(memMin, mem); break }
                val posUs = f.durMs * 1000L * (2L * i + 1L) / (2L * pontos)
                val antes = baixados.get()
                val ini = SystemClock.elapsedRealtime()
                var rede = 0L; var dec = 0L; var conv = 0L; var nota = "ok"; var chaveS = -1L
                try {
                    ex.seekTo(posUs, MediaExtractorCompat.SEEK_TO_PREVIOUS_SYNC)
                    chaveS = if (ex.sampleTime < 0) -1L else ex.sampleTime / 1_000_000L
                    val c = codec ?: abrirCodec(nome, fmt) ?: throw IllegalStateException("decoder")
                    codec = c
                    val q = quadroChave(c, ex, fmt, velha) { rede = SystemClock.elapsedRealtime() - ini }
                    val tc = SystemClock.elapsedRealtime()
                    dec = tc - ini - rede
                    if (q == null) nota = "nessuna immagine" else {
                        val b = q()
                        conv = SystemClock.elapsedRealtime() - tc
                        if (b == null) nota = "immagine illeggibile"
                        else { if (QuadroSoft.ruidoso(b)) nota = "rumore" else if (preto(b)) nota = "nera"; b.recycle() }
                    }
                    // flush: ready for the next point, and returns every buffer. With no picture out, the decoder may
                    // have lost its configuration with the flush: a new one is opened, and the log shows the cost.
                    if (q == null) { soltar(c); codec = null } else c.flush()
                } catch (e: Exception) {
                    nota = nomeDe(e)
                    soltar(codec); codec = null   // a codec that failed is not used again
                }
                val total = SystemClock.elapsedRealtime() - ini
                val kbAgora = (baixados.get() - antes) / 1024
                val depois = memLivreMb()
                if (depois >= 0) memMin = minOf(memMin, depois)
                val ag = filme()
                // A black picture is a valid result (a dark scene): it counts, and the note says so.
                if (nota == "ok" || nota == "nera") { bons++; seguidas = 0; soma += total; pior = maxOf(pior, total); kb += kbAgora }
                else { falhas++; seguidas++ }
                diz("punto ${i + 1}/$pontos chiave=${chaveS}s totale=${total}ms rete=${rede}ms decodifica=${dec}ms " +
                    "conversione=${conv}ms ${kbAgora}KB $nome MemAvailable=${depois}MB " +
                    "film=${if (ag?.toca == true) "in riproduzione" else "fermo"} attesa=${ag?.esperaMs ?: 0}ms esito=$nota")
                if (seguidas >= 3) { diz("tre errori di fila: fine"); break }
            }
            diz("riassunto: $nome riusciti=$bons falliti=$falhas media=${if (bons > 0) soma / bons else 0}ms " +
                "peggiore=${pior}ms ${if (bons > 0) kb / bons else 0}KB l'uno " +
                "MemAvailable minima=${if (memMin == Long.MAX_VALUE) -1L else memMin}MB")
        } finally {
            soltar(codec)
            ex.release()
        }
    }

    private fun abrirCodec(nome: String, fmt: MediaFormat): MediaCodec? {
        var c: MediaCodec? = null
        return try {
            c = MediaCodec.createByCodecName(nome)
            c.configure(fmt, null, null, 0)
            c.start()
            c
        } catch (e: Exception) { diz("$nome: ${nomeDe(e)}"); soltar(c); null }
    }

    private fun soltar(c: MediaCodec?) {
        if (c == null) return
        try { c.stop() } catch (_: Exception) { }
        try { c.release() } catch (_: Exception) { }
    }

    // One keyframe in, then end of stream so that the decoder hands it out at once. The returned function converts
    // the picture, and is called before the flush that takes the buffer back; null = nothing came out in time.
    private fun quadroChave(c: MediaCodec, ex: MediaExtractorCompat, fmt: MediaFormat, velha: () -> Boolean,
                            lido: () -> Unit): (() -> Bitmap?)? {
        val fim = SystemClock.elapsedRealtime() + QUADRO_TETO_MS
        val info = MediaCodec.BufferInfo()
        var etapa = 0   // 0 = keyframe, 1 = end of stream, 2 = only waiting
        while (SystemClock.elapsedRealtime() < fim && !velha()) {
            if (etapa < 2) {
                val i = c.dequeueInputBuffer(5_000)
                if (i >= 0) {
                    val n = if (etapa == 0) ex.readSampleData(c.getInputBuffer(i)!!, 0) else -1
                    if (etapa == 0) lido()
                    if (n >= 0) { c.queueInputBuffer(i, 0, n, ex.sampleTime, 0); etapa = 1 }
                    else { c.queueInputBuffer(i, 0, 0, 0, MediaCodec.BUFFER_FLAG_END_OF_STREAM); etapa = 2 }
                }
            }
            val o = c.dequeueOutputBuffer(info, if (etapa == 2) 20_000 else 0)
            if (o < 0) continue
            if (info.size > 0) {
                return {
                    val img = c.getOutputImage(o)
                    if (img == null) null
                    else try { QuadroSoft.converter(img, c.getOutputFormat(o), fmt) } finally { img.close() }
                }
            }
            c.releaseOutputBuffer(o, false)
            if (info.flags and MediaCodec.BUFFER_FLAG_END_OF_STREAM != 0) return null
        }
        return null
    }

    private fun preto(b: Bitmap): Boolean {
        val linha = IntArray(b.width)
        var y = 0
        while (y < b.height) {
            b.getPixels(linha, 0, b.width, 0, y, b.width, 1)
            for (p in linha) if ((p shr 16 and 255) + (p shr 8 and 255) + (p and 255) > 60) return false
            y += 8
        }
        return true
    }
}
