package casa.nuviofy.tv

import androidx.media3.common.C
import androidx.media3.datasource.DataSpec
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test
import java.io.ByteArrayInputStream
import java.io.IOException
import java.io.InputStream
import java.io.InterruptedIOException
import java.util.concurrent.atomic.AtomicReference
import java.net.HttpURLConnection
import java.net.SocketTimeoutException
import java.net.URL
import java.util.concurrent.CountDownLatch
import java.util.concurrent.TimeUnit
import java.util.concurrent.atomic.AtomicBoolean
import java.util.concurrent.atomic.AtomicInteger

class ParaleloDataSourceTest {
    private open class ConexaoFalsa(url: URL) : HttpURLConnection(url) {
        val desconectou = AtomicBoolean()
        override fun connect() = Unit
        override fun usingProxy(): Boolean = false
        override fun disconnect() { desconectou.set(true) }
        override fun getInputStream(): InputStream = ByteArrayInputStream(byteArrayOf(1))
        override fun getResponseCode(): Int = HTTP_OK
        override fun getResponseMessage(): String = "OK"
    }

    // Answers 206 honouring the requested Range: it returns exactly the bytes of the window,
    // like a real Range server.
    private open class ConexaoFaixa(url: URL, private val total: Long) : ConexaoFalsa(url) {
        private val pedidos = HashMap<String, String>()
        override fun setRequestProperty(key: String?, value: String?) {
            if (key != null && value != null) pedidos[key] = value
        }
        override fun getRequestProperty(key: String?): String? = pedidos[key]
        // An invalid range (last < first) is 416, like a real server.
        override fun getResponseCode(): Int =
            if (fim() < ini()) HTTP_REQ_TOO_LONG else HTTP_PARTIAL
        override fun getContentLengthLong(): Long = fim() - ini() + 1
        override fun getHeaderField(name: String?): String? =
            if (name == "Content-Range") "bytes ${ini()}-${fim()}/$total" else super.getHeaderField(name)
        override fun getInputStream(): InputStream =
            ByteArrayInputStream(ByteArray((fim() - ini() + 1).toInt()))
        private fun ini(): Long = faixa().first
        private fun fim(): Long = faixa().second
        private fun faixa(): Pair<Long, Long> {
            val corpo = (pedidos["Range"] ?: "bytes=0-").removePrefix("bytes=")
            val ini = corpo.substringBefore('-').toLong()
            val fim = corpo.substringAfter('-', "")
            // Casa (2026-12-13): a real server stops at the end of the file, whatever was asked.
            return ini to (if (fim.isEmpty()) total - 1 else minOf(fim.toLong(), total - 1))
        }
    }

    @Test fun aberturaInicialRepeteFalhaDeConexaoComBackoffLimitado() {
        val aberturas = AtomicInteger()
        val conexoes = ArrayList<ConexaoFalsa>()
        val esperas = ArrayList<Long>()
        val fonte = ParaleloDataSource(null, emptyMap(),
            novaConexao = { url ->
                val tentativa = aberturas.incrementAndGet()
                val c = if (tentativa < 3) object : ConexaoFalsa(url) {
                    override fun getResponseCode(): Int = throw IOException("sem rota")
                } else ConexaoFalsa(url)
                conexoes += c
                c
            },
            dormir = { esperas += it })

        fonte.conectarComRetry(URL("https://example.invalid/video.mkv"), 0, 1023)
        fonte.close()

        assertEquals(3, aberturas.get())
        assertEquals(listOf(250L, 750L), esperas)
        assertTrue(conexoes.take(2).all { it.desconectou.get() })
    }

    @Test fun timeoutDeSocketTambemRecebeTresTentativas() {
        val aberturas = AtomicInteger()
        val esperas = ArrayList<Long>()
        val fonte = ParaleloDataSource(null, emptyMap(),
            novaConexao = { url ->
                object : ConexaoFalsa(url) {
                    override fun getResponseCode(): Int {
                        aberturas.incrementAndGet()
                        throw SocketTimeoutException("timeout")
                    }
                }
            },
            dormir = { esperas += it })

        try {
            fonte.conectarComRetry(URL("https://example.invalid/video.mkv"), 0, 1023)
        } catch (e: FalhaDownloadParalelo) {
            assertTrue(e.cause is SocketTimeoutException)
        }
        finally { fonte.close() }

        assertEquals(3, aberturas.get())
        assertEquals(listOf(250L, 750L), esperas)
    }

    @Test fun closeNaoDevolveCabecalhoObsoleto() {
        lateinit var fonte: ParaleloDataSource
        fonte = ParaleloDataSource(null, emptyMap(), novaConexao = { url ->
            object : ConexaoFalsa(url) {
                override fun getResponseCode(): Int { fonte.close(); return HTTP_OK }
            }
        }, dormir = { throw AssertionError("cancelamento nao deve repetir") })
        try {
            fonte.conectarComRetry(URL("https://example.invalid/video.mkv"), 0, 3)
            throw AssertionError("devolveu conexao depois de close")
        } catch (_: InterruptedIOException) {} finally { fonte.close() }
    }

    @Test fun closeCancelaLeituraUnicaMesmoSeSocketDevolverBytes() {
        val fonte = ParaleloDataSource(null, emptyMap())
        val entrada = ParaleloDataSource::class.java.getDeclaredField("unicaIn")
        entrada.isAccessible = true
        ParaleloDataSource.Estat.conexoes.incrementAndGet()
        entrada.set(fonte, object : InputStream() {
            override fun read(): Int { fonte.close(); return 1 }
        })
        try {
            fonte.read(ByteArray(1), 0, 1)
            throw AssertionError("entregou bytes depois de close")
        } catch (_: InterruptedIOException) {} finally { fonte.close() }
        assertEquals(0, ParaleloDataSource.Estat.conexoes.get())
    }

