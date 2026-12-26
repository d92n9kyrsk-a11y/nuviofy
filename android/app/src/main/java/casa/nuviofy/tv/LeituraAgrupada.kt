package casa.nuviofy.tv

import android.net.Uri
import androidx.media3.common.C
import androidx.media3.common.util.UnstableApi
import androidx.media3.datasource.DataSource
import androidx.media3.datasource.DataSpec
import androidx.media3.datasource.TransferListener

// Casa (2026-12-25): Interstellar, 80 GB 2160p remux on TorBox, Mi Box. After the 3 MB tail with the MKV index (Cues)
// was served from memory (12.87 s), nothing was opened again until 23.69 s, and the tracks came out only then: about
// 10.8 s of silence on every cold open of a big MKV. Media3's DefaultExtractorInput hands each read straight to the
// DataSource with the exact length the extractor wants, and MatroskaExtractor reads every EBML id, size and value on
// its own: a JVM run of the real MatroskaExtractor 1.8.0 over a synthetic 3 MB Cues made 1,100,118 read calls, 2.9
// bytes each. Every one of them crosses the whole chain (StatsDataSource, DefaultDataSource, OrigemPlayer with its
// allocator check, CacheDataSource and its sink, ParaleloDataSource with its cancellation check and the transfer
// listeners). With the real Media3 CacheDataSource and a listener, grouping the reads made the same parse 2.5-4x
// faster on the server; most of what is left is the extractor's own work.
//
// This sits on top of the chain: a small read is served from a 32 KB buffer filled by ONE upstream read. read() of
// the upstream returns what it has (it never waits for the whole buffer), so nothing waits longer than before; a read
// as big as the buffer goes straight through, with no copy. The bytes read ahead belong to the same opening (the
// same DataSpec window), and a new open() or close() drops them.
@UnstableApi
internal class LeituraAgrupada(private val acima: DataSource) : DataSource {
    companion object {
        const val TAMANHO = 32 shl 10
    }

    class Factory(private val fabrica: DataSource.Factory) : DataSource.Factory {
        override fun createDataSource(): DataSource = LeituraAgrupada(fabrica.createDataSource())
    }

    private val buf = ByteArray(TAMANHO)
    private var ini = 0
    private var fim = 0

    override fun addTransferListener(transferListener: TransferListener) = acima.addTransferListener(transferListener)

    override fun open(dataSpec: DataSpec): Long {
        ini = 0; fim = 0
        return acima.open(dataSpec)
    }

    override fun read(buffer: ByteArray, offset: Int, length: Int): Int {
        if (length == 0) return 0
        if (ini < fim) {
            val n = minOf(length, fim - ini)
            System.arraycopy(buf, ini, buffer, offset, n)
            ini += n
            return n
        }
        if (length >= TAMANHO) return acima.read(buffer, offset, length)
        val k = acima.read(buf, 0, TAMANHO)
        if (k == C.RESULT_END_OF_INPUT || k <= 0) return k
        val n = minOf(length, k)
        System.arraycopy(buf, 0, buffer, offset, n)
        ini = n; fim = k
        return n
    }

    override fun getUri(): Uri? = acima.uri

    override fun getResponseHeaders(): Map<String, List<String>> = acima.responseHeaders

    override fun close() {
        ini = 0; fim = 0
        acima.close()
    }
}
