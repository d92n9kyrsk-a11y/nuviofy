package casa.nuviofy.tv

import android.content.ContentUris
import android.content.ContentValues
import android.content.Context
import android.content.Intent
import android.graphics.Bitmap
import android.graphics.BitmapFactory
import android.media.tv.TvContract
import android.net.Uri
import android.os.Build
import android.util.Log
import java.util.concurrent.Executors
import java.util.concurrent.TimeUnit

// Casa (2026-12-22): the row of Nuviofy on the home screen of Android TV (Reddit Medium_Wrap_4026, R49). The text
// comes from src/canaistv.c: the row's name, then one title per line. Everything runs on one thread of its own:
// the TvProvider answers slowly right after boot and the drawing thread must never wait for it.
//
// Plain TvContract and not androidx.tvprovider: the same tables, without one more library. The first channel of an
// app is shown without asking (requestChannelBrowsable), and the person can hide it from the launcher as always.
//
// Casa (2026-12-23): GitHub #29 (KC900, Vesper Home). The same titles also go into the system's Watch Next list
// (TvContract.WatchNextPrograms), the one other launchers read and Google TV shows as "Continue watching".
@android.annotation.TargetApi(26)   // publicar() is the only way in and checks it
object CanaisTv {
    private const val PREFS = "canal-tv"
    private const val CANAL = "nuviofy-continuar"
    private val fila = Executors.newSingleThreadScheduledExecutor()
    @Volatile private var pedido = 0   // the newest request: a retry of an older one gives up

    private class Titulo(val link: String, val serie: Boolean, val titulo: String, val desc: String,
                         val arte: String, val pos: Int, val dur: Int, val temp: Int, val ep: Int,
                         val visto: Long)   // visto: last watched, ms; 0 = not known

    // "" = remove the row. Returns false where the system has no channels (before Android 8).
    fun publicar(ctx: Context, texto: String): Boolean {
        if (Build.VERSION.SDK_INT < 26) return false
        val app = ctx.applicationContext
        val n = pedido + 1   // always called from the native main thread
        pedido = n
        fila.execute { fazer(app, texto, n, 3) }
        return true
    }

    // Casa (2026-12-28): leaving the app kills the process (NuvioActivity.onDestroy): the row queued a moment before gets
    // the time to be written, never more than this.
    fun terminar() {
        if (pedido == 0) return
        try { fila.submit {}.get(1500, TimeUnit.MILLISECONDS) } catch (_: Exception) {}
    }

    // The TvProvider can refuse right after the TV is turned on: three more tries, one minute apart. No TvProvider at
    // all (phones, some boxes) or permission refused: there is simply no row.
    private fun fazer(app: Context, texto: String, n: Int, restam: Int) {
        if (n != pedido) return
        // Two tables, each on its own: a TV that refuses channels can still take the Watch Next list.
        val erro = listOf<() -> Unit>(
            { if (texto.isEmpty()) apagar(app) else escrever(app, texto) },
            { continuar(app, texto) }).mapNotNull { f -> try { f(); null } catch (e: Throwable) { e } }
        for (e in erro) Log.i("nuvio", "[canaltv] ${e.javaClass.simpleName}: ${e.message}")
        if (erro.isNotEmpty()) {
            if (restam > 0) fila.schedule({ fazer(app, texto, n, restam - 1) }, 60, TimeUnit.SECONDS)
        }
    }

    // The row of an earlier installation whose data was cleared: the provider only shows an app its own channels.
    private fun achar(ctx: Context): Long {
        ctx.contentResolver.query(TvContract.Channels.CONTENT_URI, arrayOf(TvContract.Channels._ID,
            TvContract.Channels.COLUMN_INTERNAL_PROVIDER_ID), null, null, null)?.use { c ->
            while (c.moveToNext()) if (c.getString(1) == CANAL) return c.getLong(0)
        }
        return -1L
    }

    private fun apagar(ctx: Context) {
        val p = ctx.getSharedPreferences(PREFS, Context.MODE_PRIVATE)
        val id = p.getLong("id", -1L).let { if (it >= 0) it else achar(ctx) }
        if (id < 0) return
        // Deleting the channel deletes its programs.
        ctx.contentResolver.delete(TvContract.buildChannelUri(id), null, null)
        p.edit().remove("id").apply()
        Log.i("nuvio", "[canaltv] row removed")
    }