    @Test fun pedacoRepeteConnectEDesconectaAntesDoBackoff() {
        val aberturas = AtomicInteger()
        val conexoes = ArrayList<ConexaoFalsa>()
        val esperas = ArrayList<Long>()
        val fonte = ParaleloDataSource(null, emptyMap(), novaConexao = { url ->
            val tentativa = aberturas.incrementAndGet()
            val c = object : ConexaoFalsa(url) {
                override fun getResponseCode(): Int =
                    if (tentativa < 3) throw IOException("sem rota") else HTTP_PARTIAL
                override fun getInputStream(): InputStream = ByteArrayInputStream(byteArrayOf(1, 2, 3, 4))
                override fun getContentLengthLong(): Long = 4
            }
            conexoes += c
            c
        }, dormir = {
            assertTrue(conexoes.last().desconectou.get())
            assertEquals(0, ParaleloDataSource.Estat.conexoes.get())
            esperas += it
        })
        // Casa (18/12/2026): B16 gave baixar a fourth parameter (the native slot, null = heap) and
        // made it return a Pedaco; the heap piece keeps its bytes in the private field "dados".
        val baixar = ParaleloDataSource::class.java.getDeclaredMethod("baixar",
            URL::class.java, Long::class.javaPrimitiveType, Long::class.javaPrimitiveType,
            ReservaNativa.Vaga::class.java)
        baixar.isAccessible = true
        try {
            val pedaco = baixar.invoke(fonte, URL("https://example.invalid/video.mkv"), 0L, 3L, null)!!
            val campo = pedaco.javaClass.getDeclaredField("dados").apply { isAccessible = true }
            val dados = campo.get(pedaco) as ByteArray
            assertEquals(listOf<Byte>(1, 2, 3, 4), dados.toList())
        } finally { fonte.close() }
        assertEquals(3, aberturas.get())
        assertEquals(listOf(250L, 750L), esperas)
        assertTrue(conexoes.take(2).all { it.desconectou.get() })
        assertFalse(conexoes.last().desconectou.get())   // body read whole: kept alive for the next piece
        assertEquals(0, ParaleloDataSource.Estat.conexoes.get())
    }

    @Test fun janelaPequenaUsaConexaoUnicaSemPool() {
        // Small hole in the seek-cache: 2 bytes in a 24 GB file. Leftover of the parallel
        // regression: the reopen at offset-2 with 0 MB remaining.
        val aberturas = AtomicInteger()
        val fonte = ParaleloDataSource(null, emptyMap(), novaConexao = { url ->
            aberturas.incrementAndGet()
            ConexaoFaixa(url, 24891962527L)
        }, dormir = { throw AssertionError("janela pequena nao deve esperar retry") })
        val exec = ParaleloDataSource::class.java.getDeclaredField("exec")
        exec.isAccessible = true
        val pos = 613230488L
        val len = fonte.open(DataSpec.Builder()
            .setUri(android.net.Uri.parse("https://example.invalid/video.mkv"))
            .setPosition(pos)
            .setLength(2L)
            .build())
        assertEquals(2L, len)
        assertEquals(1, aberturas.get())      // one connection, no reopen
        assertEquals(null, exec.get(fonte))   // sem pool
        val buf = ByteArray(2)
        assertEquals(2, fonte.read(buf, 0, 2))
        assertEquals(0, buf[0].toInt() and 0xFF)
        assertEquals(C.RESULT_END_OF_INPUT.toLong(), fonte.read(buf, 0, 2).toLong())
        fonte.close()
    }

    @Test fun janelaMediaMaiorQueASondaServeAJanelaInteira() {
        // 3 MB requested: above the probe (1 MB), below the pool threshold. The single connection
        // must not inherit the probe's cap and end at 1 MB.
        val fonte = ParaleloDataSource(null, emptyMap(), novaConexao = { url ->
            ConexaoFaixa(url, 24891962527L)
        }, dormir = { throw AssertionError("conexao viva nao deve esperar retry") })
        val janela = 3L shl 20
        val len = fonte.open(DataSpec.Builder()
            .setUri(android.net.Uri.parse("https://example.invalid/video.mkv"))
            .setPosition(1000L)
            .setLength(janela)
            .build())
        assertEquals(janela, len)
        val buf = ByteArray(1 shl 16)
        var lidos = 0L
        while (true) {
            val n = fonte.read(buf, 0, buf.size)
            if (n == C.RESULT_END_OF_INPUT) break
            lidos += n
        }
        fonte.close()
        assertEquals(janela, lidos)
    }

    @Test fun buracoGrandeNaoBaixaTudoNaSonda() {
        // Backward seek over 200 MB without cache: the probe stays at FIRST, the rest goes through
        // the pool, never a 200 MB ByteArray on the thread of whoever opened it.
        val conexoes = java.util.Collections.synchronizedList(ArrayList<ConexaoFaixa>())
        val fonte = ParaleloDataSource(null, emptyMap(), novaConexao = { url ->
            ConexaoFaixa(url, 24891962527L).also { conexoes += it }
        }, dormir = { throw AssertionError("conexao viva nao deve esperar retry") })
        try {
            val len = fonte.open(DataSpec.Builder()
                .setUri(android.net.Uri.parse("https://example.invalid/video.mkv"))
                .setPosition(0L)
                .setLength(200L shl 20)
                .build())
            assertEquals(200L shl 20, len)
            assertEquals("bytes=0-${(1 shl 20) - 1}", conexoes[0].getRequestProperty("Range"))
        } finally {
            fonte.close()
        }
    }

    @Test fun aberturaComumUsaParalelo() {
        // Common progressive opening (length UNSET, 24 GB file): the pool must be created. The
        // window is the rest of the file, not the probe piece.
        val fonte = ParaleloDataSource(null, emptyMap(), novaConexao = { url ->
            ConexaoFaixa(url, 24891962527L)
        }, dormir = { throw AssertionError("conexao viva nao deve esperar retry") })
        val exec = ParaleloDataSource::class.java.getDeclaredField("exec")
        exec.isAccessible = true
        var pool: java.util.concurrent.ExecutorService? = null
        try {
            val len = fonte.open(DataSpec.Builder()
                .setUri(android.net.Uri.parse("https://example.invalid/video.mkv"))
                .setPosition(0L)
                .setLength(C.LENGTH_UNSET.toLong())
                .build())
            assertEquals(24891962527L, len)
            pool = exec.get(fonte) as java.util.concurrent.ExecutorService
            assertTrue("abertura comum deve criar o pool", pool != null)
            val buf = ByteArray(16)
            assertEquals(16, fonte.read(buf, 0, 16))
        } finally {
            fonte.close()
            // The pool threads count +1/-1 in Estat.conexoes: without waiting for them, the balance
            // leaks into the assert of the next test.
            pool?.let { assertTrue(it.awaitTermination(10, TimeUnit.SECONDS)) }
            assertEquals(0, ParaleloDataSource.Estat.conexoes.get())
        }
    }

