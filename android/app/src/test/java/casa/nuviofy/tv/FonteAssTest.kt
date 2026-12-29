package casa.nuviofy.tv

import org.junit.Assert.assertArrayEquals
import org.junit.Assert.assertEquals
import org.junit.Assert.assertSame
import org.junit.Assert.assertTrue
import org.junit.Test
import java.io.File

// Casa (2026-12-29): the chosen subtitle font in ASS tracks inside a file (FonteAss, Reddit 7ax4).
class FonteAssTest {
    private val plex = "IBM Plex Sans Arabic"
    private fun cab(t: String, a: Set<String> = emptySet(), f: String = plex) = String(FonteAss.cabecalho(t.toByteArray(), f, a))
    private fun ev(t: String, a: Set<String> = emptySet()) = String(FonteAss.evento(t.toByteArray(), plex, a))

    private val v4p = "[Script Info]\r\nTitle: Style: x,Arial\r\n\r\n[V4+ Styles]\r\n" +
        "Format: Name, Fontname, Fontsize, PrimaryColour\r\n" +
        "Style: Default,Arial,50,&H00FFFFFF\r\nStyle: Cartello,@Sakkal Majalla,40,&H00FFFFFF\r\n\r\n" +
        "[Events]\r\nFormat: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text\r\n"

    @Test fun stylesWithoutTheirFontChange() {
        val r = cab(v4p)
        assertTrue(r, r.contains("Style: Default,$plex,50,&H00FFFFFF\r\nStyle: Cartello,@$plex,40,"))
        assertEquals(v4p.replace("Default,Arial", "Default,$plex").replace("@Sakkal Majalla", "@$plex"), r)
    }
    @Test fun attachedFontsStay() {
        assertEquals(v4p.replace("Default,Arial", "Default,$plex"), cab(v4p, setOf("sakkal majalla")))
        val b = v4p.toByteArray()
        assertSame(b, FonteAss.cabecalho(b, plex, setOf("arial", "sakkal majalla")))
    }
    @Test fun columnComesFromFormatAndOldSection() {
        assertEquals("[V4 Styles]\nFormat: Fontsize, Name, Fontname\nStyle: 20,Arial,$plex",
            cab("[V4 Styles]\nFormat: Fontsize, Name, Fontname\nStyle: 20,Arial,Tahoma"))
        assertEquals("[V4+ Styles]\nStyle: Default,$plex,20", cab("[V4+ Styles]\nStyle: Default,Tahoma,20"))
        assertEquals("[V4+ Styles]\nStyle: Default", cab("[V4+ Styles]\nStyle: Default"))
    }
    @Test fun eventTags() {
        assertEquals("1,0,Default,,0,0,0,,{\\fn$plex\\fs30}مرحبا{\\fn}, \\fad", ev("1,0,Default,,0,0,0,,{\\fnTahoma\\fs30}مرحبا{\\fn}, \\fad"))
        assertEquals("{\\t(\\fn$plex)\\b1}a{\\fnAdobe Arabic}b", ev("{\\t(\\fnArial)\\b1}a{\\fnAdobe Arabic}b", setOf("adobe arabic")))
        val b = "1,0,Default,,0,0,0,,مرحبا".toByteArray()
        assertSame(b, FonteAss.evento(b, plex, emptySet()))
    }
    @Test fun otherBytesAreUntouched() {
        val b = byteArrayOf(0xff.toByte(), 0xe9.toByte()) + "{\\fnArial}x".toByteArray()
        assertArrayEquals(byteArrayOf(0xff.toByte(), 0xe9.toByte()) + "{\\fn$plex}x".toByteArray(), FonteAss.evento(b, plex, emptySet()))
    }
    @Test fun namesOutsideAscii() {
        assertEquals("[V4+ Styles]\nStyle: A,خط جديد,1", cab("[V4+ Styles]\nStyle: A,خط,1", f = "خط جديد"))
        val b = "[V4+ Styles]\nStyle: A,خط,1".toByteArray()
        assertSame(b, FonteAss.cabecalho(b, plex, setOf("خط")))
    }
    @Test fun namesOfRealFonts() {
        val dir = generateSequence(File("").absoluteFile) { it.parentFile }.map { File(it, "deploy/app/fonts") }.first { it.isDirectory }
        assertEquals(setOf("ibm plex sans arabic", "ibm plex sans arabic bold", "ibmplexsansarabic-bold"),
            FonteAss.nomes(File(dir, "IBMPlexSansArabic-Bold.ttf").readBytes()))
        assertEquals(emptySet<String>(), FonteAss.nomes("wOF2 not a font we read".toByteArray()))
        assertEquals(emptySet<String>(), FonteAss.nomes(ByteArray(3)))
        assertEquals(emptySet<String>(), FonteAss.nomes(File(dir, "Roboto-Bold.ttf").readBytes().copyOf(200)))
    }
}