    private fun intent(ctx: Context, link: String): String =
        Intent(Intent.ACTION_VIEW, Uri.parse(link)).setPackage(ctx.packageName).toUri(Intent.URI_INTENT_SCHEME)

    private fun canal(ctx: Context, nome: String): Long {
        val cr = ctx.contentResolver
        val p = ctx.getSharedPreferences(PREFS, Context.MODE_PRIVATE)
        val v = ContentValues().apply {
            put(TvContract.Channels.COLUMN_TYPE, TvContract.Channels.TYPE_PREVIEW)
            put(TvContract.Channels.COLUMN_DISPLAY_NAME, nome)
            put(TvContract.Channels.COLUMN_INTERNAL_PROVIDER_ID, CANAL)
            put(TvContract.Channels.COLUMN_APP_LINK_INTENT_URI, abrirApp(ctx))
        }
        val velho = p.getLong("id", -1L).let { if (it >= 0) it else achar(ctx) }
        // 0 rows = the launcher's data was cleared: the channel is made again.
        if (velho >= 0 && cr.update(TvContract.buildChannelUri(velho), v, null, null) > 0) {
            p.edit().putLong("id", velho).apply()
            visivel(ctx, velho)
            return velho
        }
        val uri = cr.insert(TvContract.Channels.CONTENT_URI, v) ?: return -1
        val id = ContentUris.parseId(uri)
        p.edit().putLong("id", id).apply()
        logo(ctx, id)
        TvContract.requestChannelBrowsable(ctx, id)
        Log.i("nuvio", "[canaltv] row created: $id")
        return id
    }

    // Casa (2026-12-28): the launcher decides whether the row is shown; a hidden one looks exactly like a row never written.
    @Volatile private var visivelDito = -1
    private fun visivel(ctx: Context, id: Long) {
        val v = try {
            ctx.contentResolver.query(TvContract.buildChannelUri(id), arrayOf(TvContract.Channels.COLUMN_BROWSABLE),
                null, null, null)?.use { c -> if (c.moveToFirst()) c.getInt(0) else -1 } ?: -1
        } catch (_: Exception) { -1 }
        if (v == visivelDito) return
        visivelDito = v
        Log.i("nuvio", "[canaltv] row $id shown by the launcher: ${if (v < 0) "not known" else if (v == 1) "yes" else "no"}")
    }

    private fun abrirApp(ctx: Context): String {
        val i = ctx.packageManager.getLeanbackLaunchIntentForPackage(ctx.packageName)
            ?: ctx.packageManager.getLaunchIntentForPackage(ctx.packageName)
            ?: Intent(Intent.ACTION_MAIN).setPackage(ctx.packageName)
        return i.toUri(Intent.URI_INTENT_SCHEME)
    }

    private fun logo(ctx: Context, id: Long) {
        val img = BitmapFactory.decodeResource(ctx.resources, R.mipmap.ic_launcher) ?: return
        val pq = Bitmap.createScaledBitmap(img, 160, 160, true)
        ctx.contentResolver.openOutputStream(TvContract.buildChannelLogoUri(id))?.use {
            pq.compress(Bitmap.CompressFormat.PNG, 100, it)
        }
    }

    private fun ler(linha: String): Titulo? {
        val c = linha.split('\t')
        if (c.size < 9) return null
        return Titulo(c[0], c[1] == "1", c[2], c[3], c[4], c[5].toIntOrNull() ?: 0, c[6].toIntOrNull() ?: 0,
            c[7].toIntOrNull() ?: 0, c[8].toIntOrNull() ?: 0, c.getOrNull(9)?.toLongOrNull() ?: 0L)
    }

