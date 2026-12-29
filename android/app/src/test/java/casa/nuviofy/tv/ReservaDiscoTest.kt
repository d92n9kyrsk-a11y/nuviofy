package casa.nuviofy.tv

import org.junit.After
import org.junit.Assert.assertArrayEquals
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertTrue
import org.junit.Test
import java.nio.ByteBuffer

// Casa (2026-12-25): disk slots after the memory ones (ReservaNativa.vagasDisco and the disk path of escrever/ler).
class ReservaDiscoTest {
    private fun mb(n: Long) = n shl 20
    private val pasta = java.nio.file.Files.createTempDirectory("reserva").toFile()

    private fun arquivos() = pasta.listFiles { f -> f.name.startsWith("leitura-adiante") }!!.toList()

    @After fun limpar() {
        while (ReservaNativa.capacidade() > 0) ReservaNativa.devolver()
        ReservaNativa.esperarFaxina()
        pasta.deleteRecursively()
        ReservaNativa.pastaDisco = null
    }

    @Test fun quantasVagasDeDisco() {
        // Mi Box: 22 memory slots, 16 GB free: up to 512 MB in all.
        assertEquals(128 - 22, ReservaNativa.vagasDisco(ReservaNativa.ALVO_AUTO, 22, mb(16_000)))
        // 1 GB chosen: capped at 192 disk slots.
        assertEquals(192, ReservaNativa.vagasDisco(mb(1024), 0, mb(16_000)))
        // 2 GB of disk always stay free.
        assertEquals((2048 + 100 - 2048) / 4, ReservaNativa.vagasDisco(ReservaNativa.ALVO_AUTO, 0, mb(2048 + 100)))
        assertEquals(0, ReservaNativa.vagasDisco(ReservaNativa.ALVO_AUTO, 0, mb(2048 + 28)))
        // Memory already covers the target, or unknown disk.
        assertEquals(0, ReservaNativa.vagasDisco(mb(140), 36, mb(16_000)))
        assertEquals(0, ReservaNativa.vagasDisco(ReservaNativa.ALVO_AUTO, 22, 0))
    }

    @Test fun memoriaPrimeiroDepoisDiscoComOsMesmosBytes() {
        ReservaNativa.alocar = { ByteBuffer.allocate(it) }
        ReservaNativa.liberarMem = {}
        ReservaNativa.pastaDisco = pasta
        assertTrue(ReservaNativa.obter(8, 8))
        assertEquals(16, ReservaNativa.capacidade())
        assertEquals(8, ReservaNativa.capacidadeDisco())
        val tomadas = (0 until 16).map { assertNotNull(ReservaNativa.tomar()); it }
        assertEquals(16, tomadas.size)
        assertEquals(null, ReservaNativa.tomar())
        ReservaNativa.devolver()

        assertTrue(ReservaNativa.obter(8, 8))
        val mem = (0 until 8).map { ReservaNativa.tomar()!! }
        assertTrue(mem.all { it.indice < 8 })
        val disco = ReservaNativa.tomar()!!
        assertTrue(disco.indice >= 8)
        val dados = ByteArray(100_000) { (it * 13).toByte() }
        assertTrue(ReservaNativa.escrever(disco, 0, dados, 0, 60_000))
        assertTrue(ReservaNativa.escrever(disco, 60_000, dados, 60_000, 40_000))
        val volta = ByteArray(100_000)
        assertTrue(ReservaNativa.ler(disco, 0, volta, 0, 100_000))
        assertArrayEquals(dados, volta)
        ReservaNativa.esperarFaxina()   // the first session's file goes, this one stays
        assertEquals(1, arquivos().size)

        // A returned memory slot is handed out again before the free disk slots.
        ReservaNativa.soltar(mem[3])
        assertTrue(ReservaNativa.tomar()!!.indice < 8)
        // A disk slot given back is stale for its old holder.
        ReservaNativa.soltar(disco)
        assertFalse(ReservaNativa.escrever(disco, 0, dados, 0, 10))
        ReservaNativa.devolver()
        assertEquals(0, ReservaNativa.capacidade())
        ReservaNativa.esperarFaxina()
        assertEquals(0, arquivos().size)
        assertEquals(0L, ReservaNativa.discoAApagar())
    }

    @Test fun arquivoDeixadoPorProcessoMortoSai() {
        val velho = java.io.File(pasta, "leitura-adiante.bin").apply { writeBytes(ByteArray(1000)) }
        ReservaNativa.alocar = { ByteBuffer.allocate(it) }
        ReservaNativa.liberarMem = {}
        ReservaNativa.pastaDisco = pasta
        assertTrue(ReservaNativa.obter(8, 0))
        ReservaNativa.esperarFaxina()
        assertFalse(velho.exists())
    }

    // Casa (2026-12-29): Back, then another film at once: the first film's file is deleted while the second one plays.
    @Test fun filmeNovoSubitoDepoisNaoPerdeOArquivo() {
        ReservaNativa.alocar = { ByteBuffer.allocate(it) }
        ReservaNativa.liberarMem = {}
        ReservaNativa.pastaDisco = pasta
        val dados = ByteArray(50_000) { (it * 7).toByte() }
        repeat(50) {
            assertTrue(ReservaNativa.obter(8, 8))
            val v = (0 until 9).map { ReservaNativa.tomar()!! }.last()
            assertTrue(ReservaNativa.escrever(v, 0, dados, 0, dados.size))
            val volta = ByteArray(dados.size)
            assertTrue(ReservaNativa.ler(v, 0, volta, 0, volta.size))
            assertArrayEquals(dados, volta)
            ReservaNativa.devolver()
            assertEquals(0, ReservaNativa.capacidade())
            assertFalse(ReservaNativa.escrever(v, 0, dados, 0, 10))
        }
        ReservaNativa.esperarFaxina()
        assertEquals(0, arquivos().size)
    }

    @Test fun soDiscoQuandoAMemoriaNaoChega() {
        ReservaNativa.alocar = { null }
        ReservaNativa.liberarMem = {}
        ReservaNativa.pastaDisco = pasta
        assertTrue(ReservaNativa.obter(20, 10))
        assertEquals(10, ReservaNativa.capacidade())
        assertEquals(10, ReservaNativa.capacidadeDisco())
        ReservaNativa.devolver()
        ReservaNativa.pastaDisco = null
        assertFalse(ReservaNativa.obter(20, 10))
    }
}
