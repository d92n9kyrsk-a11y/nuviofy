package casa.nuviofy.tv

import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Test

// Casa (2026-12-22): how many 4 MB native slots a chosen buffer size gets (ReservaNativa.vagasDoPreset).
class ReservaTamanhoTest {
    private fun mb(n: Long) = n shl 20
    private fun vagas(preset: Long, heap: Long, livre: Long, total: Long, pouca: Boolean = false, b64: Boolean = true) =
        ReservaNativa.vagasDoPreset(mb(preset), mb(heap), mb(livre), mb(total), pouca, b64)

    @Test fun umGigaSoComMemoria() {
        assertEquals((1024 - 170) / 4, vagas(1024, 170, 2400, 3900))
        assertEquals((1000 - 170 - 384) / 4, vagas(1024, 170, 1000, 3900))   // 384 MB stay free
        assertEquals(128, vagas(1024, 170, 2400, 3900, b64 = false))         // 32-bit process
    }

    @Test fun aparelhoComPoucaRamFicaNoTetoMedido() {
        assertEquals(36, vagas(1024, 85, 1200, 1917, pouca = true, b64 = false))
        assertEquals(0, vagas(256, 85, 480, 1917, pouca = true, b64 = false))
        assertTrue(vagas(256, 85, 700, 1917, pouca = true, b64 = false) in 8..36)
    }

    @Test fun automaticoDeixa384MbLivres() {
        assertEquals(36, ReservaNativa.vagasAuto(mb(1200)))
        assertEquals(29, ReservaNativa.vagasAuto(mb(500)))
        assertEquals(8, ReservaNativa.vagasAuto(mb(416)))
        assertEquals(0, ReservaNativa.vagasAuto(mb(415)))
        assertEquals(0, ReservaNativa.vagasAuto(0))
    }

    @Test fun oQueCabeNoHeapNaoUsaVagas() {
        assertEquals(0, vagas(64, 64, 2400, 3900))
        assertEquals(0, vagas(128, 100, 2400, 3900))   // 7 slots are not worth it
        assertEquals(0, vagas(1024, 170, 0, 0))        // unknown memory
    }
}
