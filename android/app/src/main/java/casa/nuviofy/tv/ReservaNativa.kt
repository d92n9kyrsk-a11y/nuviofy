package casa.nuviofy.tv

import android.util.Log
import java.nio.ByteBuffer

// Casa (2026-12-18): B16, Reddit (Mi Box 3, 2 GB, Real-Debrid): a 70 GB remux rebuffered several times in
// 5 minutes. On a 2 GB box the whole read-ahead lived in the Java heap: ExoPlayer's buffer (at most 80 MB, about
// 9 s of a 70 Mbps remux) plus the 12 pieces in flight of ParaleloDataSource. A Wi-Fi dip longer than that
// emptied it. NuvioTV gets 175-200 MB with a forked Media3 whose allocator lives outside the heap; we keep stock
// Media3 and move OUR read-ahead out instead: fixed 4 MB slots allocated with malloc (JNI) in native memory,
// which the Java heap limit does not count. On Android ByteBuffer.allocateDirect is a non-movable Java array,
// still inside the heap, so it would not help.
//
// Why memory and not disk: a 70 GB film streamed through a disk ring writes 70 GB to the 8 GB eMMC of a Mi Box,
// every film, and a full disk would stall playback.
// Casa (2026-12-25): no longer true, see vagasDisco: the seek cache (CacheMidia) already writes every byte played, and
// the RAM is what ran out. Disk slots now come after the memory ones.
//
// Process-wide, with a reference count: each eligible player session holds one reference, and the slots are
// freed when the last one goes. Every access to native memory happens under one lock and checks that the slot
// still belongs to the caller (epoch of the allocation + generation of the slot): a download thread that outlives
// its DataSource (HttpURLConnection reads are not always interruptible) can never write into freed memory or into
// a slot already handed to the next piece.
internal object ReservaNativa {
    private const val TAG = "nuvio-reserva"
    const val VAGA = ParaleloDataSource.PEDACO

    // Casa (2026-12-22): Reddit, "Buffer size" up to 1 GB. ExoPlayer's own buffer lives in the Java heap and stops at
    // heap/3, so everything above that was silently lost. What the chosen size leaves out goes to native slots, when
    // the box has room: 384 MB stay free after both buffers, never more than a third of the RAM. The ceiling is the
    // 36 slots already measured on a low-RAM box, and 512 MB in a 32-bit process, whose address space is shared with
    // the heap, the decoders and the textures. 0 = the heap buffer is all there is.
    fun vagasDoPreset(preset: Long, noHeap: Long, livre: Long, total: Long, poucaRam: Boolean, bits64: Boolean): Int {
        if (preset <= noHeap) return 0
        val teto = if (poucaRam) 36L else if (bits64) 256L else 128L
        val cabe = minOf(livre - noHeap - (384L shl 20), total / 3)
        val n = minOf((preset - noHeap) / VAGA, cabe / VAGA, teto)
        return if (n >= 8) n.toInt() else 0
    }

    // Casa (2026-12-22): B16 with "Buffer size" = Auto on a low-RAM box: up to 36 slots (144 MB) with 384 MB left free;
    // below 8 slots (32 MB) the heap path is just as good.
    fun vagasAuto(livre: Long): Int {
        val n = ((livre - (384L shl 20)) / VAGA).coerceIn(0L, 36L).toInt()
        return if (n >= 8) n else 0
    }

    // Casa (2026-12-25): Interstellar on the Mi Box (2 GB): 3 stalls in 3 minutes on a 66 Mbps remux with 48 MB of
    // heap buffer and 88 MB of slots (about 16 s of film), while TorBox swung between 19 and 127 Mbps. With a 4K film
    // playing the box had only ~230 MB of RAM available, so more memory slots would invite the low-memory killer.
    // The disk has room (16 GB free) and the 256 MB seek cache already writes every byte played, so the eMMC argument
    // above no longer holds. Disk slots come after the memory ones (tomar hands out memory first): together they reach
    // [alvo] (512 MB on Auto, about a minute of a 66 Mbps remux), leaving 2 GB of disk free. Below 8 slots: none.
    fun vagasDisco(alvo: Long, nativas: Int, livreDisco: Long): Int {
        val n = minOf(alvo / VAGA - nativas, (livreDisco - (2L shl 30)) / VAGA, 192L)
        return if (n >= 8) n.toInt() else 0
    }