    @Test fun fimDoArquivoDivideOIndiceEntreAsConexoes() {
        // Ant-Man (Shield, 16/10/2026): Media3 opened the last 4 002 478 bytes of a
        // 50 881 735 023 byte file to read the index (Cues). Over the single connection, 24 s.
        // Now: a 1 MB probe plus the rest in pieces through the pool, at the same time, and the
        // bytes arrive whole and in order.
        val total = 50881735023L
        val pos = 50877732545L
        val conexoes = java.util.Collections.synchronizedList(ArrayList<ConexaoFaixa>())
        val fonte = ParaleloDataSource(null, emptyMap(), novaConexao = { url ->
            object : ConexaoFaixa(url, total) {
                // Cada byte carrega o proprio offset: a ordem e conferivel.
                override fun getInputStream(): InputStream {
                    val r = getRequestProperty("Range")!!.removePrefix("bytes=")
                    val ini = r.substringBefore('-').toLong()
                    val fim = r.substringAfter('-').let { if (it.isEmpty()) total - 1 else it.toLong() }
                    return ByteArrayInputStream(ByteArray((fim - ini + 1).toInt()) { ((ini + it) % 251).toByte() })
                }
            }.also { conexoes += it }
        }, dormir = { throw AssertionError("conexao viva nao deve esperar retry") })
        val exec = ParaleloDataSource::class.java.getDeclaredField("exec")
        exec.isAccessible = true
        var pool: java.util.concurrent.ExecutorService? = null
        try {
            val len = fonte.open(DataSpec.Builder()
                .setUri(android.net.Uri.parse("https://example.invalid/video.mkv"))
                .setPosition(pos)
                .setLength(C.LENGTH_UNSET.toLong())
                .build())
            assertEquals(total - pos, len)
            pool = exec.get(fonte) as java.util.concurrent.ExecutorService?
            assertTrue("o fim do arquivo deve usar o pool", pool != null)
            val buf = ByteArray(1 shl 16)
            var lidos = 0L
            while (true) {
                val n = fonte.read(buf, 0, buf.size)
                if (n == C.RESULT_END_OF_INPUT) break
                for (i in 0 until n) assertEquals(((pos + lidos + i) % 251).toByte(), buf[i])
                lidos += n
            }
            assertEquals(total - pos, lidos)
            val faixas = conexoes.map { it.getRequestProperty("Range") }
            assertEquals("bytes=$pos-${pos + (1 shl 20) - 1}", faixas[0])
            // The probe keeps 1/4 of the window; the rest goes in 3 contiguous pieces up to the last
            // byte (creation order depends on the threads).
            assertEquals(4, faixas.size)
            val pedacos = faixas.drop(1).map { f ->
                val r = f!!.removePrefix("bytes=")
                r.substringBefore('-').toLong() to r.substringAfter('-').toLong()
            }.sortedBy { it.first }
            assertEquals(pos + (total - pos + 3) / 4, pedacos.first().first)
            assertEquals(total - 1, pedacos.last().second)
            for (i in 1 until pedacos.size) assertEquals(pedacos[i - 1].second + 1, pedacos[i].first)
        } finally {
            fonte.close()
            pool?.let { assertTrue(it.awaitTermination(10, TimeUnit.SECONDS)) }
            assertEquals(0, ParaleloDataSource.Estat.conexoes.get())
        }
    }

    // Casa (2026-12-18): B16. With native slots (heap ByteBuffers here) the bytes still arrive whole and in order,
    // the read-ahead goes past the 12 heap pieces, and every slot is given back on close.
    @Test fun reservaNativaEntregaEmOrdemEDevolveAsVagas() {
        val total = 60L shl 20
        val padrao = { p: Long -> (p % 251).toInt() }
        class ConexaoPadrao(url: URL) : ConexaoFaixa(url, total) {
            override fun getInputStream(): InputStream {
                val r = (getRequestProperty("Range") ?: "bytes=0-").removePrefix("bytes=")
                var p = r.substringBefore('-').toLong()
                val f = r.substringAfter('-', "").let { if (it.isEmpty()) total - 1 else minOf(it.toLong(), total - 1) }
                return object : InputStream() {
                    override fun read(): Int = if (p > f) -1 else padrao(p++)
                    override fun read(b: ByteArray, off: Int, len: Int): Int {
                        if (p > f) return -1
                        val n = minOf(len.toLong(), f - p + 1).toInt()
                        for (i in 0 until n) b[off + i] = padrao(p++).toByte()
                        return n
                    }
                }
            }
        }
        val alocadas = AtomicInteger()
        ReservaNativa.alocar = { alocadas.incrementAndGet(); java.nio.ByteBuffer.allocate(it) }
        ReservaNativa.liberarMem = { alocadas.decrementAndGet() }
        assertTrue(ReservaNativa.obter(10))
        val pedidosMax = AtomicInteger()
        val fonte = ParaleloDataSource(null, emptyMap(), novaConexao = { ConexaoPadrao(it) },
            dormir = { throw AssertionError("conexao viva nao deve esperar retry") }, reserva = true)
        val campoPedidos = ParaleloDataSource::class.java.getDeclaredField("pedidos").also { it.isAccessible = true }
        try {
            val len = fonte.open(DataSpec.Builder()
                .setUri(android.net.Uri.parse("https://example.invalid/video.mkv"))
                .setPosition(0).setLength(C.LENGTH_UNSET.toLong()).build())
            assertEquals(total, len)
            val buf = ByteArray(1 shl 16)
            var pos = 0L
            while (true) {
                val n = fonte.read(buf, 0, buf.size)
                if (n == C.RESULT_END_OF_INPUT) break
                for (i in 0 until n) assertEquals(padrao(pos + i).toByte(), buf[i])
                pos += n
                pedidosMax.set(maxOf(pedidosMax.get(), (campoPedidos.get(fonte) as HashMap<*, *>).size))
                // Stop halfway once: close with slots still taken must give them all back.
                if (pos >= total / 2) break
            }
            assertTrue("read-ahead used the slots", pedidosMax.get() >= 9)
        } finally { fonte.close() }
        assertEquals(10, ReservaNativa.livresAgora())
        ReservaNativa.devolver()
        assertEquals(0, ReservaNativa.capacidade())
        assertEquals(0, alocadas.get())
    }

