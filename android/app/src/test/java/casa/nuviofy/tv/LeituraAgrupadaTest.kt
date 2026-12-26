package casa.nuviofy.tv

import android.net.Uri
import androidx.media3.common.C
import androidx.media3.datasource.BaseDataSource
import androidx.media3.datasource.DataSpec
import org.junit.Assert.assertArrayEquals
import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Test

// Casa (2026-12-25): LeituraAgrupada must give back exactly the bytes of the source, in order, with fewer upstream reads.
class LeituraAgrupadaTest {
    // Serves `dados` from the DataSpec position; each read returns at most `fatia` bytes, like a network source.
    private class Fonte(private val dados: ByteArray, private val fatia: Int) : BaseDataSource(true) {
        var leituras = 0
        var aberturas = 0
        private var pos = 0
        private var uri: Uri? = null
        override fun open(dataSpec: DataSpec): Long {
            aberturas++; uri = dataSpec.uri; pos = dataSpec.position.toInt()
            return (dados.size - pos).toLong()
        }
        override fun read(buffer: ByteArray, offset: Int, length: Int): Int {
            if (length == 0) return 0
            leituras++
            if (pos >= dados.size) return C.RESULT_END_OF_INPUT
            val n = minOf(length, fatia, dados.size - pos)
            System.arraycopy(dados, pos, buffer, offset, n); pos += n
            return n
        }
        override fun getUri(): Uri? = uri
        override fun close() { uri = null }
    }

    private val dados = ByteArray(200_000) { (it * 31 + 7).toByte() }
    private val spec = DataSpec(Uri.parse("https://example.invalid/video.mkv"))

    private fun lerTudo(src: LeituraAgrupada, tamanhos: IntArray): ByteArray {
        val saida = java.io.ByteArrayOutputStream()
        val tmp = ByteArray(LeituraAgrupada.TAMANHO * 2)
        var i = 0
        while (true) {
            val n = src.read(tmp, 0, tamanhos[i++ % tamanhos.size])
            if (n == C.RESULT_END_OF_INPUT) break
            saida.write(tmp, 0, n)
        }
        return saida.toByteArray()
    }

    @Test fun leiturasPequenasDevolvemOsMesmosBytesComPoucasLeiturasAcima() {
        val fonte = Fonte(dados, Int.MAX_VALUE)
        val src = LeituraAgrupada(fonte)
        src.open(spec)
        assertArrayEquals(dados, lerTudo(src, intArrayOf(1, 3, 2, 8, 1, 4)))
        // 200 KB in 32 KB fills plus the end: a handful of reads instead of about 60 thousand.
        assertTrue("upstream reads: ${fonte.leituras}", fonte.leituras <= 10)
    }

    @Test fun fonteQueDevolvePoucoNaoEsperaEnchimentoCompleto() {
        val fonte = Fonte(dados, 1000)
        val src = LeituraAgrupada(fonte)
        src.open(spec)
        assertArrayEquals(dados, lerTudo(src, intArrayOf(5, 7000, 2, 40_000, 1)))
    }

    @Test fun leituraGrandePassaDireto() {
        val fonte = Fonte(dados, Int.MAX_VALUE)
        val src = LeituraAgrupada(fonte)
        src.open(spec)
        val tmp = ByteArray(LeituraAgrupada.TAMANHO)
        assertEquals(LeituraAgrupada.TAMANHO, src.read(tmp, 0, LeituraAgrupada.TAMANHO))
        assertEquals(1, fonte.leituras)
        assertArrayEquals(dados.copyOfRange(0, LeituraAgrupada.TAMANHO), tmp)
    }

    @Test fun novaAberturaDescartaOQueSobrou() {
        val fonte = Fonte(dados, Int.MAX_VALUE)
        val src = LeituraAgrupada(fonte)
        src.open(spec)
        val um = ByteArray(1)
        src.read(um, 0, 1)
        src.close()
        src.open(spec.subrange(100_000))
        src.read(um, 0, 1)
        assertEquals(dados[100_000], um[0])
        assertEquals(2, fonte.aberturas)
        assertEquals(spec.uri, src.uri)
    }
}
