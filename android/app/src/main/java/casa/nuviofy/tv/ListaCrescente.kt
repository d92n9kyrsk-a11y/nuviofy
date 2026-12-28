package casa.nuviofy.tv

// Casa (2026-12-26): R80, a film served as an HLS playlist that is still being written. Add-ons that remux or
// transcode on the fly (MeuStreamMux and similar) publish the first segments and keep appending. Media3 calls every
// playlist without EXT-X-ENDLIST "live", so the film had no duration, no resume, no saved progress and no next
// episode. This class tells such a film from a real broadcast and keeps the film clock: where the start of the
// playlist sits in the film, how long the film is, and whether a point can be reached inside what is published.
//
// Plain values only, no Media3 classes: tested on the JVM (ListaCrescenteTest).
internal class ListaCrescente(private val url: String) {
    class Lista(
        val uri: String,            // address of the media playlist, after the redirects
        val tags: List<String>,
        val sequencia: Long,        // EXT-X-MEDIA-SEQUENCE
        val evento: Boolean,        // EXT-X-PLAYLIST-TYPE:EVENT
        val completa: Boolean,      // EXT-X-ENDLIST
        val aoVivo: Boolean,        // what Media3 says
        val inicioMs: Long,         // EXT-X-START, -1 = absent
        val janelaIniMs: Long,      // how far the window has slid since the first playlist
        val janelaMs: Long,         // published material
        val previstaMs: Long,       // running time from the catalogue, 0 = unknown
    )

    var filme = false; private set
    var alvoMs = 0L; private set          // point asked by this opening, 0 = the beginning
    var pediuInicio = false; private set  // the address of this opening carries startSec
    var chegou = false; private set       // and the server did start there
    var temInicio = false; private set    // the playlist says where to start (EXT-X-START)
    var reabre = false; private set       // this server can start again from any point
    private var recusou = false
    private var esperando = true
    private var primeiraSeq = -1L
    private var baseMs = 0L               // film time of the first segment of this opening
    private var janelaIniMs = 0L
    private var janelaMs = -1L
    private var declaradaMs = 0L
    private var previstaMs = 0L
    private var completa = false

    // A new request to the server: until its playlist arrives the clock stands at the point asked.
    fun abrir(alvo: Long, comInicio: Boolean) {
        alvoMs = alvo.coerceAtLeast(0L); pediuInicio = comInicio && alvoMs >= 1000L; chegou = false; esperando = true
        primeiraSeq = -1L; baseMs = if (pediuInicio) alvoMs else 0L
        janelaIniMs = 0L; janelaMs = -1L; completa = false
    }

    // True for the first playlist of an opening: the caller places the player then, before anything is loaded.
    fun ver(l: Lista): Boolean {
        val primeira = esperando
        esperando = false
        if (primeira) {
            primeiraSeq = l.sequencia
            declaradaMs = duracaoDeclarada(l.tags)
            temInicio = l.inicioMs >= 0L
            val de = if (declaradaMs > 0L) inicioDaUri(l.uri) else null
            chegou = pediuInicio && de != null
            if (pediuInicio && de == null) recusou = true
            // With a long GOP the playlist starts at the key frame before the point and EXT-X-START carries the difference.
            baseMs = if (de == null) 0L else (de - l.inicioMs.coerceAtLeast(0L)).coerceAtLeast(0L)
            // The address must be one we can extend, and the duration tag is what identifies this kind of server.
            reabre = !recusou && declaradaMs > 0L && url.contains(".m3u8", true)
        }
        previstaMs = l.previstaMs; completa = l.completa
        janelaIniMs = l.janelaIniMs; janelaMs = l.janelaMs
        // A broadcast has no known length, and its playlist rarely starts at the first segment. "Live" with an end is a
        // film that has just finished being written. Once a film, always a film.
        if (l.aoVivo) filme = filme || l.completa ||
            ((l.evento || primeiraSeq == 0L) && (declaradaMs > 0L || previstaMs > 0L))
        else filme = baseMs > 0L   // a finished playlist only needs this clock when it starts in the middle
        return primeira
    }

    val deslizou get() = janelaIniMs > 0L
    fun posicao(noLeitorMs: Long) = baseMs + janelaIniMs + noLeitorMs

    fun duracao(): Long {
        val publicado = if (janelaMs < 0L) 0L else baseMs + janelaIniMs + janelaMs
        return if (completa) publicado else if (declaradaMs > 0L) declaradaMs else maxOf(previstaMs, publicado)
    }

    // Film time -> position in the player, or -1 when it is outside what is published. A point a few seconds past the
    // end is left to the player, which waits for the next segments.
    fun destino(alvo: Long): Long {
        if (janelaMs < 0L) return -1L
        val rel = alvo - baseMs - janelaIniMs
        return if (rel >= 0L && rel <= janelaMs + (if (completa) 0L else ESPERA_MS)) rel else -1L
    }
    // The closest reachable point, for a server that cannot start elsewhere.
    fun limite(alvo: Long): Long =
        (alvo - baseMs - janelaIniMs).coerceIn(0L, (janelaMs - FOLGA_MS).coerceAtLeast(0L))

    // This opening may ask the point at once: the shape of the address is the one of the known server, without any
    // other parameter (a signed address must not be touched).
    fun conhecido(): Boolean = CONHECIDO.containsMatchIn(url)

    companion object {
        const val ESPERA_MS = 15_000L
        const val FOLGA_MS = 12_000L
        private val CONHECIDO = Regex("""^https?://[^/?#]+(?:/[^?#]*)?/hls/[^/?#]+/index\.m3u8(?:\?event=1)?$""")
        private val INICIO = Regex("""/at/(\d{1,6}(?:\.\d{1,3})?)/[^/?#]*(?:[?#].*)?$""")
        private const val DURACAO = "#EXT-X-TOTAL-DURATION:"

        fun duracaoDeclarada(tags: List<String>): Long {
            val s = tags.firstOrNull { it.startsWith(DURACAO) }?.substring(DURACAO.length)?.trim()?.toDoubleOrNull() ?: return 0L
            return if (s > 0.0 && s < 172_800.0) (s * 1000.0).toLong() else 0L
        }
        fun inicioDaUri(uri: String): Long? =
            INICIO.find(uri)?.groupValues?.get(1)?.toDoubleOrNull()?.let { (it * 1000.0).toLong() }

        // The same address, starting at this point. At the very beginning it stays as it is.
        fun comInicio(url: String, ms: Long): String {
            if (ms < 1000L) return url
            val cerquilha = url.substringAfter('#', "").let { if (it.isEmpty()) "" else "#$it" }
            val u = url.substringBefore('#')
            return u + (if (u.contains('?')) "&" else "?") + "startSec=" + ms / 1000L + "." +
                (ms % 1000L).toString().padStart(3, '0') + cerquilha
        }
    }
}