    // Le a janela inteira e devolve os Ranges pedidos.
    private fun lerFim(total: Long, janela: Long): Pair<List<String>, Boolean> {
        val conexoes = java.util.Collections.synchronizedList(ArrayList<ConexaoFaixa>())
        val fonte = ParaleloDataSource(null, emptyMap(), novaConexao = { url ->
            ConexaoFaixa(url, total).also { conexoes += it }
        }, dormir = { throw AssertionError("conexao viva nao deve esperar retry") })
        val exec = ParaleloDataSource::class.java.getDeclaredField("exec")
        exec.isAccessible = true
        var pool: java.util.concurrent.ExecutorService? = null
        try {
            val len = fonte.open(DataSpec.Builder()
                .setUri(android.net.Uri.parse("https://example.invalid/video.mkv"))
                .setPosition(total - janela)
                .setLength(C.LENGTH_UNSET.toLong())
                .build())
            assertEquals(janela, len)
            pool = exec.get(fonte) as java.util.concurrent.ExecutorService?
            val buf = ByteArray(1 shl 16)
            var lidos = 0L
            while (true) {
                val n = fonte.read(buf, 0, buf.size)
                if (n == C.RESULT_END_OF_INPUT) break
                lidos += n
            }
            assertEquals(janela, lidos)
        } finally {
            fonte.close()
            pool?.let { assertTrue(it.awaitTermination(10, TimeUnit.SECONDS)) }
        }
        return conexoes.map { it.getRequestProperty("Range")!! } to (pool != null)
    }

    @Test fun indiceMenorQueASondaTambemSeDivide() {
        // Another remux (Shield, 17/10/2026): 612 132 final bytes, 5.3 s over the single
        // connection. The probe already covered the window; now it keeps 1/4 of it.
        val (faixas, pool) = lerFim(54212259960L, 612132L)
        assertTrue(pool)
        assertEquals(4, faixas.size)
    }

    @Test fun fimDoArquivoMinusculoSegueNaConexaoUnica() {
        // 200 KB at the end: less than two minimum pieces, so no pool.
        val (faixas, pool) = lerFim(24891962527L, 200L shl 10)
        assertFalse(pool)
        assertEquals(1, faixas.size)   // the probe already covers the window: no second connection
    }

    // Addon link that redirects (307) to the debrid CDN; the host in `vencido` answers 403
    // (expired link).
    private class Rede(val total: Long) {
        val noAddon = AtomicInteger()
        val noCdn = AtomicInteger()
        @Volatile var cdn = "https://cdn1.invalid/f?token=a"
        @Volatile var vencido = ""
        // Host that answers 200 with a 5000-byte "error clip".
        @Volatile var clipe = ""
        fun conexao(url: URL): HttpURLConnection =
            if (url.host == "addon.invalid") {
                noAddon.incrementAndGet()
                val destino = cdn
                object : ConexaoFalsa(url) {
                    override fun getResponseCode(): Int = 307
                    override fun getHeaderField(name: String?): String? =
                        if (name == "Location") destino else null
                }
            } else {
                noCdn.incrementAndGet()
                val recusa = url.host == vencido
                if (url.host == clipe) object : ConexaoFalsa(url) {
                    override fun getResponseCode(): Int = HTTP_OK
                    override fun getContentLengthLong(): Long = 5000
                    override fun getInputStream(): InputStream = ByteArrayInputStream(ByteArray(5000))
                    override fun getHeaderField(name: String?): String? = null
                } else object : ConexaoFaixa(url, total) {
                    override fun getResponseCode(): Int = if (recusa) HTTP_FORBIDDEN else super.getResponseCode()
                }
            }
    }

    private fun abrirDois(fonte: ParaleloDataSource, pos: Long) {
        try {
            fonte.open(DataSpec.Builder()
                .setUri(android.net.Uri.parse("https://addon.invalid/play/abc"))
                .setPosition(pos).setLength(2L).build())
        } finally { fonte.close() }
    }

    @Test fun aberturaSeguinteVaiDiretoAoDestinoDoAddon() {
        val rede = Rede(24891962527L)
        val destinos = DestinosAddon(agora = { 1000L })
        val nova = { ParaleloDataSource(null, emptyMap(), destinos = destinos, novaConexao = rede::conexao,
            dormir = { throw AssertionError("nao deve esperar retry") }) }
        abrirDois(nova(), 0L)
        assertEquals(1, rede.noAddon.get())
        // Index at the end, back to the start, seek: none of them goes through the addon again.
        abrirDois(nova(), 24891962000L)
        abrirDois(nova(), 5000L)
        assertEquals(1, rede.noAddon.get())
        assertEquals(3, rede.noCdn.get())
    }

    @Test fun destinoRecusadoVoltaAoAddonEGuardaONovo() {
        val rede = Rede(24891962527L)
        val destinos = DestinosAddon(agora = { 1000L })
        val nova = { ParaleloDataSource(null, emptyMap(), destinos = destinos, novaConexao = rede::conexao,
            dormir = { throw AssertionError("nao deve esperar retry") }) }
        abrirDois(nova(), 0L)
        // The CDN link expired: 403 at the saved destination, so the addon gives a new one.
        rede.vencido = "cdn1.invalid"
        rede.cdn = "https://cdn2.invalid/f?token=b"
        val cdnAntes = rede.noCdn.get()
        abrirDois(nova(), 7000L)
        assertEquals(2, rede.noAddon.get())
        assertEquals(cdnAntes + 2, rede.noCdn.get())   // cdn1 recusou, cdn2 serviu
        assertEquals("cdn2.invalid", destinos.buscar("https://addon.invalid/play/abc")?.host)
        // And the next opening already goes straight to cdn2.
        abrirDois(nova(), 9000L)
        assertEquals(2, rede.noAddon.get())
    }