    const val ALVO_AUTO = 512L shl 20

    // Set once by NvPlayer: where the disk slots live (the app's cache folder). null = memory slots only.
    @Volatile var pastaDisco: java.io.File? = null

    class Vaga internal constructor(val indice: Int, val epoca: Int, val geracao: Int)

    private val trava = Any()
    private var vagas: Array<ByteBuffer>? = null
    private var geracoes = IntArray(0)
    private val livres = ArrayDeque<Int>()
    // Casa (2026-12-25): disk slots get the indices after the memory ones and live in one file, slot i at
    // (i - vagas.size) * VAGA. Their own free list, so tomar can always hand out memory first.
    private val livresDisco = ArrayDeque<Int>()
    private var nDisco = 0
    private var arquivo: java.io.RandomAccessFile? = null
    private var caminho: java.io.File? = null
    private var discoFalhou = false
    // Casa (2026-12-25): disk I/O runs under its own lock, never under `trava`, so a slow eMMC write does not hold up
    // the reader, tomar or soltar on memory slots. Order is always travaDisco, then trava. A stale download thread may
    // still write one chunk into a disk slot that was given back meanwhile: harmless, because the slot's next owner
    // writes the whole piece after it (its writes queue behind this lock) and nobody reads a piece before it is complete.
    private val travaDisco = Any()
    private var ativa = false
    private var epoca = 0
    private var usuarios = 0

    // Injectable for the JVM tests; production uses malloc/free in src/video_android.c.
    @Volatile var alocar: (Int) -> ByteBuffer? = { NvPlayer.nativeReservaAlocar(it) }
    @Volatile var liberarMem: (ByteBuffer) -> Unit = { NvPlayer.nativeReservaLiberar(it) }

    /** Takes one reference. Allocates up to [quantas] memory slots and [disco] disk slots on the first one; false =
     *  nothing could be allocated. */
    fun obter(quantas: Int, disco: Int = 0, soPesado: Boolean = false): Boolean { synchronized(trava) {
        if (!ativa) {
            discoSoPesado = soPesado
            // Casa (2026-12-25): a file left by a killed process (up to 512 MB) goes away on the next opening.
            // The name carries this process's tag, so the clean-up can never meet a file opened after it.
            pastaDisco?.let { p -> faxina.execute {
                try {
                    p.listFiles { f -> f.name.startsWith(ARQUIVO) && !f.name.startsWith(ARQUIVO + boot) }?.forEach { it.delete() }
                } catch (_: Exception) {}
            } }
            val lista = ArrayList<ByteBuffer>(quantas)
            try {
                while (lista.size < quantas) lista.add(alocar(VAGA) ?: break)
            } catch (e: Throwable) {   // UnsatisfiedLinkError on an old core, OutOfMemoryError from NewDirectByteBuffer
                Log.w(TAG, "alocacao falhou depois de ${lista.size} vagas: $e")
            }
            // Fewer than 8 slots (32 MB) is no better than the heap path: give them back.
            if (lista.size < 8) {
                for (b in lista) try { liberarMem(b) } catch (_: Throwable) {}
                lista.clear()
            }
            val d = if (disco >= 8) abrirDisco(disco) else 0
            if (lista.isEmpty() && d == 0) {
                Log.w(TAG, "sem reserva nativa; leitura adiante no heap")
                return false
            }
            vagas = lista.toTypedArray()
            nDisco = d
            discoFalhou = false
            geracoes = IntArray(lista.size + d)
            livres.clear(); livresDisco.clear()
            for (i in lista.indices) livres.addLast(i)
            for (i in 0 until d) livresDisco.addLast(lista.size + i)
            ativa = true
            epoca++
            Log.i(TAG, "reserva nativa: ${lista.size} vagas de ${VAGA shr 20} MB (${(lista.size.toLong() * VAGA) shr 20} MB)" +
                if (d > 0) " + disco ${(d.toLong() * VAGA) shr 20} MB" else "")
        }
        usuarios++
        return true
    } }

