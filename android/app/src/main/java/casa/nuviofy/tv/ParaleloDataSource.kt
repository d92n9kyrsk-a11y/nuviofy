package casa.nuviofy.tv

import android.net.Uri
import android.util.Log
import androidx.media3.common.C
import androidx.media3.exoplayer.upstream.DefaultLoadErrorHandlingPolicy
import androidx.media3.exoplayer.upstream.LoadErrorHandlingPolicy
import androidx.media3.datasource.BaseDataSource
import androidx.media3.datasource.DataSource
import androidx.media3.datasource.DataSpec
import androidx.media3.datasource.HttpDataSource
import java.io.IOException
import java.io.InputStream
import java.io.InterruptedIOException
import java.net.HttpURLConnection
import java.net.URL
import java.util.Collections
import java.util.concurrent.ExecutorService
import java.util.concurrent.Executors
import java.util.concurrent.Future
import java.util.concurrent.TimeUnit

// MULTI-CONNECTION DOWNLOAD FOR PROGRESSIVE VIDEO FILES (MKV/MP4).
//
// WHY: Android caps the receive buffer of ONE TCP connection (on the TCL Smart TV Pro,
// the maximum tcp_rmem is 2 MB; an ordinary app does not go past 1 MB per socket). At
// 250 ms of distance that gives about 20 Mbps per connection, exactly the 18 Mbps that the
// app's speed test averaged against the debrid in Europe, versus 60 on the LG and ~300 on a
// speedtest with a nearby server (measured on 30/09/2026: Hetzner USA 27 Mbps on the TV,
// 97 on the Mac on the same network). Several connections add up: the file comes in Range
// pieces downloaded at the same time and handed to ExoPlayer IN ORDER.
//
// It only applies to http(s) that is not an HLS/DASH manifest/segment (those are already
// small pieces) and only if the server honors Range (206 with Content-Range). Otherwise it
// returns the single-connection stream, like DefaultHttpDataSource.
internal class FalhaDownloadParalelo(causa: IOException) : IOException(causa)

// Casa (2026-12-17): a piece refused with a plain HTTP status. It keeps the status so NvPlayer can tell an
// expired debrid link (404/410 from the CDN, B13) from a network drop: the message alone was "HTTP 404 no
// pedaco ..." inside a FalhaDownloadParalelo, which Media3 reports as 2000 (unspecified IO).
internal class RespostaHttp(val status: Int, msg: String) : IOException(msg)

// Casa (2026-12-17): HTTP 429 (Too Many Requests) from a host. Not a FalhaDownloadParalelo: when our own
// retries run out, the Loader may still retry later, because the host only asked us to slow down.
internal class Limitado429(val host: String, val esperaMs: Long) : IOException("HTTP 429 de $host")

// Casa (2026-12-17): per-host brake for HTTP 429 (GitHub #11: TorBox answered 429 to the 4 parallel
// connections plus the subtitle reader's extra ones, and the source died with FalhaDownloadParalelo).
// Process-wide, because each Media3 opening is a new ParaleloDataSource. After a 429 the host is
// paused for its Retry-After, and for MODO_UNICO_MS it gets one connection at a time from this app's
// player: a new opening goes single-connection and the pieces of an opening already parallel queue
// on one permit. The subtitle reader in C (mkvass) is told too, and keeps one extra connection.
internal object FreioHost {
    private const val TAG = "nuvio-paralelo"
    const val MODO_UNICO_MS = 10L * 60 * 1000
    private const val ESPERA_PADRAO_MS = 5000L
    private const val ESPERA_MIN_MS = 2000L
    private const val ESPERA_MAX_MS = 30000L

    private class Estado {
        @Volatile var pausaAte = 0L
        @Volatile var unicoAte = 0L
        val vaga = java.util.concurrent.Semaphore(1, true)
    }
    private val hosts = java.util.concurrent.ConcurrentHashMap<String, Estado>()
    // Injectable for the JVM tests (SystemClock and the native call do not exist there).
    @Volatile var agora: () -> Long = { android.os.SystemClock.elapsedRealtime() }
    @Volatile var avisarNativo: (Long) -> Unit = { ms -> NvPlayer.nativeFreioHost(ms) }

    private fun chave(u: URL): String = (u.host ?: "").lowercase()
    private fun estado(u: URL): Estado = hosts.getOrPut(chave(u)) { Estado() }

    // Retry-After is seconds or an HTTP date (RFC 9110, section 10.2.3).
    fun esperaDe(retryAfter: String?): Long {
        val v = retryAfter?.trim().orEmpty()
        val ms = v.toLongOrNull()?.let { it * 1000 } ?: try {
            val f = java.text.SimpleDateFormat("EEE, dd MMM yyyy HH:mm:ss zzz", java.util.Locale.US)
            f.timeZone = java.util.TimeZone.getTimeZone("GMT")
            f.parse(v)!!.time - System.currentTimeMillis()
        } catch (_: Exception) { ESPERA_PADRAO_MS }
        return ms.coerceIn(ESPERA_MIN_MS, ESPERA_MAX_MS)
    }

    // Casa (2026-12-29): B86. Cloudflare R2, where HDHub keeps its films, answers 429 "unable to allocate sufficient
    // bandwidth" when the bucket is busy: 19 of 36 openings on 29/12, even one at a time. It is a coin toss, not a quota
    // of ours: asking again soon got in after 4 s on average (Nuvio does that), waiting its Retry-After of 5 s each time
    // took 10 s and up to 27, past the 15 s in which the core gives the source up. So one connection from the start
    // (every extra one is another toss) and the short pause.
    fun vazaoCurta(u: URL): Boolean = chave(u).endsWith(".r2.cloudflarestorage.com")

    fun registrar(u: URL, retryAfter: String?): Long {
        val ms = if (vazaoCurta(u)) ESPERA_MIN_MS else esperaDe(retryAfter)
        val e = estado(u)
        val t = agora()
        val novo = e.unicoAte <= t
        e.pausaAte = maxOf(e.pausaAte, t + ms)
        e.unicoAte = t + MODO_UNICO_MS
        if (novo) Log.w(TAG, "HTTP 429 de ${u.host}: pausa de ${ms / 1000} s e uma conexao por vez por ${MODO_UNICO_MS / 60000} min")
        try { avisarNativo(MODO_UNICO_MS) } catch (_: Throwable) {}
        return ms
    }

    // Casa (2026-12-29): B86. The host refused the parallel pieces but served one continuous request: one connection at a
    // time for MODO_UNICO_MS, with no pause (it did not ask for one).
    fun soUma(u: URL) {
        estado(u).unicoAte = agora() + MODO_UNICO_MS
        try { avisarNativo(MODO_UNICO_MS) } catch (_: Throwable) {}
    }

    fun esperaMs(u: URL): Long { val e = hosts[chave(u)] ?: return 0L; return (e.pausaAte - agora()).coerceAtLeast(0L) }
    fun freado(u: URL): Boolean { if (vazaoCurta(u)) return true; val e = hosts[chave(u)] ?: return false; return e.unicoAte > agora() }
    fun vaga(u: URL): java.util.concurrent.Semaphore = estado(u).vaga
    internal fun zerar() = hosts.clear()
}

// DESTINATION OF THE ADDON LINK, per player session. The addon link (AIOStreams, Torrentio,
// MediaFusion...) redirects to the debrid's CDN, and each new Media3 opening (the index at the
// end of the file, going back to the start, each seek) paid that redirect again: 1-2 s with
// Torrentio, up to 10 s with MediaFusion on the Shield (16/10/2026). With the destination
// saved, the next opening goes straight to the CDN; if it refuses (expired link, 403/410) or
// drops, it goes back ONCE to the addon link, which asks for a new one. Same idea as the
// cdnlink.c of the .tpk (PR #567), here inside the DataSource itself. It never logs the
// destination: the CDN link carries a token.
class DestinosAddon(private val agora: () -> Long = { android.os.SystemClock.elapsedRealtime() }) {
    companion object {
        // TorBox gives the CDN link for ~3 h; the rest of the path covers the leftover.
        const val VALIDADE_MS = 2L * 60 * 60 * 1000
    }
    private var original: String? = null
    private var destino: URL? = null
    private var tamanho = -1L
    private var desde = 0L

    @Synchronized fun buscar(orig: String): URL? =
        if (orig == original && agora() - desde < VALIDADE_MS) destino else null

    // Size of the file that the saved destination served (-1 = unknown). An "OK" answer from the
    // destination with a DIFFERENT size is not this file: an expired CDN can answer 200 with an error
    // clip instead of 403.
    @Synchronized fun tamanhoDe(orig: String): Long = if (orig == original) tamanho else -1L

