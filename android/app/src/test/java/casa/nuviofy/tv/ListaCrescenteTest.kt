package casa.nuviofy.tv

import org.junit.Assert.*
import org.junit.Test

class ListaCrescenteTest {
    private val url = "https://mux.example/hls/abc/index.m3u8"
    private val total = listOf("#EXT-X-VERSION:3", "#EXT-X-TOTAL-DURATION:7200.5")
    private fun lista(uri: String = url, tags: List<String> = total, seq: Long = 0, evento: Boolean = false,
                      completa: Boolean = false, aoVivo: Boolean = true, inicio: Long = -1, ini: Long = 0,
                      janela: Long = 30_000, prevista: Long = 0) =
        ListaCrescente.Lista(uri, tags, seq, evento, completa, aoVivo, inicio, ini, janela, prevista)

    @Test fun filmeComDuracaoDeclarada() {
        val l = ListaCrescente(url); l.abrir(0, false)
        assertTrue(l.ver(lista()))
        assertTrue(l.filme); assertTrue(l.reabre)
        assertEquals(7_200_500L, l.duracao())
        assertFalse(l.ver(lista(janela = 60_000)))
    }

    @Test fun diretaContinuaDireta() {
        val l = ListaCrescente(url); l.abrir(0, false)
        l.ver(lista(tags = emptyList(), seq = 812))
        assertFalse(l.filme)
        // Same for a broadcast opened as a title whose length is unknown.
        val m = ListaCrescente(url); m.abrir(0, false)
        m.ver(lista(tags = emptyList()))
        assertFalse(m.filme)
        // And for one with a catalogue length whose playlist had already slid.
        val n = ListaCrescente(url); n.abrir(0, false)
        n.ver(lista(tags = emptyList(), seq = 40, prevista = 5_400_000))
        assertFalse(n.filme)
    }

    @Test fun duracaoDoCatalogoAteOFim() {
        val l = ListaCrescente(url); l.abrir(0, false)
        l.ver(lista(tags = emptyList(), evento = true, prevista = 5_400_000))
        assertTrue(l.filme); assertFalse(l.reabre)
        assertEquals(5_400_000L, l.duracao())
        l.ver(lista(tags = emptyList(), evento = true, janela = 5_500_000, prevista = 5_400_000))
        assertEquals(5_500_000L, l.duracao())
        l.ver(lista(tags = emptyList(), evento = true, completa = true, janela = 5_310_000, prevista = 5_400_000))
        assertEquals(5_310_000L, l.duracao())
    }

    @Test fun listaPronta() {
        val l = ListaCrescente(url); l.abrir(600_000, false)
        l.ver(lista(completa = true, aoVivo = false, janela = 7_200_500))
        assertFalse(l.filme)
    }

    @Test fun janelaQueDesliza() {
        val l = ListaCrescente(url); l.abrir(0, false)
        l.ver(lista()); assertFalse(l.deslizou)
        l.ver(lista(seq = 20, ini = 120_000, janela = 500_000))
        assertTrue(l.filme); assertTrue(l.deslizou)
        assertEquals(130_000L, l.posicao(10_000))
        assertEquals(80_000L, l.destino(200_000))
        assertEquals(-1L, l.destino(60_000))
        assertEquals(-1L, l.destino(3_600_000))
        assertEquals(488_000L, l.limite(3_600_000))
        assertEquals(0L, l.limite(60_000))
    }

    @Test fun retomadaNoServidor() {
        val l = ListaCrescente(url); l.abrir(0, false)
        l.ver(lista())
        l.abrir(3_600_000, true)
        assertEquals(3_600_000L, l.posicao(0)); assertEquals(7_200_500L, l.duracao())
        assertTrue(l.filme); assertEquals(-1L, l.destino(3_601_000))
        assertTrue(l.ver(lista(uri = "https://mux.example/hls/abc/at/3600.000/media.m3u8", inicio = 0)))
        assertTrue(l.chegou)
        assertEquals(3_605_000L, l.posicao(5_000)); assertEquals(5_000L, l.destino(3_605_000))
        assertEquals(-1L, l.destino(10_000))
    }

    @Test fun retomadaNoQuadroChaveAnterior() {
        val l = ListaCrescente(url); l.abrir(3_600_000, true)
        l.ver(lista(uri = "https://mux.example/hls/abc/at/3600.000/index.m3u8?event=1", inicio = 8_000))
        assertEquals(3_600_000L, l.posicao(8_000))
    }

    @Test fun servidorQueIgnoraOPonto() {
        val l = ListaCrescente(url); l.abrir(3_600_000, true)
        l.ver(lista())
        assertFalse(l.chegou); assertFalse(l.reabre); assertEquals(0L, l.posicao(0))
        assertEquals(18_000L, l.limite(3_600_000))
    }

    @Test fun fimDoFilmeAbertoNoMeio() {
        val l = ListaCrescente(url); l.abrir(7_190_000, true)
        l.ver(lista(uri = "https://mux.example/hls/abc/at/7190.000/index.m3u8", completa = true, aoVivo = false, janela = 10_500))
        assertTrue(l.filme); assertEquals(7_200_500L, l.duracao())
    }

    @Test fun enderecos() {
        assertEquals("$url?startSec=61.005", ListaCrescente.comInicio(url, 61_005))
        assertEquals("$url?event=1&startSec=61.500#x", ListaCrescente.comInicio("$url?event=1#x", 61_500))
        assertEquals(url, ListaCrescente.comInicio(url, 400))
        assertNull(ListaCrescente.inicioDaUri(url))
        assertEquals(12_500L, ListaCrescente.inicioDaUri("https://a/hls/t/at/12.5/index.m3u8"))
        assertTrue(ListaCrescente(url).conhecido())
        assertTrue(ListaCrescente("$url?event=1").conhecido())
        assertFalse(ListaCrescente("$url?sig=1").conhecido())
        assertFalse(ListaCrescente("https://cdn.example/film/index.m3u8").conhecido())
        assertEquals(0L, ListaCrescente.duracaoDeclarada(listOf("#EXT-X-TOTAL-DURATION:x")))
    }
}