    @Test fun destinoQueServeOutroArquivoVoltaAoAddon() {
        // The expired CDN answers 200 with a 5000-byte error clip instead of 403: the size does
        // not match the file's, so it is not that.
        val rede = Rede(24891962527L)
        val destinos = DestinosAddon(agora = { 1000L })
        val nova = { ParaleloDataSource(null, emptyMap(), destinos = destinos, novaConexao = rede::conexao,
            dormir = { throw AssertionError("nao deve esperar retry") }) }
        abrirDois(nova(), 0L)
        assertEquals(24891962527L, destinos.tamanhoDe("https://addon.invalid/play/abc"))
        rede.clipe = "cdn1.invalid"
        rede.cdn = "https://cdn2.invalid/f?token=b"
        val fonte = nova()
        val len = try {
            fonte.open(DataSpec.Builder()
                .setUri(android.net.Uri.parse("https://addon.invalid/play/abc"))
                .setPosition(7000L).setLength(2L).build())
        } finally { fonte.close() }
        assertEquals(2L, len)
        assertEquals(2, rede.noAddon.get())
        assertEquals("cdn2.invalid", destinos.buscar("https://addon.invalid/play/abc")?.host)
    }

    @Test fun destinoVencidoNaoEReusado() {
        val rede = Rede(24891962527L)
        var agora = 0L
        val destinos = DestinosAddon(agora = { agora })
        val nova = { ParaleloDataSource(null, emptyMap(), destinos = destinos, novaConexao = rede::conexao,
            dormir = { throw AssertionError("nao deve esperar retry") }) }
        abrirDois(nova(), 0L)
        agora = DestinosAddon.VALIDADE_MS
        abrirDois(nova(), 0L)
        assertEquals(2, rede.noAddon.get())
    }

    @Test fun semRedirecionamentoNadaEGuardado() {
        val destinos = DestinosAddon(agora = { 0L })
        destinos.lembrar("https://cdn.invalid/f", URL("https://cdn.invalid/f"))
        assertEquals(null, destinos.buscar("https://cdn.invalid/f"))
    }

    // Casa (2026-12-22): resuming an MKV: head, index at the end, head again (dropped by Media3), resume point.
    private fun abrirEm(volta: VoltaDoIndice?, pos: Long, esperas: MutableList<Long>, aberturas: AtomicInteger,
                        dormir: (Long) -> Unit = { esperas += it }) {
        val fonte = ParaleloDataSource(null, emptyMap(), novaConexao = { url ->
            aberturas.incrementAndGet()
            ConexaoFaixa(url, 913437072L)
        }, dormir = dormir, volta = volta)
        try {
            fonte.open(DataSpec.Builder().setUri(android.net.Uri.parse("https://example.invalid/video.mkv"))
                .setPosition(pos).setLength(C.LENGTH_UNSET.toLong()).build())
        } finally { fonte.close() }
    }

    @Test fun voltaDoIndiceEsperaUmaVezESoNaRetomada() {
        val esperas = ArrayList<Long>()
        val aberturas = AtomicInteger()
        val volta = VoltaDoIndice()
        for (p in longArrayOf(0L, 913371941L, 6243L, 723389634L, 6243L)) abrirEm(volta, p, esperas, aberturas)
        assertEquals("only the first return to the head waits", listOf(VoltaDoIndice.ESPERA_MS), esperas)
        assertEquals("without the jump the head is still asked for", 5, aberturas.get())

        esperas.clear()
        for (p in longArrayOf(0L, 913371941L, 6243L)) abrirEm(null, p, esperas, aberturas)
        assertTrue("playing from the start never waits", esperas.isEmpty())
    }

    @Test fun voltaDoIndiceInterrompidaNaoTocaNaRede() {
        val aberturas = AtomicInteger()
        val volta = VoltaDoIndice()
        abrirEm(volta, 0L, ArrayList(), aberturas)
        abrirEm(volta, 913371941L, ArrayList(), aberturas)
        val antes = aberturas.get()
        try {
            abrirEm(volta, 6243L, ArrayList(), aberturas) { throw InterruptedException() }
            throw AssertionError("the interrupted opening must not succeed")
        } catch (e: InterruptedIOException) { assertTrue(Thread.interrupted()) }
        assertEquals(antes, aberturas.get())
    }

    @Test fun pedacosComecamPequenosECrescem() {
        val mb = 1 shl 20
        val t = (0 until 14).map { ParaleloDataSource.tamanhoPedaco(it, 4 * mb, 4) / mb }
        assertEquals(List(8) { 1 } + List(4) { 2 } + List(2) { 4 }, t)
        assertEquals(mb / 2, ParaleloDataSource.tamanhoPedaco(0, mb / 2, 4))   // never bigger than asked
    }

    @Test fun janelaVaziaAbreSemConectar() {
        // 0-byte DataSpec: opens empty, with no invalid Range (pos-1) nor 416.
        val aberturas = AtomicInteger()
        val fonte = ParaleloDataSource(null, emptyMap(), novaConexao = { url ->
            aberturas.incrementAndGet()
            ConexaoFaixa(url, 24891962527L)
        }, dormir = { throw AssertionError("janela vazia nao deve esperar retry") })
        val len = fonte.open(DataSpec.Builder()
            .setUri(android.net.Uri.parse("https://example.invalid/video.mkv"))
            .setPosition(613230448L)
            .setLength(1L)
            .build().also { d ->
                // Media3's Builder refuses length=0, but the field is public: open() must open empty
                // instead of asking for the invalid Range (pos-1).
                val campo = DataSpec::class.java.getDeclaredField("length")
                campo.isAccessible = true
                campo.set(d, 0L)
            })
        assertEquals(0L, len)
        assertEquals(0, aberturas.get())
        assertEquals(C.RESULT_END_OF_INPUT.toLong(), fonte.read(ByteArray(2), 0, 2).toLong())
        fonte.close()
    }

    @Test fun aberturaInicialRepeteSemEsperarNaPrimeiraFalha() {
        val aberturas = AtomicInteger()
        val esperas = ArrayList<Long>()
        val fonte = ParaleloDataSource(null, emptyMap(),
            novaConexao = { url ->
                val tentativa = aberturas.incrementAndGet()
                if (tentativa == 1) object : ConexaoFalsa(url) {
                    override fun getResponseCode(): Int = throw IOException("sem rota")
                } else ConexaoFalsa(url)
            },
            dormir = { esperas += it })
        fonte.conectarComRetry(URL("https://example.invalid/video.mkv"), 0, 1023, 0L)
        fonte.close()
        assertEquals(2, aberturas.get())
        assertEquals(emptyList<Long>(), esperas)
    }