    // It only saves a real redirect (different host).
    @Synchronized fun lembrar(orig: String, fim: URL, total: Long = -1L) {
        val o = try { URL(orig) } catch (_: java.net.MalformedURLException) { return }
        if (fim.host.isNullOrEmpty() || fim.host.equals(o.host, true)) return
        if (orig == original && fim == destino && (total <= 0 || total == tamanho)) return
        original = orig; destino = fim; tamanho = if (total > 0) total else -1L; desde = agora()
    }

    @Synchronized fun esquecer(orig: String) {
        if (orig == original) { original = null; destino = null }
    }
}

// Casa (2026-12-22): resuming an MKV reads its head, jumps to the index at the end and then asks for the head AGAIN,
// only for Media3 to drop that request at once and jump to the resume point. The dropped request is not free: the
// loader has to finish connecting before it can leave (0.6 s on the Mi Box with TorBox). When a session starts from a
// saved position, that one opening waits a moment before touching the network: the jump interrupts it for free.
class VoltaDoIndice {
    private var ultima = 0L
    private var usada = false
    @Synchronized fun esperar(pos: Long): Boolean {
        val volta = !usada && pos in 1 until CABECA && ultima >= CABECA
        ultima = pos
        if (volta) usada = true
        return volta
    }
    companion object {
        const val CABECA = 1L shl 20
        // The jump came 80 ms after the index was read; without one the head is asked for after this wait.
        const val ESPERA_MS = 250L
    }
}

/** Does not repeat in the Loader the retry cycle that this DataSource has already exhausted. */
// Casa (2026-12-12): umaVez = a panel's recording. A retry would start the file over; core reopens it from where it was.
internal class PoliticaErroParalelo(private val umaVez: Boolean = false) : DefaultLoadErrorHandlingPolicy() {
    override fun getRetryDelayMsFor(loadErrorInfo: LoadErrorHandlingPolicy.LoadErrorInfo): Long {
        if (umaVez) return C.TIME_UNSET
        var causa: Throwable? = loadErrorInfo.exception
        repeat(16) {
            if (causa is FalhaDownloadParalelo) return C.TIME_UNSET
            causa = causa?.cause ?: return super.getRetryDelayMsFor(loadErrorInfo)
        }
        return super.getRetryDelayMsFor(loadErrorInfo)
    }
}

// Casa (2026-12-23): THE END OF THE FILE, ASKED FOR AT ONCE. Before the first frame Media3 reads the head of an MKV,
// then jumps to the index (Cues) in the last MBs, then to the resume point: three openings in a row. On the Mi Box
// with TorBox the jump to the end cost 3-4.5 s for 186 KB (Concrete Utopia, the CDN's cold tail) and only started
// after the head. Now the first opening of a session that knows the file size also starts, on its own thread, one
// request for the last TAMANHO bytes; when Media3 jumps there, the bytes are served from memory (or the opening waits
// for that same request instead of starting another). One request per session, the one Media3 would make anyway.
class CaudaAntecipada(private val ua: String?, private val props: Map<String, String>) {
    companion object {
        private const val TAG = "nuvio-paralelo"
        const val TAMANHO = 3 shl 20            // Cues of a 50 GB remux: 2.3 MB; of a 2 GB film: 186 KB
        // Casa (2026-12-23): the request is sized to the file. On the Mi Box Media3 reached the index 0.3 s after the
        // head and then waited 0.74 s for the last of the 3 MB, when the Cues of that 2 GB film were 186 KB. 1 MB plus
        // 192 KB per GB keeps 7x that margin at 2 GB (and room for an MP4 moov) and asks for the full 3 MB from 11 GB up.
        const val TAMANHO_MIN = 1 shl 20
        const val POR_GB = 192 shl 10
        fun tamanhoPara(total: Long): Int =
            minOf(TAMANHO.toLong(), TAMANHO_MIN + (total shr 30) * POR_GB).toInt()
        const val MIN_ARQUIVO = 64L shl 20      // smaller files: the index is cheap to reach
        const val ESPERA_MS = 8000L             // longer than that: give up and open the normal way
        // Casa (2026-12-24): a window this small at the end of the file (the moov of an MP4, the Cues of a short film)
        // is worth its own request when the big one is still far from done.
        const val JANELA_PEQUENA = 512L shl 10
        // What a new request to the already known CDN address costs: 0.6 s to the answer on the Mi Box with TorBox
        // (Grand Budapest Hotel), plus the window itself. Waiting longer than this for the request in flight is worse.
        const val CUSTO_NOVA_MS = 700L
        // Casa (2026-12-24): 200 -> 1000 ms. Interstellar (30.6 GB remux, TorBox, Mi Box): 250 ms after the answer the
        // rate was still that of TCP slow start, the estimate said ~19.9 s left and the opening went its own way; the
        // big request then finished 1.3 s after its answer, while the own request needed until 6 s later (see pronta).
        const val MEDIR_APOS_MS = 1000L         // transfer measured for at least this long before trusting the rate
    }
    private var chave: String? = null
    private var ini = -1L
    private var total = -1L
    private var tamanho = TAMANHO
    private var dados: ByteArray? = null
    private var acabou = false
    private var t0 = 0L
    @Volatile private var respostaMs = -1L   // Casa (2026-12-24): read by servir() on another thread
    @Volatile private var respostaEm = 0L       // clock when the answer arrived (0 = not yet)
    @Volatile private var recebidos = 0L        // bytes of the body read so far
    private val trava = Object()

    // At a head opening, once the size is known: starts the request (once per session).
    fun iniciar(orig: String, destino: URL, tamanhoTotal: Long) {
        if (tamanhoTotal < MIN_ARQUIVO) return
        synchronized(trava) {
            if (chave != null) return
            chave = orig; total = tamanhoTotal; tamanho = tamanhoPara(tamanhoTotal); ini = tamanhoTotal - tamanho; t0 = android.os.SystemClock.elapsedRealtime()
        }
        val fio = Thread({ baixar(destino) }, "nuvio-cauda")
        fio.isDaemon = true
        fio.start()
    }

    private fun baixar(destino: URL) {
        var d: ByteArray? = null
        var c: HttpURLConnection? = null
        try {
            c = destino.openConnection() as HttpURLConnection
            c.connectTimeout = 15000
            c.readTimeout = 20000
            c.instanceFollowRedirects = true
            if (ua != null) c.setRequestProperty("User-Agent", ua)
            for ((k, v) in props) c.setRequestProperty(k, v)
            c.setRequestProperty("Accept-Encoding", "identity")
            c.setRequestProperty("Range", "bytes=$ini-${total - 1}")
            val cr = c.getHeaderField("Content-Range") ?: ""
            // Casa (2026-12-24): time to the answer, apart from the transfer. Grand Budapest Hotel (MP4, moov of 135 KB
            // at the end) waited 2.0 s for this 2.3 MB request: the split says whether a small separate request for the
            // window Media3 asks for would be faster.
            respostaMs = android.os.SystemClock.elapsedRealtime() - t0
            respostaEm = android.os.SystemClock.elapsedRealtime()
            if (c.responseCode == 206 && cr.startsWith("bytes $ini-") &&
                cr.substringAfter('/', "").trim().toLongOrNull() == total) {
                val b = ByteArray(tamanho)
                var n = 0
                c.inputStream.use { inp ->
                    while (n < b.size) { val k = inp.read(b, n, b.size - n); if (k < 0) break; n += k; recebidos = n.toLong() }
                }
                if (n == b.size) d = b
                ParaleloDataSource.Estat.bytes.addAndGet(n.toLong())
            }
        } catch (_: Exception) {
        } finally {
            c?.disconnect()
            val ms = android.os.SystemClock.elapsedRealtime() - t0
            Log.i(TAG, if (d != null) "fim do arquivo antecipado: ${tamanho shr 10} KB em $ms ms (resposta em $respostaMs ms)"
                       else "fim do arquivo antecipado falhou ($ms ms)")
            synchronized(trava) { dados = d; acabou = true; trava.notifyAll() }
        }
    }