    // Casa (2026-12-25): one file for all disk slots. Not preallocated: only what the read-ahead really reaches is
    // written. 0 = no disk slots.
    private const val ARQUIVO = "leitura-adiante"
    private val boot = "-" + java.lang.Long.toString(System.currentTimeMillis(), 36) + "-"
    private var nArquivos = 0

    // Casa (2026-12-29): Reddit, Ninodu59 (Android 11, 3 GB): Back on a heavy film answered seconds later. The last
    // reference is given back on the main thread BEFORE the player is told to stop, and closing and deleting up to
    // 512 MB there made the stop, and the keys, wait for the flash. The file now goes away on its own thread; the
    // slots are invalid at once, as before, and the native memory is still freed at once for the next film.
    private val faxina: java.util.concurrent.ExecutorService by lazy {
        java.util.concurrent.Executors.newSingleThreadExecutor { r -> Thread(r, "nv-reserva-faxina").apply { isDaemon = true } }
    }
    private val apagando = java.util.concurrent.atomic.AtomicLong()

    /** Bytes of closed files still being deleted: the next opening may count them as free. */
    fun discoAApagar(): Long = apagando.get()

    /** For the tests: waits until the files already given back are gone. */
    internal fun esperarFaxina() { faxina.submit {}.get() }

    private fun abrirDisco(n: Int): Int {
        val pasta = pastaDisco ?: return 0
        return try {
            val f = java.io.File(pasta, "$ARQUIVO$boot${nArquivos++}.bin")
            arquivo = java.io.RandomAccessFile(f, "rw")
            caminho = f
            n
        } catch (e: Exception) {
            Log.w(TAG, "disco da reserva indisponivel: $e")
            fecharDisco()
            0
        }
    }

    // Casa (2026-12-25): lets go of the disk file (under `trava`); the closing and the deletion run on `faxina`. An I/O
    // still running under travaDisco ends on the old file, which nobody reads again, or fails with a closed channel and
    // reports false, like a slot taken back. nDisco stays: the indices keep their meaning.
    private fun fecharDisco() {
        val a = arquivo; val c = caminho
        arquivo = null
        caminho = null
        livresDisco.clear()
        if (a == null && c == null) return
        val n = try { c?.length() ?: 0L } catch (_: Exception) { 0L }
        apagando.addAndGet(n)
        faxina.execute {
            try { a?.close() } catch (_: Exception) {}
            try { c?.delete() } catch (_: Exception) {}
            apagando.addAndGet(-n)
        }
    }

    /** Gives one reference back; the last one frees the native memory; the disk file is deleted in the background. */
    fun devolver() { synchronized(trava) {
        if (usuarios <= 0) return
        if (--usuarios > 0) return
        if (!ativa) return
        val v = vagas
        vagas = null
        ativa = false
        livres.clear()
        fecharDisco()
        nDisco = 0
        epoca++   // every Vaga handed out so far is now stale
        if (v != null) for (b in v) try { liberarMem(b) } catch (_: Throwable) {}
        Log.i(TAG, "reserva nativa liberada")
    } }

    fun capacidade(): Int = synchronized(trava) { if (ativa) (vagas?.size ?: 0) + capDisco() else 0 }
    internal fun capacidadeDisco(): Int = synchronized(trava) { if (ativa) capDisco() else 0 }
    private fun capDisco() = if (discoFalhou) 0 else nDisco
    internal fun livresAgora(): Int = synchronized(trava) { livres.size + livresDisco.size }

    // Casa (2026-12-29): disk slots are for heavy films only. A file under this size holds many seconds in the memory
    // slots, yet its first minute also wrote up to 512 MB to the flash at full link speed. Only with "Buffer size" on
    // Auto: a size chosen by hand is honoured for every file.
    const val ARQUIVO_PESADO = 8L shl 30