    @Test fun closeDesconectaAberturaEmVoo() {
        val entrou = CountDownLatch(1)
        val saiu = CountDownLatch(1)
        val conexao = object : ConexaoFalsa(URL("https://example.invalid/video.mkv")) {
            override fun getResponseCode(): Int {
                entrou.countDown()
                while (!desconectou.get()) Thread.sleep(5)
                throw IOException("desconectada")
            }
        }
        val aberturas = AtomicInteger()
        val fonte = ParaleloDataSource(null, emptyMap(),
            novaConexao = { aberturas.incrementAndGet(); conexao },
            dormir = { throw AssertionError("cancelamento nao deve repetir") })
        val erro = AtomicReference<IOException?>()
        val t = Thread {
            try { fonte.conectarComRetry(conexao.url, 0, 1023) }
            catch (e: IOException) { erro.set(e) }
            finally { saiu.countDown() }
        }
        t.start()
        assertTrue(entrou.await(2, TimeUnit.SECONDS))

        fonte.close()

        assertTrue(saiu.await(2, TimeUnit.SECONDS))
        assertTrue(conexao.desconectou.get())
        assertEquals(1, aberturas.get())
        assertTrue("close deve sair como InterruptedIOException, recebeu ${erro.get()}", erro.get() is InterruptedIOException)
        // O finally libera `saiu` imediatamente antes de Thread.run retornar.
        t.join(200)
        assertFalse(t.isAlive)
    }

    // Casa (2026-12-17): GitHub #11. A 429 waits for Retry-After without using up an attempt and brakes the host.
    @Test fun http429EsperaRetryAfterEFreiaOHost() {
        var relogio = 1_000L
        FreioHost.zerar()
        FreioHost.agora = { relogio }
        FreioHost.avisarNativo = {}
        try {
            val aberturas = AtomicInteger()
            val esperas = ArrayList<Long>()
            val fonte = ParaleloDataSource(null, emptyMap(),
                novaConexao = { url ->
                    if (aberturas.incrementAndGet() == 1) object : ConexaoFalsa(url) {
                        override fun getResponseCode(): Int = 429
                        override fun getHeaderField(name: String?): String? =
                            if (name == "Retry-After") "3" else null
                    } else ConexaoFalsa(url)
                },
                dormir = { esperas += it; relogio += it })
            val u = URL("https://cdn429.example.invalid/video.mkv")
            fonte.conectarComRetry(u, 0, 1023)
            fonte.close()

            assertEquals(2, aberturas.get())
            assertEquals(listOf(3000L), esperas)
            assertTrue(FreioHost.freado(u))
            relogio += FreioHost.MODO_UNICO_MS
            assertFalse(FreioHost.freado(u))
        } finally {
            FreioHost.zerar()
            FreioHost.agora = { android.os.SystemClock.elapsedRealtime() }
            FreioHost.avisarNativo = { ms -> NvPlayer.nativeFreioHost(ms) }
        }
    }

    // Casa (2026-12-29): B86. A server that accepts one continuous request and treats the 4 MB pieces as abuse.
    // The bytes follow a pattern, so a hole or a repeated piece shows up as a wrong byte.
    private class ServidorSemPedacos(private val total: Long, private val negar: (HttpURLConnection) -> Int) {
        val continuos = AtomicInteger()
        val negados = AtomicInteger()
        @Volatile var negarContinuo = false
        fun abrir(url: URL): HttpURLConnection = object : ConexaoFalsa(url) {
            private var ini = 0L
            private var fim = total - 1
            private var codigo = 0
            override fun setRequestProperty(key: String?, value: String?) {
                if (key != "Range" || value == null) return
                val f = value.removePrefix("bytes=")
                ini = f.substringBefore('-').toLong()
                fim = f.substringAfter('-').toLongOrNull()?.coerceAtMost(total - 1) ?: (total - 1)
            }
            override fun getResponseCode(): Int {
                if (codigo != 0) return codigo
                val pedaco = ini > 0 && fim - ini < ParaleloDataSource.PEDACO
                codigo = if (pedaco || (negarContinuo && ini > 0)) { negados.incrementAndGet(); negar(this) } else HTTP_PARTIAL
                if (codigo == HTTP_PARTIAL && ini > 0 && !pedaco) continuos.incrementAndGet()
                return codigo
            }
            override fun getContentLengthLong(): Long = fim - ini + 1
            override fun getHeaderField(name: String?): String? =
                if (name == "Content-Range") "bytes $ini-$fim/$total" else null
            override fun getInputStream(): InputStream = object : InputStream() {
                private var p = ini
                override fun read(): Int = if (p > fim) -1 else (valor(p++).toInt() and 0xff)
                override fun read(b: ByteArray, off: Int, len: Int): Int {
                    if (p > fim) return -1
                    val n = minOf(len.toLong(), fim - p + 1).toInt()
                    for (k in 0 until n) b[off + k] = valor(p + k)
                    p += n
                    return n
                }
            }
        }
        companion object { fun valor(p: Long): Byte = (p * 31 + (p shr 16)).toByte() }
    }

    private fun lerInteiro(servidor: ServidorSemPedacos, url: String, total: Long) {
        val fonte = ParaleloDataSource(null, emptyMap(), novaConexao = { servidor.abrir(it) }, dormir = {})
        try {
            assertEquals(total, fonte.open(DataSpec(android.net.Uri.parse(url))))
            val b = ByteArray(64 * 1024)
            var p = 0L
            while (true) {
                val n = fonte.read(b, 0, b.size)
                if (n == C.RESULT_END_OF_INPUT) break
                for (k in 0 until n) if (b[k] != ServidorSemPedacos.valor(p + k)) throw AssertionError("byte errado em ${p + k}")
                p += n
            }
            assertEquals(total, p)
        } finally { fonte.close() }
        assertEquals("conexoes contadas depois do close", 0, ParaleloDataSource.Estat.conexoes.get())
    }

    private fun comFreioDeTeste(corpo: () -> Unit) {
        FreioHost.zerar()
        FreioHost.agora = { 1_000L }
        FreioHost.avisarNativo = {}
        ParaleloDataSource.Estat.zerar()
        try { corpo() } finally {
            FreioHost.zerar()
            FreioHost.agora = { android.os.SystemClock.elapsedRealtime() }
            FreioHost.avisarNativo = { ms -> NvPlayer.nativeFreioHost(ms) }
        }
    }