    // The tail bytes from pos to the end, if the window [pos, end of file) is inside them. Waits for the request in
    // flight (checking `cancelado` every 50 ms); null = open the normal way.
    fun servir(orig: String, pos: Long, pedido: Long, cancelado: () -> Boolean): ByteArray? {
        synchronized(trava) {
            if (orig != chave || pos < ini || pos >= total) return null
            if (pedido != C.LENGTH_UNSET.toLong() && pos + pedido < total) return null
            val prazo = android.os.SystemClock.elapsedRealtime() + ESPERA_MS
            // Casa (2026-12-24): GRAND BUDAPEST HOTEL, 1080p MP4 of 7.5 GB. Media3 asked for the 135 KB moov 0.1 s after
            // this request had started and then waited 2.0 s for all of its 2.3 MB, because the window it needs is the
            // LAST bytes of the request. For a small window, once the answer has come and the transfer rate is known:
            // if the rest of the request needs longer than a new small request would take, open the normal way (the
            // opening goes straight to the CDN address saved by DestinosAddon). Before the answer, the request in flight
            // is always ahead of a new one, so the wait goes on.
            val pequena = total - pos <= JANELA_PEQUENA
            while (!acabou) {
                if (cancelado()) return null
                val agora = android.os.SystemClock.elapsedRealtime()
                val falta = prazo - agora
                if (falta <= 0) return null
                val em = respostaEm; val lidos = recebidos
                if (pequena && em > 0 && agora - em >= MEDIR_APOS_MS && lidos > 0) {
                    val restoMs = (tamanho - lidos) * (agora - em) / lidos
                    // Casa (2026-12-24): a new request reaches the same cold tail of the CDN, so it costs at least what
                    // this one took to answer (1060 ms for Interstellar), not the 0.6 s of a warm region.
                    if (restoMs > maxOf(CUSTO_NOVA_MS, respostaMs)) {
                        Log.i(TAG, "fim do arquivo: janela de ${(total - pos) shr 10} KB, faltam ~$restoMs ms no pedido grande; pedido proprio")
                        return null
                    }
                }
                try { trava.wait(minOf(falta, 50L)) }
                catch (e: InterruptedException) { Thread.currentThread().interrupt(); return null }
            }
            return dados
        }
    }
    // Casa (2026-12-24): the tail bytes if the request has ALREADY finished and covers the window; never waits.
    // An opening that gave up waiting (servir returned null) asks again once its own probe has answered: for
    // Interstellar the big request was complete at 22.71 and the own probe answered at 22.79, yet that opening went
    // on with three new cold connections in 128 KB pieces and the index arrived only at 27.6.
    fun pronta(orig: String, pos: Long, pedido: Long): ByteArray? = synchronized(trava) {
        if (!acabou || orig != chave || pos < ini || pos >= total) null
        else if (pedido != C.LENGTH_UNSET.toLong() && pos + pedido < total) null
        else dados
    }
    fun inicio(): Long = synchronized(trava) { ini }
}