    private var discoSoPesado = false

    fun discoServe(total: Long): Boolean = synchronized(trava) { !discoSoPesado || total >= ARQUIVO_PESADO }

    /** Slots a file of [total] bytes may use. */
    fun capacidadePara(total: Long): Int = synchronized(trava) {
        if (!ativa) 0 else (vagas?.size ?: 0) + if (discoServe(total)) capDisco() else 0
    }

    fun tomar(disco: Boolean = true): Vaga? { synchronized(trava) {
        if (!ativa) return null
        val i = livres.removeFirstOrNull() ?: (if (disco) livresDisco.removeFirstOrNull() else null) ?: return null
        return Vaga(i, epoca, geracoes[i])
    } }

    fun soltar(v: Vaga) { synchronized(trava) {
        if (!valida(v)) return
        geracoes[v.indice]++
        if (v.indice < vagas!!.size) livres.addLast(v.indice) else livresDisco.addLast(v.indice)
    } }

    private fun valida(v: Vaga): Boolean = ativa && v.epoca == epoca && v.indice < geracoes.size && geracoes[v.indice] == v.geracao

    // Casa (2026-12-25): a disk error (full disk, I/O) closes and deletes the file, stops handing out disk slots and
    // answers false, like a slot taken back: ParaleloDataSource cancels that read, and Media3's Loader reopens from the
    // same byte after its retry delay (a short stall, about a second), now with memory slots only.
    private fun noDisco(v: Vaga, off: Int, io: (java.nio.channels.FileChannel, Long) -> Unit): Boolean {
        synchronized(travaDisco) {
            val ch: java.nio.channels.FileChannel
            val p: Long
            synchronized(trava) {
                if (!valida(v) || discoFalhou) return false
                ch = arquivo?.channel ?: return false
                p = (v.indice - vagas!!.size).toLong() * VAGA + off
            }
            return try {
                io(ch, p)
                true
            } catch (e: java.io.IOException) {
                synchronized(trava) {
                    // Closed by devolver (or a new epoch): not a disk failure, just a slot taken back.
                    if (valida(v) && !discoFalhou) {
                        Log.w(TAG, "disco da reserva falhou: $e; so memoria daqui em diante")
                        discoFalhou = true
                        fecharDisco()
                        geracoes.fill(Int.MIN_VALUE, vagas!!.size)   // disk slots out there are stale now
                    }
                }
                false
            }
        }
    }

    /** Copies src[srcOff, srcOff+n) to the slot at [off]. False = the slot is no longer the caller's. */
    fun escrever(v: Vaga, off: Int, src: ByteArray, srcOff: Int, n: Int): Boolean {
        synchronized(trava) {
            if (!valida(v) || off < 0 || n < 0 || off + n > VAGA) return false
            val mem = vagas!!
            if (v.indice < mem.size) {
                val b = mem[v.indice]
                b.position(off)
                b.put(src, srcOff, n)
                return true
            }
        }
        return noDisco(v, off) { ch, p ->
            val bb = ByteBuffer.wrap(src, srcOff, n)
            var q = p
            while (bb.hasRemaining()) q += ch.write(bb, q)
        }
    }

    /** Copies n bytes of the slot from [off] into dst. False = the slot is no longer the caller's. */
    fun ler(v: Vaga, off: Int, dst: ByteArray, dstOff: Int, n: Int): Boolean {
        synchronized(trava) {
            if (!valida(v) || off < 0 || n < 0 || off + n > VAGA) return false
            val mem = vagas!!
            if (v.indice < mem.size) {
                val b = mem[v.indice]
                b.position(off)
                b.get(dst, dstOff, n)
                return true
            }
        }
        return noDisco(v, off) { ch, p ->
            val bb = ByteBuffer.wrap(dst, dstOff, n)
            var q = p
            while (bb.hasRemaining()) {
                val k = ch.read(bb, q)
                if (k < 0) throw java.io.EOFException("vaga de disco curta")
                q += k
            }
        }
    }
}
