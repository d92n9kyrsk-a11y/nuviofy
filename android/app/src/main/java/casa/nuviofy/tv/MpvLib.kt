package casa.nuviofy.tv

import android.content.Context
import android.util.Log
import android.view.Surface

// Casa (2026-12-22): R15, one mpv core. The native half is src/mpv_android.c, which says why the library's own Java
// class is not used. Every call belongs to one thread (MpvPlayer's `fio`); `ouvinte` is called on the event thread,
// which destroy() waits for: it must never block.
internal class MpvLib private constructor(private val ouvinte: Ouvinte) {
    interface Ouvinte {
        fun event(eventId: Int)
        fun eventEndFile(reason: Int, error: Int)
        fun eventProperty(property: String, value: Double)
        fun eventProperty(property: String, value: Long)
        fun eventProperty(property: String, value: Boolean)
        fun eventProperty(property: String, value: String)
        fun eventProperty(property: String)   // became unavailable
    }

    companion object {
        private const val EV_FIM_ARQUIVO = 7

        /** Throws when the library cannot be loaded on this box (UnsatisfiedLinkError included). */
        @Synchronized fun create(app: Context, ouvinte: Ouvinte): MpvLib {
            System.loadLibrary("mpv")
            val m = MpvLib(ouvinte)
            if (!m.nativeCarregar(app)) throw IllegalStateException("load")
            m.h = m.nativeCriar()
            if (m.h == 0L) throw IllegalStateException("create")
            return m
        }
    }

    private var h = 0L
    private var laco: Thread? = null

    fun init() {
        val r = nativeIniciar(h)
        if (r < 0) throw IllegalStateException("init $r")
        laco = Thread({ try { nativeLaco(h) } catch (e: Throwable) { Log.w("NvPlayer", "[mpv] events: $e") } }, "nv-mpv-ev")
            .also { it.start() }
    }

    /** Waits for the event thread and for mpv to give everything back. */
    fun destroy() {
        if (h == 0L) return
        laco?.let { nativeAcordar(h); it.join() }
        laco = null
        nativeDestruir(h)
        h = 0L
    }

    fun setOptionString(nome: String, valor: String) = nativePor(h, true, nome.toByteArray(), valor.toByteArray())
    fun setPropertyString(nome: String, valor: String) {
        val r = nativePor(h, false, nome.toByteArray(), valor.toByteArray())
        if (r < 0) Log.w("NvPlayer", "[mpv] property $nome refused ($r)")
    }
    fun setPropertyInt(nome: String, valor: Int) = setPropertyString(nome, valor.toString())
    fun setPropertyDouble(nome: String, valor: Double) = setPropertyString(nome, valor.toString())
    fun setPropertyBoolean(nome: String, valor: Boolean) = setPropertyString(nome, if (valor) "yes" else "no")

    // A file's own text may not be UTF-8: String() puts a replacement character where it is not.
    fun getPropertyString(nome: String): String? = nativeLer(h, nome.toByteArray())?.let { String(it, Charsets.UTF_8) }
    fun getPropertyInt(nome: String): Int? = getPropertyString(nome)?.toIntOrNull()
    fun getPropertyDouble(nome: String): Double? = getPropertyString(nome)?.toDoubleOrNull()
    fun getPropertyBoolean(nome: String): Boolean? = getPropertyString(nome)?.let { it == "yes" }

    fun observeProperty(nome: String, formato: Int) { nativeObservar(h, nome.toByteArray(), formato) }
    fun command(partes: Array<String>) {
        val r = nativeComando(h, Array(partes.size) { partes[it].toByteArray() })
        if (r < 0) Log.w("NvPlayer", "[mpv] ${partes[0]} refused ($r)")   // never the arguments: they hold the address
    }
    fun attachSurface(s: Surface) { if (nativeSuperficie(h, s) < 0) throw IllegalStateException("surface") }
    fun detachSurface() { nativeSuperficie(h, null) }

    // Called by nativeLaco, by name.
    @Suppress("unused") private fun aoEvento(id: Int, motivo: Int, erro: Int) {
        if (id == EV_FIM_ARQUIVO) ouvinte.eventEndFile(motivo, erro) else ouvinte.event(id)
    }
    @Suppress("unused") private fun aoNumero(nome: String, v: Double) = ouvinte.eventProperty(nome, v)
    @Suppress("unused") private fun aoInteiro(nome: String, v: Long) = ouvinte.eventProperty(nome, v)
    @Suppress("unused") private fun aoLiga(nome: String, v: Boolean) = ouvinte.eventProperty(nome, v)
    @Suppress("unused") private fun aoTexto(nome: String, v: ByteArray?) =
        if (v == null) ouvinte.eventProperty(nome) else ouvinte.eventProperty(nome, String(v, Charsets.UTF_8))

    private external fun nativeCarregar(app: Context): Boolean
    private external fun nativeCriar(): Long
    private external fun nativeIniciar(h: Long): Int
    private external fun nativeDestruir(h: Long)
    private external fun nativeAcordar(h: Long)
    private external fun nativePor(h: Long, opcao: Boolean, nome: ByteArray, valor: ByteArray): Int
    private external fun nativeLer(h: Long, nome: ByteArray): ByteArray?
    private external fun nativeObservar(h: Long, nome: ByteArray, formato: Int): Int
    private external fun nativeComando(h: Long, partes: Array<ByteArray>): Int
    private external fun nativeSuperficie(h: Long, s: Surface?): Int
    private external fun nativeLaco(h: Long)
}
