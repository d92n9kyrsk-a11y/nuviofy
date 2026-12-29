package casa.nuviofy.tv

import java.io.File

// Casa (2026-12-29): track text for tests/fonte_ass.c, as it comes ("antes") and with the chosen font ("depois").
fun main(a: Array<String>) {
    val cab = ("[Script Info]\nScriptType: v4.00+\nPlayResX: 1920\nPlayResY: 1080\n\n[V4+ Styles]\n" +
        "Format: Name, Fontname, Fontsize, PrimaryColour, SecondaryColour, OutlineColour, BackColour, Bold, Italic, " +
        "Underline, StrikeOut, ScaleX, ScaleY, Spacing, Angle, BorderStyle, Outline, Shadow, Alignment, MarginL, " +
        "MarginR, MarginV, Encoding\n" +
        "Style: Default,Sakkal Majalla,60,&H00FFFFFF,&H00FFFFFF,&H00000000,&H00000000,0,0,0,0,100,100,0,0,1,2,0,2,10,10,40,1\n" +
        "Style: Allegato,Montserrat,60,&H00FFFFFF,&H00FFFFFF,&H00000000,&H00000000,0,0,0,0,100,100,0,0,1,2,0,8,10,10,40,1\n" +
        "\n[Events]\nFormat: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text\n").toByteArray()
    val ev = listOf("0,0,Default,,0,0,0,,مرحبا بالعالم", "1,0,Default,,0,0,0,,{\\fnTahoma\\b1}مرحبا",
        "2,0,Allegato,,0,0,0,,Cartello").map { it.toByteArray() }
    val anexos = setOf("montserrat")
    fun grava(n: String, c: ByteArray, e: List<ByteArray>) {
        File(a[0], "$n.cab").writeBytes(c)
        e.forEachIndexed { i, b -> File(a[0], "$n.$i").writeBytes(b) }
    }
    grava("antes", cab, ev)
    for (f in listOf("IBM Plex Sans Arabic" to "depois", "IBM Plex Sans Arabic Regular" to "importada"))
        grava(f.second, FonteAss.cabecalho(cab, f.first, anexos), ev.map { FonteAss.evento(it, f.first, anexos) })
}