    private fun valores(ctx: Context, id: Long, t: Titulo, peso: Int) = ContentValues().apply {
        put(TvContract.PreviewPrograms.COLUMN_CHANNEL_ID, id)
        put(TvContract.PreviewPrograms.COLUMN_TYPE,
            if (t.serie) TvContract.PreviewPrograms.TYPE_TV_SERIES else TvContract.PreviewPrograms.TYPE_MOVIE)
        put(TvContract.PreviewPrograms.COLUMN_TITLE, t.titulo)
        put(TvContract.PreviewPrograms.COLUMN_SHORT_DESCRIPTION, t.desc)
        put(TvContract.PreviewPrograms.COLUMN_POSTER_ART_URI, t.arte.ifEmpty { null })
        put(TvContract.PreviewPrograms.COLUMN_POSTER_ART_ASPECT_RATIO, TvContract.PreviewPrograms.ASPECT_RATIO_16_9)
        put(TvContract.PreviewPrograms.COLUMN_INTENT_URI, intent(ctx, t.link))
        put(TvContract.PreviewPrograms.COLUMN_INTERNAL_PROVIDER_ID, t.link)
        put(TvContract.PreviewPrograms.COLUMN_WEIGHT, peso)
        put(TvContract.PreviewPrograms.COLUMN_SEASON_DISPLAY_NUMBER, if (t.temp > 0) t.temp.toString() else null)
        put(TvContract.PreviewPrograms.COLUMN_EPISODE_DISPLAY_NUMBER, if (t.ep > 0) t.ep.toString() else null)
        put(TvContract.PreviewPrograms.COLUMN_LAST_PLAYBACK_POSITION_MILLIS, t.pos * 1000)
        put(TvContract.PreviewPrograms.COLUMN_DURATION_MILLIS, t.dur * 1000)
    }

    private fun escrever(ctx: Context, texto: String) {
        val linhas = texto.split('\n').filter { it.isNotEmpty() }
        if (linhas.isEmpty()) return
        val titulos = linhas.drop(1).mapNotNull { ler(it) }.distinctBy { it.link }
        val temCanal = ctx.getSharedPreferences(PREFS, Context.MODE_PRIVATE).contains("id")
        if (titulos.isEmpty() && !temCanal) return   // nothing to show yet: no empty row on the TV
        val id = canal(ctx, linhas[0])
        if (id < 0) return
        val cr = ctx.contentResolver
        // The cards already there, updated in place: deleting all of them would make the row blink on the launcher.
        // The provider does not accept a selection from apps, so the filter by channel is done here.
        val la = HashMap<String, Long>()
        cr.query(TvContract.PreviewPrograms.CONTENT_URI, arrayOf(TvContract.PreviewPrograms._ID,
            TvContract.PreviewPrograms.COLUMN_CHANNEL_ID, TvContract.PreviewPrograms.COLUMN_INTERNAL_PROVIDER_ID),
            null, null, null)?.use { c ->
            while (c.moveToNext()) {
                if (c.getLong(1) != id) continue
                val chave = c.getString(2) ?: ""
                if (chave.isEmpty() || la.containsKey(chave)) cr.delete(TvContract.buildPreviewProgramUri(c.getLong(0)), null, null)
                else la[chave] = c.getLong(0)
            }
        }
        titulos.forEachIndexed { i, t ->
            val v = valores(ctx, id, t, titulos.size - i)   // the heavier comes first
            val velho = la.remove(t.link)
            if (velho == null || cr.update(TvContract.buildPreviewProgramUri(velho), v, null, null) == 0)
                cr.insert(TvContract.PreviewPrograms.CONTENT_URI, v)
        }
        for (resto in la.values) cr.delete(TvContract.buildPreviewProgramUri(resto), null, null)
        Log.i("nuvio", "[canaltv] ${titulos.size} titles on the TV's home screen")
    }

    // One row of ours in Watch Next. sumiu = the person removed it from the launcher (browsable 0).
    private class Seguinte(val id: Long, val sumiu: Boolean, val pos: Int, val temp: String, val ep: String, val quando: Long)

