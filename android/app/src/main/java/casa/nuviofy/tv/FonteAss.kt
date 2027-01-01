package casa.nuviofy.tv

import java.nio.ByteBuffer

// Casa (2026-12-29): puts the subtitle font the person chose in an ASS/SSA track (Reddit, 7ax4: it stayed on Android's
// default). ass-kt gives no way to set libass's default font nor to override a style, so the names are changed in the
// text libass reads: only the ones whose font the file does not bring along, which are exactly the ones that fell on
// the system font. Signs and dialogue with their own attached font stay as the author made them.
// Pure functions, no Android: tests/fonte_ass.sh runs them without building the app.
internal object FonteAss {
    // The names libass can find a font by (family, full, PostScript), lower case. Empty: not a font we can read (WOFF).
    fun nomes(b: ByteArray): Set<String> {
        val saida = HashSet<String>()
        try {
            val d = ByteBuffer.wrap(b)
            if (d.getInt(0) == TTCF) for (i in 0 until d.getInt(8).coerceIn(0, 64)) daFace(d, d.getInt(12 + 4 * i), saida)
            else daFace(d, 0, saida)
        } catch (e: RuntimeException) { /* truncated or broken: keep what was read */ }
        return saida
    }

    private fun daFace(d: ByteBuffer, inicio: Int, saida: HashSet<String>) {
        for (i in 0 until u16(d, inicio + 4)) {
            val t = inicio + 12 + 16 * i
            if (d.getInt(t) != NAME) continue
            val tab = d.getInt(t + 8)
            val textos = tab + u16(d, tab + 4)
            val mac = HashSet<String>()
            var windows = false
            for (j in 0 until u16(d, tab + 2)) {
                val r = tab + 6 + 12 * j
                val plataforma = u16(d, r)
                if (u16(d, r + 6) !in IDS) continue
                val s = ByteArray(u16(d, r + 8))
                for (k in s.indices) s[k] = d.get(textos + u16(d, r + 10) + k)
                if (plataforma == 1) mac.add(chave(String(s, Charsets.ISO_8859_1)))
                else { saida.add(chave(String(s, Charsets.UTF_16BE))); windows = true }
            }
            // Same as FreeType: the Mac names count only in a font without the others.
            if (!windows) saida.addAll(mac)
            return
        }
    }

    // The track header: the Fontname column of the Style lines, wherever its Format line puts it.
    fun cabecalho(b: ByteArray, fonte: String, doArquivo: Set<String>): ByteArray {
        var coluna = 1
        var estilos = false
        var mudou = false
        // Latin-1 keeps every byte as it is, whatever the encoding of the rest.
        val linhas = String(b, Charsets.ISO_8859_1).split("\n").map { l ->
            val t = l.trimStart()
            when {
                t.startsWith("[") -> { estilos = t.contains("styles", true); l }
                estilos && t.startsWith("Format:", true) -> {
                    val i = t.substring(7).split(",").indexOfFirst { it.trim().equals("Fontname", true) }
                    if (i >= 0) coluna = i
                    l
                }
                estilos && t.startsWith("Style:", true) -> {
                    val p = l.indexOf(':') + 1
                    val campos = l.substring(p).split(",").toMutableList()
                    if (coluna < campos.size && troca(campos[coluna], doArquivo, fonte)) {
                        campos[coluna] = comArroba(campos[coluna], fonte)
                        mudou = true
                        l.substring(0, p) + campos.joinToString(",")
                    } else l
                }
                else -> l
            }
        }
        return if (mudou) linhas.joinToString("\n").toByteArray(Charsets.ISO_8859_1) else b
    }

    // One event: the \fn tags. An empty \fn goes back to the font of the style, already changed above.
    fun evento(b: ByteArray, fonte: String, doArquivo: Set<String>): ByteArray {
        val s = String(b, Charsets.ISO_8859_1)
        if (!s.contains("\\fn")) return b
        val novo = FN.replace(s) { m ->
            val n = m.groupValues[1]
            if (troca(n, doArquivo, fonte)) "\\fn" + comArroba(n, fonte) else m.value
        }
        return if (novo == s) b else novo.toByteArray(Charsets.ISO_8859_1)
    }

    private fun troca(nome: String, doArquivo: Set<String>, fonte: String): Boolean {
        val n = chave(String(nome.toByteArray(Charsets.ISO_8859_1), Charsets.UTF_8))
        // The chosen font wins even over fonts the file brings along: Arabic
        // ASS usually attaches its own font, and exempting it meant the
        // person's Cairo/Plex choice never showed. Only called with a choice.
        return n.isNotEmpty() && n != "0" && n != chave(fonte)
    }

    // "@Name" is the same font for vertical text.
    private fun comArroba(antes: String, fonte: String) =
        (if (antes.trim().startsWith("@")) "@" else "") + String(fonte.toByteArray(), Charsets.ISO_8859_1)

    fun chave(nome: String) = nome.trim().removePrefix("@").trim().lowercase()

    private fun u16(d: ByteBuffer, p: Int) = d.getShort(p).toInt() and 0xffff
    private const val TTCF = 0x74746366
    private const val NAME = 0x6e616d65
    private val IDS = setOf(1, 4, 6)
    private val FN = Regex("""\\fn([^\\})]*)""")
}