    @Test fun pedacosRecusadosPassamAConexaoUnicaSemPararOFilme() = comFreioDeTeste {
        for (codigo in listOf(403, 503, 509)) {
            FreioHost.zerar()
            val total = 20L shl 20
            val s = ServidorSemPedacos(total) { codigo }
            val url = "https://um$codigo.example.invalid/filme.mkv"
            lerInteiro(s, url, total)
            assertTrue(s.negados.get() > 0)
            assertEquals(1, s.continuos.get())
            // A host that refused the pieces is not asked for them again at the next seek.
            assertTrue(FreioHost.freado(URL(url)))
        }
    }

    @Test fun conexoesExtrasDerrubadasPassamAConexaoUnica() = comFreioDeTeste {
        val total = 20L shl 20
        val s = ServidorSemPedacos(total) { throw java.net.SocketException("Connection reset") }
        lerInteiro(s, "https://queda.example.invalid/filme.mkv", total)
        assertEquals(1, s.continuos.get())
        // A dropped connection may be the Wi-Fi: the host keeps its parallel openings.
        assertFalse(FreioHost.freado(URL("https://queda.example.invalid/filme.mkv")))
    }

    @Test fun memoriaEsgotadaNosPedacosPassaAConexaoUnica() = comFreioDeTeste {
        val total = 20L shl 20
        val s = ServidorSemPedacos(total) { throw OutOfMemoryError("test") }
        lerInteiro(s, "https://memoria.example.invalid/filme.mkv", total)
        assertEquals(1, s.continuos.get())
    }

    @Test fun link404NoMeioNaoTentaConexaoUnica() = comFreioDeTeste {
        val total = 20L shl 20
        val s = ServidorSemPedacos(total) { 404 }
        try {
            lerInteiro(s, "https://sumiu.example.invalid/filme.mkv", total)
            throw AssertionError("devia falhar")
        } catch (e: FalhaDownloadParalelo) { assertEquals(404, (e.cause as RespostaHttp).status) }
        assertEquals(0, s.continuos.get())
    }

    // Casa (2026-12-29): B86, HDHub's storage. One request per opening (no probe plus reopening), no pieces, and a short
    // pause after its 429 although it asks for 5 s.
    @Test fun armazemR2UmPedidoPorAberturaEPausaCurta() = comFreioDeTeste {
        val total = 40L * 1024 * 1024
        val url = "https://conta.r2.cloudflarestorage.com/filme.mkv"
        val faixas = java.util.Collections.synchronizedList(ArrayList<String>())
        val esperas = java.util.Collections.synchronizedList(ArrayList<Long>())
        val s = ServidorSemPedacos(total) { throw AssertionError("pedaco pedido") }
        val fonte = ParaleloDataSource(null, emptyMap(), novaConexao = { u ->
            val c = s.abrir(u)
            val negar = faixas.isEmpty()
            object : ConexaoFalsa(u) {
                override fun setRequestProperty(key: String?, value: String?) {
                    if (key == "Range") faixas += value!!
                    c.setRequestProperty(key, value)
                }
                override fun getResponseCode(): Int = if (negar) 429 else c.responseCode
                override fun getHeaderField(name: String?): String? =
                    if (negar) (if (name == "Retry-After") "5" else null) else c.getHeaderField(name)
                override fun getInputStream(): InputStream = c.inputStream
            }
        }, dormir = { esperas += it })
        try {
            assertEquals(total - 7, fonte.open(DataSpec(android.net.Uri.parse(url), 7, C.LENGTH_UNSET.toLong())))
            val b = ByteArray(64 * 1024)
            var p = 7L
            while (true) {
                val n = fonte.read(b, 0, b.size)
                if (n < 0) break
                for (k in 0 until n) if (b[k] != ServidorSemPedacos.valor(p + k)) throw AssertionError("byte errado em ${p + k}")
                p += n
            }
            assertEquals(total, p)
        } finally { fonte.close() }
        assertEquals(listOf("bytes=7-", "bytes=7-"), faixas.toList())
        assertEquals(1, esperas.size)
        assertTrue("pausa ${esperas[0]}", esperas[0] in 1..2000)
    }

    // The first 429 of another host: the request that follows is already the whole window, not a probe to reopen.
    @Test fun depoisDo429OPedidoSeguinteJaEOArquivoInteiro() = comFreioDeTeste {
        val faixas = java.util.Collections.synchronizedList(ArrayList<String>())
        val s = ServidorSemPedacos(40L * 1024 * 1024) { 503 }
        val fonte = ParaleloDataSource(null, emptyMap(), novaConexao = { u ->
            val c = s.abrir(u)
            val negar = faixas.isEmpty()
            object : ConexaoFalsa(u) {
                override fun setRequestProperty(key: String?, value: String?) {
                    if (key == "Range") faixas += value!!
                    c.setRequestProperty(key, value)
                }
                override fun getResponseCode(): Int = if (negar) 429 else c.responseCode
                override fun getHeaderField(name: String?): String? = if (negar) null else c.getHeaderField(name)
                override fun getInputStream(): InputStream = c.inputStream
            }
        }, dormir = {})
        try {
            fonte.open(DataSpec(android.net.Uri.parse("https://ocupado.example.invalid/f.mkv"), 0, C.LENGTH_UNSET.toLong()))
            assertTrue(fonte.read(ByteArray(1024), 0, 1024) > 0)
        } finally { fonte.close() }
        assertEquals(listOf("bytes=0-1048575", "bytes=0-"), faixas.toList())
    }

    // A drop after pieces already came is the network: the error goes up and the core reopens in parallel.
    @Test fun quedaDepoisDePedacosServidosNaoPrendeNumaConexao() = comFreioDeTeste {
        val total = 40L * 1024 * 1024
        val s = ServidorSemPedacos(total) { throw java.net.SocketException("Connection reset") }
        val bom = ServidorSemPedacos(total) { HttpURLConnection.HTTP_PARTIAL }
        val abertas = AtomicInteger()
        val fonte = ParaleloDataSource(null, emptyMap(),
            novaConexao = { if (abertas.incrementAndGet() <= 5) bom.abrir(it) else s.abrir(it) }, dormir = {})
        try {
            fonte.open(DataSpec(android.net.Uri.parse("https://cai.example.invalid/f.mkv")))
            val b = ByteArray(64 * 1024)
            try { while (fonte.read(b, 0, b.size) >= 0) {}; throw AssertionError("devia falhar") } catch (_: IOException) {}
        } finally { fonte.close() }
        assertEquals(0, s.continuos.get())
    }