    // The Watch Next list, updated in place like the cards above. "" removes every row of ours.
    private fun continuar(ctx: Context, texto: String) {
        val cr = ctx.contentResolver
        val w = TvContract.WatchNextPrograms.CONTENT_URI
        val la = HashMap<String, Seguinte>()
        cr.query(w, arrayOf(TvContract.WatchNextPrograms._ID,
            TvContract.WatchNextPrograms.COLUMN_INTERNAL_PROVIDER_ID,
            TvContract.WatchNextPrograms.COLUMN_BROWSABLE,
            TvContract.WatchNextPrograms.COLUMN_LAST_PLAYBACK_POSITION_MILLIS,
            TvContract.WatchNextPrograms.COLUMN_SEASON_DISPLAY_NUMBER,
            TvContract.WatchNextPrograms.COLUMN_EPISODE_DISPLAY_NUMBER,
            TvContract.WatchNextPrograms.COLUMN_LAST_ENGAGEMENT_TIME_UTC_MILLIS), null, null, null)?.use { c ->
            while (c.moveToNext()) {
                val chave = c.getString(1) ?: ""
                if (texto.isEmpty() || chave.isEmpty() || la.containsKey(chave))
                    cr.delete(TvContract.buildWatchNextProgramUri(c.getLong(0)), null, null)
                else la[chave] = Seguinte(c.getLong(0), !c.isNull(2) && c.getInt(2) == 0, c.getInt(3),
                    c.getString(4) ?: "", c.getString(5) ?: "", c.getLong(6))
            }
        }
        if (texto.isEmpty()) return
        val titulos = texto.split('\n').drop(1).mapNotNull { ler(it) }.distinctBy { it.link }
        var teto = System.currentTimeMillis()
        for (t in titulos) {
            val velho = la.remove(t.link)
            // Launchers sort by this time: the real one when known, and never later than the card before it.
            val quando = minOf(if (t.visto > 0) t.visto else velho?.quando?.takeIf { it > 0 } ?: teto, teto)
            teto = quando - 1000
            val v = ContentValues().apply {
                put(TvContract.WatchNextPrograms.COLUMN_TYPE,
                    if (t.ep > 0) TvContract.WatchNextPrograms.TYPE_TV_EPISODE
                    else if (t.serie) TvContract.WatchNextPrograms.TYPE_TV_SERIES
                    else TvContract.WatchNextPrograms.TYPE_MOVIE)
                put(TvContract.WatchNextPrograms.COLUMN_WATCH_NEXT_TYPE,
                    if (t.pos <= 0) TvContract.WatchNextPrograms.WATCH_NEXT_TYPE_NEXT
                    else TvContract.WatchNextPrograms.WATCH_NEXT_TYPE_CONTINUE)
                put(TvContract.WatchNextPrograms.COLUMN_LAST_ENGAGEMENT_TIME_UTC_MILLIS, quando)
                put(TvContract.WatchNextPrograms.COLUMN_TITLE, t.titulo)
                put(TvContract.WatchNextPrograms.COLUMN_EPISODE_TITLE, if (t.ep > 0) t.desc.ifEmpty { null } else null)
                put(TvContract.WatchNextPrograms.COLUMN_SHORT_DESCRIPTION, t.desc)
                put(TvContract.WatchNextPrograms.COLUMN_POSTER_ART_URI, t.arte.ifEmpty { null })
                put(TvContract.WatchNextPrograms.COLUMN_POSTER_ART_ASPECT_RATIO, TvContract.WatchNextPrograms.ASPECT_RATIO_16_9)
                put(TvContract.WatchNextPrograms.COLUMN_INTENT_URI, intent(ctx, t.link))
                put(TvContract.WatchNextPrograms.COLUMN_INTERNAL_PROVIDER_ID, t.link)
                put(TvContract.WatchNextPrograms.COLUMN_SEASON_DISPLAY_NUMBER, if (t.temp > 0) t.temp.toString() else null)
                put(TvContract.WatchNextPrograms.COLUMN_EPISODE_DISPLAY_NUMBER, if (t.ep > 0) t.ep.toString() else null)
                put(TvContract.WatchNextPrograms.COLUMN_LAST_PLAYBACK_POSITION_MILLIS, t.pos * 1000)
                put(TvContract.WatchNextPrograms.COLUMN_DURATION_MILLIS, t.dur * 1000)
            }
            if (velho != null && velho.sumiu) {
                // Removed by the person: it stays out until the title is really watched again.
                val igual = velho.pos == t.pos * 1000 && velho.ep == (if (t.ep > 0) t.ep.toString() else "") &&
                    velho.temp == (if (t.temp > 0) t.temp.toString() else "")
                if (igual) continue
                cr.delete(TvContract.buildWatchNextProgramUri(velho.id), null, null)
                cr.insert(w, v)
            } else if (velho == null || cr.update(TvContract.buildWatchNextProgramUri(velho.id), v, null, null) == 0) cr.insert(w, v)
        }
        for (resto in la.values) cr.delete(TvContract.buildWatchNextProgramUri(resto.id), null, null)
        Log.i("nuvio", "[canaltv] ${titulos.size} titles in Watch Next")
    }
}