class ParaleloDataSource(
    private val ua: String?,
    private val props: Map<String, String>,
    private val conexoes: Int = CONEXOES,
    private val pedaco: Int = PEDACO,
    // Passive StreamFit (PassivoMedidor.kt): counts the bytes READ FROM THE SOCKET by these
    // transfers, never the delivery to memory of ExoPlayer.
    private val medidor: PassivoMedidor? = null,
    private val token: Long = 0L,
    private val destinos: DestinosAddon? = null,
    // Injetaveis para os testes de falha/cancelamento; producao usa a rede real.
    private val novaConexao: (URL) -> HttpURLConnection = { it.openConnection() as HttpURLConnection },
    private val dormir: (Long) -> Unit = { Thread.sleep(it) },
    // Casa (2026-12-18): B16, this session holds a reference to ReservaNativa: read-ahead pieces go to native slots.
    private val reserva: Boolean = false,
    // Casa (2026-12-22): only for a session that starts from a saved position (see VoltaDoIndice).
    private val volta: VoltaDoIndice? = null,
    // Casa (2026-12-23): see CaudaAntecipada.
    private val cauda: CaudaAntecipada? = null,
) : BaseDataSource(true) {

    // LIVE STATS (src/estatvivo.h, via NvPlayer.nativeStats): what THESE transfers count, per player
    // opening (NvPlayer resets it). Atomic counters only, no allocation on the byte path.
    object Estat {
        val bytes = java.util.concurrent.atomic.AtomicLong()
        val conexoes = java.util.concurrent.atomic.AtomicInteger()
        @Volatile var usado = false
        @Volatile var primeiroByteMs = -1
        @Volatile var host = ""
        fun zerar() { bytes.set(0); conexoes.set(0); usado = false; primeiroByteMs = -1; host = "" }
        fun hostDe(u: URL) {
            val porta = if (u.port < 0 || u.port == u.defaultPort) "" else ":${u.port}"
            host = (u.host ?: "").lowercase() + porta
        }
    }

    companion object {
        private const val TAG = "nuvio-paralelo"
        const val CONEXOES = 4
        const val PEDACO = 4 shl 20           // 4 MB por pedido
        private const val ADIANTE = 3         // pedacos em voo por conexao
        // Casa (2026-12-22): a piece is readable only when complete, and four 4 MB pieces sharing the link all finish
        // late. On the Mi Box an adopted player (2.6 s ready) ran dry 3.5 s in and stalled 0.74 s. So each opening
        // starts small: 1 MB for the first two rounds, 2 MB for the third, then the full size.
        internal fun tamanhoPedaco(n: Int, cheio: Int, conexoes: Int): Int = when {
            n < conexoes * 2 -> minOf(cheio, 1 shl 20)
            n < conexoes * 3 -> minOf(cheio, 2 shl 20)
            else -> cheio
        }
        private const val TENTATIVAS = 3
        // Casa (2026-12-17): a 429 waits its Retry-After and does not use up TENTATIVAS, up to this many times.
        private const val TENTATIVAS_429 = 4
        private val ESPERA_TENTATIVA_MS = longArrayOf(250L, 750L)
        // O primeiro pedido e menor: a imagem nao espera 4 MB chegarem.
        private const val PRIMEIRO = 1 shl 20
        // Smallest piece at the END OF THE FILE (see `finestraFinal` in abrir).
        private const val PEDACO_CAUDA_MIN = 128 shl 10
        // Casa (2026-12-13): the pool starts once the reader took this much of the probe. Media3 reads a few KB
        // of a file's head and jumps to the index; starting 4 downloads of 4 MB there only delayed the jump.
        private const val SONDA_ANTES_DO_POOL = 64 shl 10

        // Manifesto e segmento de streaming adaptativo: conexao unica.
        fun serve(uri: Uri): Boolean {
            val s = uri.scheme ?: return false
            if (!s.equals("http", true) && !s.equals("https", true)) return false
            val p = (uri.path ?: "").lowercase()
            return !(p.endsWith(".m3u8") || p.endsWith(".mpd") || p.endsWith(".ts") ||
                p.endsWith(".m4s") || p.endsWith(".aac") || p.endsWith(".vtt") ||
                p.endsWith(".srt") || p.contains("/manifest"))
        }
    }

    class Factory(private val ua: String?, private val props: Map<String, String>,
                  private val unica: HttpDataSource.Factory,
                  private val medidor: PassivoMedidor? = null,
                  private val token: Long = 0L,
                  // Casa (2026-12-14): an HLS/DASH session is all small pieces, whatever their address
                  // looks like. Without this, pieces with no extension opened 4 connections each.
                  private val adaptativo: Boolean = false,
                  private val reserva: Boolean = false,
                  retomando: Boolean = false) : DataSource.Factory {
        // One factory per player session (NvPlayer): the destination is valid for all of its openings.
        private val destinos = DestinosAddon()
        private val volta = if (retomando) VoltaDoIndice() else null
        private val cauda = if (adaptativo) null else CaudaAntecipada(ua, props)
        override fun createDataSource(): DataSource = Seletor(ua, props, unica.createDataSource(), medidor, token, destinos, adaptativo, reserva, volta, cauda)
    }

    // Chooses per request: parallel for a progressive file, single for the rest.
    // The transfer listeners (the ExoPlayer bandwidth meter) go to both.
    private class Seletor(private val ua: String?, private val props: Map<String, String>,
                          private val unica: DataSource,
                          private val medidor: PassivoMedidor?, private val token: Long,
                          private val destinos: DestinosAddon,
                          private val adaptativo: Boolean,
                          private val reserva: Boolean,
                          private val volta: VoltaDoIndice?,
                          private val cauda: CaudaAntecipada?) : DataSource {
        private var atual: DataSource? = null
        private val ouvintes = ArrayList<androidx.media3.datasource.TransferListener>()
        override fun open(dataSpec: DataSpec): Long {
            val d = if (!adaptativo && serve(dataSpec.uri)) ParaleloDataSource(ua, props, medidor = medidor, token = token, destinos = destinos, reserva = reserva, volta = volta, cauda = cauda).also { p ->
                for (o in ouvintes) p.addTransferListener(o)
            } else unica
            atual = d
            return d.open(dataSpec)
        }
        override fun read(buffer: ByteArray, offset: Int, length: Int): Int =
            atual?.read(buffer, offset, length) ?: C.RESULT_END_OF_INPUT
        override fun getUri(): Uri? = atual?.uri
        override fun getResponseHeaders(): Map<String, List<String>> = atual?.responseHeaders ?: emptyMap()
        override fun close() { try { atual?.close() } finally { atual = null } }
        override fun addTransferListener(transferListener: androidx.media3.datasource.TransferListener) {
            ouvintes.add(transferListener)
            unica.addTransferListener(transferListener)
        }
    }

    private var uri: Uri? = null
    private var urlFinal: URL? = null
    private var pos = 0L          // proximo byte a entregar
    private var fim = 0L          // exclusivo
    private var total = C.LENGTH_UNSET.toLong()
    private var exec: ExecutorService? = null
    // Casa (2026-12-18): a piece lives either in a heap array or in a native slot (B16, ReservaNativa).
    private class Pedaco(val dados: ByteArray?, val vaga: ReservaNativa.Vaga?, val tamanho: Int)
    private val pedidos = HashMap<Long, Future<Pedaco>>()   // inicio do pedaco -> dados
    // Slots of the pieces still in `pedidos`, by start. close() gives them back.
    // Casa (2026-12-29): a slot is taken when the piece STARTS downloading, not when it is queued. Queueing handed out
    // every slot at once: the first pieces got the memory ones and the next ~400 MB went through the disk even with
    // the read-ahead nearly empty and memory slots free again (Reddit, oyeskd, Fire TV Cube: stalls in the first
    // minute). The download threads write this map; `Lote` tells one that outlived its pool to give the slot back.
    private val vagas = java.util.concurrent.ConcurrentHashMap<Long, ReservaNativa.Vaga>()
    private class Lote { @Volatile var morto = false }
    private var lote = Lote()
    private var comReserva = false
    private var proximoPedido = 0L
    private var pedacoAtual = pedaco
    private var pedidosFeitos = -1   // pieces asked since open(); -1 = no ramp (end-of-file window)
    private var buf: Pedaco? = null
    private var bufIni = 0L
    // Casa (2026-12-13): the probe's answer, handed over WHILE it arrives. It used to be read whole (1 MB) before
    // open() returned, and each of the three openings before the first frame paid that wait (1.7 s in all).
    private var sondaCon: HttpURLConnection? = null
    private var sondaIn: InputStream? = null
    private var sondaOrigem: String? = null
    private var sondaIni = 0L
    private var sondaFim = 0L     // exclusive
    private var sondaToda = false // its body ends at sondaFim: the connection can go back to the pool
    // Single connection: server without Range, or a small file.
    private var unicaCon: HttpURLConnection? = null
    private var unicaIn: InputStream? = null
    private var unicaOrigem: String? = null
    // Casa (2026-12-29): this single connection exists only because the host was braked, see voltarAoParalelo.
    private var unicaPorFreio = false
    private var unicaConferida = 0L
    private var aberto = false
    @Volatile private var fechado = false
    // Casa (2026-12-23): an opening served from the tail that CaudaAntecipada already holds.
    private var memDados: ByteArray? = null
    private var memIni = 0L
    // Future.cancel(true) does not interrupt connect/read of HttpURLConnection on every Android. Keeping
    // the connections lets close() disconnect them.
    private val ativas = Collections.newSetFromMap(
        java.util.concurrent.ConcurrentHashMap<HttpURLConnection, Boolean>())

    private class Cancelamento(causa: Throwable? = null) : InterruptedIOException("cancelado") {
        init { if (causa != null) initCause(causa) }
    }

    private fun cancelado(causa: Throwable? = null): InterruptedIOException = Cancelamento(causa)

    private fun foiCancelado(e: IOException): Boolean =
        fechado || Thread.currentThread().isInterrupted || e is Cancelamento

    /** The slot for the piece at [ini]; null = heap. The oldest piece always starts first, so it never waits here for a
     *  slot held by a later one; the wait only covers the reader about to give one back. */
    private fun pegarVaga(l: Lote, ini: Long): ReservaNativa.Vaga? {
        val disco = ReservaNativa.discoServe(total)
        var v = ReservaNativa.tomar(disco)
        var voltas = 0
        while (v == null && voltas++ < 40) {
            if (l.morto) throw cancelado()
            try { Thread.sleep(50) } catch (e: InterruptedException) { Thread.currentThread().interrupt(); throw cancelado(e) }
            v = ReservaNativa.tomar(disco)
        }
        if (v == null) return null
        vagas[ini] = v
        if (l.morto) { ReservaNativa.soltar(v); throw cancelado() }
        return v
    }

    private fun soltarVagas() {
        lote.morto = true
        for (v in vagas.values) ReservaNativa.soltar(v)
        vagas.clear()
        comReserva = false
    }

    private fun abrirPool() {
        lote = Lote()
        comReserva = reserva && pedidosFeitos >= 0 && pedacoAtual <= ReservaNativa.VAGA && ReservaNativa.capacidadePara(total) > 0
        exec = Executors.newFixedThreadPool(conexoes)
    }

    private fun conferirCancelamento() {
        if (fechado || Thread.currentThread().isInterrupted) throw cancelado()
    }

    private fun desconectar(c: HttpURLConnection?) {
        if (c == null) return
        ativas.remove(c)
        c.disconnect()
    }

    private fun esperarTentativa(indice: Int, atrasoMs: Long = -1L) {
        conferirCancelamento()
        val ms = if (atrasoMs >= 0) atrasoMs
                   else ESPERA_TENTATIVA_MS[indice.coerceAtMost(ESPERA_TENTATIVA_MS.lastIndex)]
        if (ms <= 0) return
        try { dormir(ms) }
        catch (e: InterruptedException) { Thread.currentThread().interrupt(); throw cancelado(e) }
        conferirCancelamento()
    }

    private fun conectar1(u: URL, ini: Long, ultimo: Long): HttpURLConnection {
        conferirCancelamento()
        // Casa (2026-12-17): host paused by a 429 (FreioHost): wait for its Retry-After before asking again.
        val pausa = FreioHost.esperaMs(u)
        if (pausa > 0) esperarTentativa(0, pausa)
        val c = novaConexao(u)
        ativas.add(c)
        if (fechado) { desconectar(c); throw cancelado() }
        c.connectTimeout = 15000
        c.readTimeout = 20000
        // Redirect followed BY HAND (connecting): HttpURLConnection does not follow a protocol change
        // (https -> http), and AIOStreams/ElfHosted does exactly that: the source stayed at "Opening source"
        // with a 302.
        c.instanceFollowRedirects = false
        if (ua != null) c.setRequestProperty("User-Agent", ua)
        for ((k, v) in props) c.setRequestProperty(k, v)
        c.setRequestProperty("Accept-Encoding", "identity")
        c.setRequestProperty("Range", if (ultimo >= 0) "bytes=$ini-$ultimo" else "bytes=$ini-")
        return c
    }

    private fun conectar(u0: URL, ini: Long, ultimo: Long): HttpURLConnection {
        var u = u0
        repeat(10) {
            val t0 = android.os.SystemClock.elapsedRealtime()
            val c = conectar1(u, ini, ultimo)
            val code = try { c.responseCode } catch (e: IOException) {
                desconectar(c)
                throw e
            }
            if (fechado) { desconectar(c); throw cancelado() }
            if (code == 429) {
                // Casa (2026-12-17): GitHub #11. The host asks us to slow down: brake it and let the caller retry.
                val ms = FreioHost.registrar(u, c.getHeaderField("Retry-After"))
                desconectar(c)
                throw Limitado429(u.host ?: "", ms)
            }
            Estat.primeiroByteMs = (android.os.SystemClock.elapsedRealtime() - t0).toInt()
            if (code in 300..399 && code != 304) {
                val loc = c.getHeaderField("Location")
                desconectar(c)
                if (loc.isNullOrEmpty()) throw IOException("HTTP $code sem Location")
                u = URL(u, loc)
                return@repeat
            }
            Estat.hostDe(c.url)
            return c
        }
        throw IOException("redirecionamentos demais")
    }

    // The initial opening after an earlier seek had no retry at all. A ConnectException escaped from here
    // and ended the source, even though the later pieces appeared to have ATTEMPTS. It keeps the retry in
    // the Loader (not in the player thread) and short enough not to hide a dead route.
    internal fun conectarComRetry(u: URL, ini: Long, ultimo: Long, atrasoPrimeiraMs: Long = -1L,
                                  ultimoFreado: Long = ultimo): HttpURLConnection {
        var erro: IOException? = null
        var tentativa = 0
        var limitado = 0
        while (tentativa < TENTATIVAS) {
            try { return conectar(u, ini, if (limitado > 0) ultimoFreado else ultimo) }
            catch (e: IOException) {
                erro = e
                // SocketTimeoutException also inherits InterruptedIOException: only our sentinel (or a real close or
                // interruption) cancels.
                if (foiCancelado(e)) throw cancelado(e)
                // Casa (2026-12-17): a 429 waits for the host (conectar1 honours the pause) without using up an attempt.
                if (e is Limitado429) {
                    if (++limitado > TENTATIVAS_429) throw e
                    Log.w(TAG, "HTTP 429 em ${e.host} ($limitado/$TENTATIVAS_429); espera ${e.esperaMs / 1000} s")
                    continue
                }
                if (tentativa + 1 < TENTATIVAS) {
                    Log.w(TAG, "conexao ${tentativa + 1}/$TENTATIVAS falhou em ${u.host}; tentando de novo")
                    esperarTentativa(tentativa, if (tentativa == 0) atrasoPrimeiraMs else -1L)
                }
                tentativa++
            }
        }
        throw FalhaDownloadParalelo(erro ?: IOException("conexao falhou"))
    }

    // Opening through the already known destination of the addon link; refusal or a drop goes back to the
    // addon link with the normal retry, and the new destination is saved.
    private fun abrirSonda(original: URL, ini: Long, ultimo: Long, ultimoFreado: Long): HttpURLConnection {
        val chave = original.toString()
        val guardado = destinos?.buscar(chave)
        if (guardado != null) {
            try {
                val c = conectar(guardado, ini, ultimo)
                val esperado = destinos?.tamanhoDe(chave) ?: -1L
                val visto = totalDe(c)
                if (c.responseCode in 200..299 && (esperado <= 0 || visto == esperado)) {
                    Log.i(TAG, "destino guardado: ${guardado.host} direto, sem passar por ${original.host}")
                    return c
                }
                if (c.responseCode in 200..299)
                    Log.i(TAG, "destino guardado serviu outro arquivo ($visto bytes, esperado $esperado); de volta a ${original.host}")
                else Log.i(TAG, "destino guardado recusou (HTTP ${c.responseCode}); de volta a ${original.host}")
                desconectar(c)
            } catch (e: IOException) {
                if (foiCancelado(e)) throw cancelado(e)
                Log.i(TAG, "destino guardado falhou (${e.javaClass.simpleName}); de volta a ${original.host}")
            }
            destinos?.esquecer(chave)
        }
        val c = conectarComRetry(original, ini, ultimo, 0L, ultimoFreado)
        if (c.responseCode in 200..299) destinos?.lembrar(chave, c.url, totalDe(c))
        return c
    }

    // Size of the whole file according to the answer: the total of Content-Range in a 206, the body in a
    // 200 (the server ignored the Range). -1 if unknown.
    private fun totalDe(c: HttpURLConnection): Long = when (c.responseCode) {
        206 -> (c.getHeaderField("Content-Range") ?: "").substringAfter('/', "").trim().toLongOrNull() ?: -1L
        200 -> c.contentLengthLong.takeIf { it > 0 } ?: -1L
        else -> -1L
    }

    // Casa (2026-12-25): diagnostics for the 25/12 Interstellar test (3 stalls in 3 min on a 66 Mbps remux, ~10 s of
    // silence after the index). They tell apart "the reader waited for a piece" from "Media3 did not ask", and show how
    // much was really ready ahead. System.nanoTime so the JVM tests can run this path too.
    private var abertoNs = 0L
    private var pedacoServido = false   // Casa (2026-12-29): B86, this opening already got a piece from the pool
    private var memFimAvisado = false
    private var ultimoEstadoNs = 0L

    private fun estadoAdiante(): String {
        val prontos = pedidos.values.count { it.isDone }
        val pedidoMb = (proximoPedido - pos).coerceAtLeast(0L) shr 20   // from the start of the piece being read
        val livres = if (comReserva) " ${ReservaNativa.livresAgora()} vagas livres," else ""
        return "$prontos de ${pedidos.size} pedacos prontos,$livres $pedidoMb MB pedidos a frente"
    }

    override fun open(dataSpec: DataSpec): Long {
        abertoNs = System.nanoTime(); memFimAvisado = false; ultimoEstadoNs = abertoNs
        // Casa (2026-12-23): diagnostics for the silent 2.5 s before the first frame of a resume (after the index is
        // read, no opening is logged until the tracks are out). This line comes before any wait, so a request that
        // arrives and then waits, or never arrives, can be told apart. No address.
        Log.i(TAG, "open pedido: pos=${dataSpec.position} len=${dataSpec.length}")
        if (volta?.esperar(dataSpec.position) == true) esperarTentativa(0, VoltaDoIndice.ESPERA_MS)
        // Connect, wait for the first byte and download the first piece is active transfer (the time counts
        // in the coverage of the second).
        medidor?.inicio(token)
        Estat.usado = true
        Estat.conexoes.incrementAndGet()
        try { return abrir(dataSpec) }
        catch (e: IOException) { if (foiCancelado(e)) throw cancelado(e) else throw e }
        finally { Estat.conexoes.decrementAndGet(); medidor?.fim(token) }
    }

    private fun abrir(dataSpec: DataSpec): Long {
        fechado = false
        uri = dataSpec.uri
        transferInitializing(dataSpec)
        Log.i(TAG, "abrindo ${dataSpec.uri.host} a partir de ${dataSpec.position}")
        pos = dataSpec.position
        val pedido = dataSpec.length
        if (pedido == 0L) {
            // Empty window (0-byte DataSpec): opens empty, without asking for an invalid Range (last < first) and
            // without spending a connection.
            aberto = true
            transferStarted(dataSpec)
            return 0L
        }
        // The wait for the tail request is not transfer time of this opening (PassivoMedidor).
        medidor?.fim(token)
        // Casa (2026-12-23): a local copy, so that Kotlin can smart-cast it below (cauda is a constructor property).
        val cd = cauda
        val daCauda = try { cd?.servir(dataSpec.uri.toString(), pos, pedido) { fechado || Thread.currentThread().isInterrupted } }
            finally { medidor?.inicio(token) }
        // Casa (2026-12-24): one path for both moments the tail can serve (before and after the own probe, see pronta).
        fun servirDaMemoria(d: ByteArray, quando: String): Long {
            memDados = d; memIni = cd!!.inicio()
            total = memIni + d.size
            fim = if (pedido != C.LENGTH_UNSET.toLong()) minOf(total, pos + pedido) else total
            aberto = true
            transferStarted(dataSpec)
            Log.i(TAG, "fim do arquivo da memoria$quando: ${fim - pos} bytes a partir de $pos")
            return fim - pos
        }
        daCauda?.let { return servirDaMemoria(it, "") }
        conferirCancelamento()
        // The probe fits in what was requested, but never goes past FIRST: a cache hole bigger than the window
        // (a seek back over a region with no cache) would come in whole in one ByteArray, on the caller's thread,
        // before the pool exists.
        val primeiroUltimo = pos + (if (pedido != C.LENGTH_UNSET.toLong()) minOf(pedido, PRIMEIRO.toLong()) else PRIMEIRO.toLong()) - 1
        // First piece through the original URL: follows the debrid's redirects only once; the following pieces go
        // straight to the final address. A later opening of the same session already starts at the destination
        // (DestinosAddon).
        // Casa (2026-12-29): B86. On a braked host the opening is ONE request for the whole window, as in Nuvio. The probe
        // plus the reopening were two in a row, and HDHub's storage (Cloudflare R2) answered 429 to the second one.
        val inteiro = if (pedido == C.LENGTH_UNSET.toLong()) -1L else pos + pedido - 1
        val original = URL(dataSpec.uri.toString())
        val jaFreado = FreioHost.freado(original) || destinos?.buscar(original.toString())?.let { FreioHost.freado(it) } == true
        val c = abrirSonda(original, pos, if (jaFreado) inteiro else primeiroUltimo, inteiro)
        val code = c.responseCode
        // Casa (2026-12-24): the big tail request may have finished while this probe waited for its answer.
        cd?.pronta(dataSpec.uri.toString(), pos, pedido)?.let { d ->
            desconectar(c)
            return servirDaMemoria(d, " (pronto depois da sonda)")
        }
        if (code == 206) {
            val cr = c.getHeaderField("Content-Range") ?: ""
            total = cr.substringAfter('/', "").trim().toLongOrNull() ?: C.LENGTH_UNSET.toLong()
        }
        // Window that THIS opening can serve: the size that ExoPlayer asked for or, in the ordinary progressive
        // opening (length UNSET), the rest of the file. Never the probe piece, otherwise no ordinary opening
        // would fit in the parallel path and everything would become a single connection.
        val janela = when {
            pedido != C.LENGTH_UNSET.toLong() -> pedido
            total > 0 -> total - pos
            else -> C.LENGTH_UNSET.toLong()
        }
        // Casa (2026-12-17): a host that answered 429 in the last minutes gets one connection (FreioHost).
        val freado = jaFreado || FreioHost.freado(c.url) || FreioHost.freado(original)
        if (freado) Log.i(TAG, "host freado: conexao unica (${c.url.host})")
        // Casa (2026-12-29): B86, the subtitle reader (native) opens the same file: it has to hold back there too.
        if (FreioHost.vazaoCurta(c.url)) FreioHost.soUma(c.url)
        // Casa (2026-12-23): a head opening starts the request for the end of the file (CaudaAntecipada), never on a
        // host already braked by a 429.
        if (!freado && code == 206 && pos < VoltaDoIndice.CABECA && total > 0) cauda?.iniciar(dataSpec.uri.toString(), c.url, total)
        val paralelo = !freado && code == 206 && total > 0 && janela > pedaco.toLong() * 2
        // END OF FILE: the MKV index (Cues) and the MP4 moov sit in the last MBs, and Media3 goes all the way there
        // BEFORE the first frame. Over a single connection, the final 4 MB of a 50 GB remux took 24 s on the Shield
        // (Ant-Man, 16/10/2026: 170 KB/s in that stretch of TorBox) and the picture waited for all of it; the final
        // 612 KB of another remux, 5.3 s. A window that goes up to the end and has more than two minimum pieces goes
        // through the pool: the probe keeps its part and the rest is split among the other connections, all at the same time.
        val finestraFinal = !freado && !paralelo && code == 206 && total > 0 &&
            janela > PEDACO_CAUDA_MIN.toLong() * 2 && pos + janela >= total
        if (!paralelo && !finestraFinal) {
            Log.i(TAG, "conexao unica: HTTP $code, total=$total, pos=$pos (${dataSpec.uri.host})")
            // No Range (or too small to be worth it): single connection.
            if (code == 206 || code == 200) {
                // 206 from the probe only: reopens up to the end of the requested window (no cap if it is the whole file).
                // A window that fits in the probe continues.
                // Casa (2026-12-13): the same when the rest of the file fits in it (the index of an MKV, 65 KB): the
                // second connection cost 1.5 s for bytes that were already on their way.
                // Casa (2026-12-29): B86, nor when this answer already goes to the end of the window (braked host).
                val ate = (c.getHeaderField("Content-Range") ?: "").substringAfter('-', "").substringBefore('/').trim().toLongOrNull() ?: -1L
                val cobre = total > 0 && ate >= minOf(total, pos + janela) - 1
                if (code == 206 && !cobre && !(total > 0 && janela <= PRIMEIRO) &&
                    (pedido == C.LENGTH_UNSET.toLong() || pedido > PRIMEIRO)) {
                    // A sonda acabou de resolver o destino: reabre nele.
                    val alvo = c.url
                    desconectar(c)
                    unicaCon = conectarComRetry(alvo, pos,
                        if (pedido == C.LENGTH_UNSET.toLong()) -1 else pos + pedido - 1)
                } else unicaCon = c
                val uc = unicaCon!!
                fim = if (total > 0) minOf(total, pos + janela) else 0L
                unicaPorFreio = freado && uc.responseCode == 206 && total > 0
                unicaConferida = pos
                if (uc.responseCode !in 200..299) {
                    val erro = HttpDataSource.InvalidResponseCodeException(
                        uc.responseCode, uc.responseMessage, null, uc.headerFields, dataSpec, ByteArray(0))
                    desconectar(uc)
                    unicaCon = null
                    throw erro
                }
                unicaIn = uc.inputStream
                Estat.conexoes.incrementAndGet()
                unicaOrigem = PassivoMedidor.origemDe(uc.url)
                // Casa (18/12/2026): the server ignored Range. InputStream.skip may skip FEWER bytes than asked and
                // the return value was ignored, leaving the demuxer misaligned (parse errors on a seek or resume).
                if (code == 200 && pos > 0) pularTudo(unicaIn!!, pos)
                aberto = true
                transferStarted(dataSpec)
                val len = if (dataSpec.length != C.LENGTH_UNSET.toLong()) dataSpec.length
                          else if (total > 0) total - pos else C.LENGTH_UNSET.toLong()
                return len
            }
            val msg = c.responseMessage
            val hdr = c.headerFields
            desconectar(c)
            throw HttpDataSource.InvalidResponseCodeException(code, msg, null, hdr, dataSpec, ByteArray(0))
        }
        urlFinal = c.url
        fim = if (pedido != C.LENGTH_UNSET.toLong()) minOf(total, pos + pedido) else total
        // At the end of the file the probe reads only its own part (its request already went up to FIRST; the rest
        // of that answer is discarded when it disconnects).
        val parte = ((fim - pos + conexoes - 1) / conexoes.coerceAtLeast(1))
            .coerceIn(PEDACO_CAUDA_MIN.toLong(), PRIMEIRO.toLong())
        // A server may answer with less than what was asked.
        val corpo = c.contentLengthLong
        val respondeu = if (corpo > 0) minOf(primeiroUltimo + 1, pos + corpo) else primeiroUltimo + 1
        sondaIni = pos
        sondaFim = minOf(respondeu, fim, if (finestraFinal) pos + parte else Long.MAX_VALUE)
        sondaToda = sondaFim == respondeu
        proximoPedido = sondaFim
        pedidosFeitos = if (finestraFinal) -1 else 0
        pedacoServido = false
        if (finestraFinal) {
            val outras = (conexoes - 1).coerceAtLeast(1)
            val resto = fim - sondaFim
            pedacoAtual = ((resto + outras - 1) / outras)
                .coerceIn(PEDACO_CAUDA_MIN.toLong(), pedaco.toLong()).toInt()
        }
        // Casa (2026-12-18): B16. Only the ordinary parallel opening reads ahead into native slots; the short
        // end-of-file windows (finestraFinal) stay in the heap.
        abrirPool()
        if (finestraFinal) encher()
        sondaOrigem = PassivoMedidor.origemDe(c.url)
        sondaCon = c
        sondaIn = try { c.inputStream } catch (e: IOException) { desconectar(c); sondaCon = null; throw e }
        Estat.conexoes.incrementAndGet()
        aberto = true
        transferStarted(dataSpec)
        if (finestraFinal) Log.i(TAG, "paralelo no fim do arquivo: ${fim - pos} bytes, pedaco ${pedacoAtual shr 10} KB a partir de $pos")
        else Log.i(TAG, "paralelo: $conexoes conexoes, pedaco ${pedaco shr 20} MB, ${(fim - pos) shr 20} MB a partir de $pos" +
            if (comReserva) ", reserva nativa ${ReservaNativa.capacidadePara(total) * (ReservaNativa.VAGA shr 20)} MB" else "")
        return fim - pos
    }

    private fun lerTudo(c: HttpURLConnection): ByteArray {
        val esperado = c.contentLengthLong
        val origem = PassivoMedidor.origemDe(c.url)
        conferirCancelamento()
        // Casa (2026-12-18): Reddit, Mi Box 3 (2 GB) with Real-Debrid: a 70 GB remux rebuffered several
        // times in 5 minutes. At ~60 Mbps a 4 MB piece lands twice a second, and the ByteArrayOutputStream
        // path allocated it twice (its buffer, then the toByteArray copy): 16 MB/s of large objects on a
        // heap already holding the player buffer and up to 12 pieces in flight. With a known length the
        // piece is read straight into its final array; the extra byte read proves the body really ended.
        if (esperado in 1..Int.MAX_VALUE.toLong()) {
            val d = ByteArray(esperado.toInt())
            var lidos = 0
            c.inputStream.use { inp ->
                while (lidos < d.size) {
                    conferirCancelamento()
                    val n = inp.read(d, lidos, minOf(64 * 1024, d.size - lidos))
                    conferirCancelamento()
                    if (n < 0) break
                    lidos += n
                    medidor?.bytes(token, origem, n)
                    Estat.bytes.addAndGet(n.toLong())
                }
                if (lidos == d.size && inp.read() >= 0) throw IOException("pedaco longo: mais de ${d.size} bytes")
            }
            // A short body keeps the old behavior: the caller sees the size mismatch and retries.
            return if (lidos == d.size) d else d.copyOf(lidos)
        }
        val cap = pedaco.toLong()
        val out = java.io.ByteArrayOutputStream(cap.toInt())
        c.inputStream.use { inp ->
            val tmp = ByteArray(64 * 1024)
            while (true) {
                conferirCancelamento()
                val n = inp.read(tmp, 0, tmp.size)
                conferirCancelamento()
                if (n < 0) break
                out.write(tmp, 0, n)
                medidor?.bytes(token, origem, n)
                Estat.bytes.addAndGet(n.toLong())
            }
        }
        return out.toByteArray()
    }

    // Casa (2026-12-18): B16, lerTudo into a native slot. The socket is read into a small heap array and copied
    // under ReservaNativa's lock; a slot taken back (close, end of session) cancels the download.
    private fun lerNaVaga(c: HttpURLConnection, vaga: ReservaNativa.Vaga, tamanho: Int): Int {
        val origem = PassivoMedidor.origemDe(c.url)
        conferirCancelamento()
        val tmp = ByteArray(64 * 1024)
        var lidos = 0
        c.inputStream.use { inp ->
            while (lidos < tamanho) {
                conferirCancelamento()
                val n = inp.read(tmp, 0, minOf(tmp.size, tamanho - lidos))
                conferirCancelamento()
                if (n < 0) break
                if (!ReservaNativa.escrever(vaga, lidos, tmp, 0, n)) throw cancelado()
                lidos += n
                medidor?.bytes(token, origem, n)
                Estat.bytes.addAndGet(n.toLong())
            }
            if (lidos == tamanho && inp.read() >= 0) throw IOException("pedaco longo: mais de $tamanho bytes")
        }
        return lidos
    }

    private fun soltarSonda(inteira: Boolean) {
        val inp = sondaIn ?: return
        sondaIn = null
        Estat.conexoes.decrementAndGet()
        val c = sondaCon
        sondaCon = null
        if (inteira) {
            if (c != null) ativas.remove(c)
            try { inp.close() } catch (_: IOException) {}
        } else {
            // Disconnect first: closing a half-read body would wait for the rest of it.
            desconectar(c)
            try { inp.close() } catch (_: IOException) {}
        }
    }

    // Bytes of the probe as they arrive; 0 = it ended (or dropped) and the pieces take over from `pos`.
    private fun lerSonda(buffer: ByteArray, offset: Int, length: Int): Int {
        val inp = sondaIn ?: return 0
        medidor?.inicio(token)
        val n = try { inp.read(buffer, offset, minOf(length.toLong(), sondaFim - pos).toInt()) }
            catch (e: IOException) {
                if (foiCancelado(e)) throw cancelado(e)
                Log.w(TAG, "sonda caiu em ${pos - sondaIni} bytes (${e.javaClass.simpleName}); o resto vai por pedaco")
                -1
            } finally { medidor?.fim(token) }
        conferirCancelamento()
        if (n <= 0) {
            soltarSonda(false)
            val u = urlFinal
            val ini = pos
            val ult = sondaFim - 1
            if (u != null) exec?.let { ex -> pedidos[ini] = ex.submit<Pedaco> { baixar(u, ini, ult, null) } }
            return 0
        }
        medidor?.bytes(token, sondaOrigem, n)
        Estat.bytes.addAndGet(n.toLong())
        pos += n
        if (pos >= sondaFim) soltarSonda(sondaToda)
        if (proximoPedido == sondaFim && (pos >= sondaFim || pos - sondaIni >= SONDA_ANTES_DO_POOL)) encher()
        return n
    }

    // Mantem ate conexoes * ADIANTE pedacos pedidos a frente da leitura.
    private fun encher() {
        val ex = exec ?: return
        val u = urlFinal ?: return
        // Casa (2026-12-17): braked host (HTTP 429): one piece downloading and one waiting, not 12 in flight.
        // Casa (2026-12-18): B16. With native slots the read-ahead is bounded by the free slots (up to ~150 MB) instead
        // of 12 heap pieces; one slot stays with the piece being read.
        // Casa (2026-12-22): on a braked host the small first pieces only add requests, so they go back to full size.
        val freado = FreioHost.freado(u)
        val limite = if (freado) 2 else if (comReserva) (ReservaNativa.capacidadePara(total) - 1).coerceAtLeast(1) else conexoes * ADIANTE
        while (pedidos.size < limite && proximoPedido < fim) {
            val ini = proximoPedido
            val tam = if (freado || pedidosFeitos < 0) pedacoAtual else tamanhoPedaco(pedidosFeitos, pedacoAtual, conexoes)
            val ult = minOf(fim, ini + tam) - 1
            val l = if (comReserva) lote else null
            pedidos[ini] = ex.submit<Pedaco> { baixar(u, ini, ult, if (l != null) pegarVaga(l, ini) else null) }
            proximoPedido = ult + 1
            if (pedidosFeitos in 0 until conexoes * 3) pedidosFeitos++
        }
    }

    private fun baixar(u: URL, ini: Long, ult: Long, slot: ReservaNativa.Vaga?): Pedaco {
        var ultimoErro: IOException? = null
        var tentativa = 0
        var limitado = 0
        while (tentativa < TENTATIVAS) {
            conferirCancelamento()
            // Casa (2026-12-17): braked host (HTTP 429, FreioHost): one piece at a time for the whole app.
            val vaga = if (FreioHost.freado(u)) FreioHost.vaga(u) else null
            if (vaga != null) {
                try { vaga.acquire() }
                catch (e: InterruptedException) { Thread.currentThread().interrupt(); throw cancelado(e) }
            }
            // One active parallel connection, from connect to the last byte. The others add up in the same second of the
            // meter; nothing is counted twice.
            medidor?.inicio(token)
            Estat.conexoes.incrementAndGet()
            var c: HttpURLConnection? = null
            var foi429 = false
            try {
                c = conectar(u, ini, ult)
                if (c.responseCode != 206) throw RespostaHttp(c.responseCode, "HTTP ${c.responseCode} no pedaco $ini-$ult")
                val tamanho = (ult - ini + 1).toInt()
                val d = if (slot == null) lerTudo(c) else null
                val lidos = d?.size ?: lerNaVaga(c, slot!!, tamanho)
                if (lidos != tamanho) throw IOException("pedaco curto: $lidos de $tamanho")
                // Casa (2026-12-13): body read to the end: the connection stays alive for the next piece (no new TLS).
                ativas.remove(c)
                c = null
                return Pedaco(d, slot, tamanho)
            } catch (e: IOException) {
                ultimoErro = e
                if (foiCancelado(e)) throw cancelado(e)
                // Casa (2026-12-17): the next attempt waits the host's pause in conectar1 and goes one at a time.
                if (e is Limitado429 && ++limitado <= TENTATIVAS_429) foi429 = true
            } finally {
                desconectar(c)
                Estat.conexoes.decrementAndGet()
                medidor?.fim(token)
                vaga?.release()
            }
            if (foi429) continue
            if (tentativa + 1 < TENTATIVAS) esperarTentativa(tentativa)
            tentativa++
        }
        // Casa (2026-12-17): still throttled after the waits: a plain 429, so the Loader may reopen later
        // (that opening finds the host braked and goes single-connection).
        (ultimoErro as? Limitado429)?.let { throw it }
        throw FalhaDownloadParalelo(ultimoErro ?: IOException("pedaco $ini-$ult falhou"))
    }

    override fun read(buffer: ByteArray, offset: Int, length: Int): Int {
        if (length == 0) return 0
        conferirCancelamento()
        memDados?.let { d ->
            if (pos >= fim) {
                if (!memFimAvisado) {
                    memFimAvisado = true
                    Log.i(TAG, "fim do arquivo da memoria lido todo em ${(System.nanoTime() - abertoNs) / 1_000_000} ms")
                }
                return C.RESULT_END_OF_INPUT
            }
            val n = minOf(length.toLong(), fim - pos).toInt()
            System.arraycopy(d, (pos - memIni).toInt(), buffer, offset, n)
            pos += n
            bytesTransferred(n)
            return n
        }
        unicaIn?.let { inp ->
            // Single connection: only the time INSIDE the read counts as transfer (a stall blocks here); the interval
            // between reads, with ExoPlayer stopped and the buffer full, does not count.
            medidor?.inicio(token)
            val n = try { inp.read(buffer, offset, length).also { conferirCancelamento() } }
                catch (e: IOException) { if (foiCancelado(e)) throw cancelado(e) else throw e }
                finally { medidor?.fim(token) }
            if (n > 0) { medidor?.bytes(token, unicaOrigem, n); Estat.bytes.addAndGet(n.toLong()) }
            if (n < 0) return C.RESULT_END_OF_INPUT
            pos += n
            bytesTransferred(n)
            if (unicaPorFreio && pos - unicaConferida >= PRIMEIRO) { unicaConferida = pos; voltarAoParalelo() }
            return n
        }
        if (pos >= fim) return C.RESULT_END_OF_INPUT
        if (sondaIn != null) {
            val n = lerSonda(buffer, offset, length)
            if (n > 0) { bytesTransferred(n); return n }
        }
        var b = buf
        if (b == null || pos >= bufIni + b.tamanho) {
            // Casa (2026-12-18): B16, the slot of the piece just consumed goes back first, so encher() can reuse it.
            soltarAtual()
            val f = pedidos.remove(pos) ?: run { encher(); pedidos.remove(pos) }
                ?: throw IOException("pedaco $pos nao foi pedido")
            // Casa (2026-12-17): a braked host (HTTP 429) may make one piece wait 4 x 30 s plus the queue.
            val prazo = if (urlFinal?.let { FreioHost.freado(it) } == true) 180L else 60L
            val esperaNs = System.nanoTime()
            val pronto = f.isDone
            // Casa (2026-12-29): B86, a piece that failed for good hands over to one continuous connection.
            var falha: Throwable? = null
            b = try { f.get(prazo, TimeUnit.SECONDS) }
                catch (e: java.util.concurrent.ExecutionException) { falha = e.cause ?: e; null }
                catch (e: java.util.concurrent.TimeoutException) { falha = IOException("pedaco $pos demorou mais de $prazo s"); null }
                catch (e: InterruptedException) { Thread.currentThread().interrupt(); throw cancelado(e) }
                catch (e: java.util.concurrent.CancellationException) { throw cancelado(e) }
            conferirCancelamento()
            falha?.let { e ->
                if (passarAUnica(e)) return read(buffer, offset, length)
                throw (e as? IOException) ?: IOException(e)
            }
            pedacoServido = true
            val agoraNs = System.nanoTime()
            val esperouMs = (agoraNs - esperaNs) / 1_000_000
            if (!pronto && esperouMs >= 200) Log.i(TAG, "leitura esperou $esperouMs ms pelo pedaco em $pos (${estadoAdiante()})")
            else if (agoraNs - ultimoEstadoNs >= 10_000_000_000L) Log.i(TAG, "adiante: ${estadoAdiante()}")
            if ((!pronto && esperouMs >= 200) || agoraNs - ultimoEstadoNs >= 10_000_000_000L) ultimoEstadoNs = agoraNs
            vagas.remove(pos)   // now owned by buf
            buf = b; bufIni = pos
            encher()
        }
        val off = (pos - bufIni).toInt()
        val n = minOf(length, b!!.tamanho - off)
        val v = b.vaga
        if (v != null) { if (!ReservaNativa.ler(v, off, buffer, offset, n)) throw cancelado() }
        else System.arraycopy(b.dados!!, off, buffer, offset, n)
        pos += n
        bytesTransferred(n)
        return n
    }

    // Casa (2026-12-29): B86 (Reddit: links of 111477 and other addons play in Nuvio and fail here). Nuvio reads a file
    // over one connection; here a host that allows only one, or that refuses short ranges, answered the first request
    // and then 403/503/509 (or a reset) to the pieces, and the film ended with an error although its link was good.
    // Same end when the pieces did not fit in the heap of a small box. Now the pool is dropped and the rest of the
    // window comes over one connection from the current byte. A link that is gone (404/410, B13) keeps its own path,
    // and so does a 429 (FreioHost). False = not possible: the caller reports the piece's own error.
    private fun passarAUnica(motivo: Throwable): Boolean {
        val u = urlFinal ?: return false
        if (motivo is Limitado429) return false
        val status = generateSequence(motivo) { it.cause }.take(8).mapNotNull { (it as? RespostaHttp)?.status }.firstOrNull()
        if (status == 404 || status == 410) return false
        val semMemoria = motivo is OutOfMemoryError
        // A drop after pieces already came is the network, not the host: the core reopens in parallel, as before.
        if (status == null && !semMemoria && pedacoServido) return false
        exec?.shutdownNow()
        exec = null
        for (f in pedidos.values) f.cancel(true)
        pedidos.clear()
        soltarVagas()
        for (c in ativas.toList()) desconectar(c)
        medidor?.inicio(token)
        try {
            // Three tries only for a refusal: the server may need a moment to see the other connections closed. After a
            // drop one is enough, the network itself may be down and the core has its own reconnection.
            for (t in 0 until if (status != null) TENTATIVAS else 1) {
                esperarTentativa(t)
                val c = try { conectar(u, pos, fim - 1) }
                    catch (e: IOException) {
                        if (foiCancelado(e)) throw cancelado(e)
                        if (e is Limitado429) throw e
                        continue
                    }
                // An answer cut short would look like the end of the film.
                val cr = c.getHeaderField("Content-Range") ?: ""
                val ate = cr.substringAfter('-', "").substringBefore('/').trim().toLongOrNull() ?: -1L
                if (c.responseCode == 206 && cr.startsWith("bytes $pos-") && ate >= fim - 1) {
                    unicaIn = try { c.inputStream } catch (e: IOException) { desconectar(c); if (foiCancelado(e)) throw cancelado(e); continue }
                    unicaCon = c
                    unicaOrigem = PassivoMedidor.origemDe(c.url)
                    Estat.conexoes.incrementAndGet()
                    // Remembered only for a refusal or a full heap: a drop may just be the Wi-Fi.
                    if (status != null || semMemoria) FreioHost.soUma(u)
                    Log.w(TAG, "pedacos falharam (${if (status != null) "HTTP $status" else motivo.javaClass.simpleName}); " +
                        "conexao unica a partir de $pos em ${u.host}")
                    return true
                }
                desconectar(c)
            }
        } finally { medidor?.fim(token) }
        return false
    }

    // Casa (2026-12-29): the brake lasts MODO_UNICO_MS, but a film opened during it kept its one connection to the end:
    // for oyeskd's server (36 Mbps per connection) a 66 Mbps remux could never play again after one 429. Once the brake
    // is over, the connection in use becomes the probe and the pool takes the rest. Hosts always on one connection
    // (vazaoCurta) stay braked and never get here.
    private fun voltarAoParalelo() {
        val c = unicaCon ?: return
        if (fim - pos <= pedaco.toLong() * 2 || FreioHost.freado(c.url) || uri?.let { FreioHost.freado(URL(it.toString())) } == true) return
        unicaPorFreio = false
        urlFinal = c.url
        sondaCon = c; sondaIn = unicaIn; sondaOrigem = unicaOrigem
        unicaCon = null; unicaIn = null; unicaOrigem = null
        sondaIni = pos
        sondaFim = minOf(fim, pos + pedaco)
        sondaToda = false
        proximoPedido = sondaFim
        pedidosFeitos = 0
        pedacoAtual = pedaco
        pedacoServido = false
        abrirPool()
        Log.i(TAG, "freio terminado: de volta a $conexoes conexoes a partir de $pos")
    }

    private fun soltarAtual() {
        buf?.vaga?.let { ReservaNativa.soltar(it) }
        buf = null
    }

    override fun getUri(): Uri? = uri

    override fun close() {
        fechado = true
        memDados = null
        exec?.shutdownNow()
        exec = null
        for (f in pedidos.values) f.cancel(true)
        pedidos.clear()
        // Casa (2026-12-18): B16. A download thread still running writes nothing more: the slot's generation changes.
        soltarVagas()
        soltarSonda(false)
        // Interrompe connect/read antigos imediatamente ao buscar outra posicao.
        for (c in ativas.toList()) desconectar(c)
        soltarAtual()
        if (unicaIn != null) Estat.conexoes.decrementAndGet()
        try { unicaIn?.close() } catch (_: IOException) {}
        unicaIn = null
        unicaOrigem = null
        desconectar(unicaCon)
        unicaCon = null
        if (aberto) { aberto = false; transferEnded() }
        uri = null
    }
}

// Casa (18/12/2026): skips exactly n bytes, or throws if the stream ends first.
private fun pularTudo(inp: java.io.InputStream, n: Long) {
    var falta = n
    while (falta > 0) {
        val k = inp.skip(falta)
        if (k > 0) { falta -= k; continue }
        if (inp.read() < 0) throw java.io.EOFException("stream ended $falta bytes before the requested position")
        falta--
    }
}