    // A server that cuts every answer short must not end the film early as if it were complete.
    @Test fun respostaCurtaNaConexaoUnicaNaoTerminaOFilme() = comFreioDeTeste {
        val total = 40L * 1024 * 1024
        val s = ServidorSemPedacos(total) { 403 }
        val fonte = ParaleloDataSource(null, emptyMap(), novaConexao = { u ->
            val c = s.abrir(u)
            object : ConexaoFalsa(u) {
                override fun setRequestProperty(key: String?, value: String?) {
                    val ini = value?.removePrefix("bytes=")?.substringBefore('-')?.toLongOrNull() ?: 0L
                    val fimPedido = value?.substringAfter('-')?.toLongOrNull() ?: (total - 1)
                    // Only the long answer is cut: first byte asked + 5 MB.
                    c.setRequestProperty(key, if (key == "Range" && ini > 0 && fimPedido - ini > 5_000_000) "bytes=$ini-${ini + 5_000_000}" else value)
                }
                override fun getResponseCode(): Int = c.responseCode
                override fun getHeaderField(name: String?): String? = c.getHeaderField(name)
                override fun getInputStream(): InputStream = c.inputStream
            }
        }, dormir = {})
        try {
            fonte.open(DataSpec(android.net.Uri.parse("https://corta.example.invalid/f.mkv")))
            val b = ByteArray(64 * 1024)
            try { while (fonte.read(b, 0, b.size) >= 0) {}; throw AssertionError("acabou antes do fim") } catch (_: IOException) {}
        } finally { fonte.close() }
    }

    @Test fun recusadaTambemNaConexaoUnicaDevolveOErroOriginal() = comFreioDeTeste {
        val total = 20L shl 20
        val s = ServidorSemPedacos(total) { 403 }.also { it.negarContinuo = true }
        val url = "https://vencido.example.invalid/filme.mkv"
        try {
            lerInteiro(s, url, total)
            throw AssertionError("devia falhar")
        } catch (e: FalhaDownloadParalelo) { assertEquals(403, (e.cause as RespostaHttp).status) }
        assertFalse(FreioHost.freado(URL(url)))
    }

    private fun lerConferindo(fonte: ParaleloDataSource, de: Long, ate: Long) {
        val b = ByteArray(64 * 1024)
        var p = de
        while (p < ate) {
            val n = fonte.read(b, 0, minOf(b.size.toLong(), ate - p).toInt())
            if (n < 0) throw AssertionError("fim em $p")
            for (k in 0 until n) if (b[k] != ServidorSemPedacos.valor(p + k)) throw AssertionError("byte errado em ${p + k}")
            p += n
        }
    }

    // Casa (2026-12-29): Reddit, oyeskd. A film opened while the host was braked goes back to the pool when the brake
    // ends, with no hole and no repeated byte, and not before.
    @Test fun depoisDoFreioOFilmeAbertoVoltaAoParalelo() = comFreioDeTeste {
        var relogio = 1_000L
        FreioHost.agora = { relogio }
        val total = 100L shl 20
        val url = "https://freio.example.invalid/filme.mkv"
        FreioHost.registrar(URL(url), "2")
        val abertas = AtomicInteger()
        val s = ServidorSemPedacos(total) { HttpURLConnection.HTTP_PARTIAL }
        val fonte = ParaleloDataSource(null, emptyMap(), novaConexao = { abertas.incrementAndGet(); s.abrir(it) }, dormir = {})
        try {
            assertEquals(total, fonte.open(DataSpec(android.net.Uri.parse(url))))
            lerConferindo(fonte, 0, 30L shl 20)
            assertEquals(1, abertas.get())
            relogio += FreioHost.MODO_UNICO_MS
            lerConferindo(fonte, 30L shl 20, total)
            assertTrue("conexoes ${abertas.get()}", abertas.get() > 5)
            assertEquals(C.RESULT_END_OF_INPUT, fonte.read(ByteArray(10), 0, 10))
        } finally { fonte.close() }
        assertEquals(0, ParaleloDataSource.Estat.conexoes.get())
    }

    // Casa (2026-12-29): the disk slots are for what memory cannot hold. A reader as fast as the link never needs them;
    // queueing used to hand them out from the ninth piece on. The bytes stay right either way, and every slot comes back.
    @Test fun discoSoQuandoAMemoriaEncheu() = comFreioDeTeste {
        val pasta = java.nio.file.Files.createTempDirectory("reserva").toFile()
        ReservaNativa.alocar = { java.nio.ByteBuffer.allocate(it) }
        ReservaNativa.liberarMem = {}
        ReservaNativa.pastaDisco = pasta
        fun gravado() = pasta.listFiles()!!.sumOf { it.length() }
        fun fonte(s: ServidorSemPedacos) = ParaleloDataSource(null, emptyMap(), novaConexao = { u ->
            val c = s.abrir(u)
            Thread.sleep(2)
            c
        }, dormir = {}, reserva = true)
        val total = 400L shl 20
        try {
            for (soPesado in listOf(true, false)) {
                assertTrue(ReservaNativa.obter(8, 20, soPesado))
                val f = fonte(ServidorSemPedacos(total) { HttpURLConnection.HTTP_PARTIAL })
                f.open(DataSpec(android.net.Uri.parse("https://disco.example.invalid/f.mkv")))
                lerConferindo(f, 0, 2L shl 20)
                // The reader stops: what is ahead fills the slots this file may use.
                Thread.sleep(1500)
                if (soPesado) assertEquals("arquivo leve gravou no disco", 0L, gravado())
                else assertTrue("disco ${gravado()}", gravado() >= 60L shl 20)
                lerConferindo(f, 2L shl 20, total)
                f.close()
                Thread.sleep(200)
                assertEquals(28, ReservaNativa.livresAgora())
                ReservaNativa.devolver()
                ReservaNativa.esperarFaxina()
            }
        } finally { ReservaNativa.pastaDisco = null; pasta.deleteRecursively() }
    }
}
