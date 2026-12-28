package casa.nuviofy.tv

import android.app.AlertDialog
import android.os.Build
import android.os.Handler
import android.os.Looper
import android.os.Process
import android.os.SystemClock
import android.util.Log
import android.graphics.Bitmap
import android.graphics.Color
import android.view.Gravity
import android.widget.ImageView
import android.widget.LinearLayout
import android.widget.TextView
import org.json.JSONObject
import java.io.File
import java.io.RandomAccessFile
import java.net.HttpURLConnection
import java.net.URL
import java.util.Locale

// START-UP WATCHDOG (#266). Android 11 TVs (TCL 43P745, Shield, a box) open on a
// black screen, Back does not exit and no log arrives: sending the record requires an
// account, and they do not even get to the login. This watchdog runs on the UI thread,
// which stays free even with the C main() stuck, and reads from the C the step
// (android_etapa) and the frame counter (android_quadro):
//   - no frame within ARRANQUE_MS with the app in front, or
//   - the loop stalled for PARADO_MS after having already drawn, or
//   - Back pressed with the C not drawing (SDL delivers Back to the C, which, stuck,
//     never answers: this was the "can't get out, only restarting" problem),
// it opens an Android dialog (its own window, over SDL's SurfaceView) with the step,
// the end of the log, "Send record" (no account) and "Exit".
class ArranqueVigia(private val act: NuvioActivity) {
    companion object {
        const val ARRANQUE_MS = 25_000L
        const val PARADO_MS = 30_000L
        const val VOLTAR_PARADO_MS = 5_000L
        // Casa (2026-12-19): RETURN watchdog (GitHub #13, Reddit Confident_Area on 2.1.6, Xiaomi TV S Pro,
        // Android 14): after a while in the background the app came back to a black screen that ignored
        // the remote, and the log sent later belonged to the new session after the forced stop. Once
        // the app has drawn, the watchdog no longer switches off for good: each return to the front
        // re-arms it, and if the C loop has not run a single frame since the return while the window
        // HAS the focus, the same dialog opens ("stopped responding", Send log / Wait / Exit), and
        // "Send log" uploads the log and logcat of THAT moment. A window without focus (a system panel
        // on top) pauses SDL on purpose: it only gets one log line, never the dialog.
        // 20 s: the dialog takes the focus, and without focus SDL pauses again, so a slow but healthy
        // return (GL state rebuilt) must not meet it.
        const val VOLTA_PARADO_MS = 20_000L
        const val VOLTA_SEM_FOCO_LOG_MS = 20_000L
        // Casa (2026-12-19): before the dialog, one nudge to SDL (NuvioActivity.cutucarSdl): SDL only
        // wakes its C thread when surface, focus and resume are all true, and a missed callback
        // keeps it asleep forever.
        const val VOLTA_CUTUCAR_MS = 4_000L
        private const val TAG = "Nuvio"
    }

    private val h = Handler(Looper.getMainLooper())
    private val nascido = SystemClock.elapsedRealtime()
    private var naFrente = false
    private var naFrenteDesde = 0L
    private var ultQuadros = -1L
    private var ultMudou = SystemClock.elapsedRealtime()
    private var adiadoAte = 0L
    private var dialogo: AlertDialog? = null
    private var texto: TextView? = null
    private var enviando = false
    private val lang = Locale.getDefault().language

    private fun t(it: String, pt: String, en: String) = when (lang) {
        "it" -> it
        "pt" -> pt
        else -> TextosArranque.de(en)
    }

    private val tique = object : Runnable {
        override fun run() {
            // Casa (2026-12-19): verificar() says whether to keep ticking (see VOLTA_PARADO_MS).
            if (verificar()) h.postDelayed(this, 1000)
        }
    }

    // Casa (2026-12-19): return watchdog state (see VOLTA_PARADO_MS).
    private var arrancou = false          // the app has drawn at least once: startup is over
    private var quadrosNaVolta = -1L      // frame counter at the last return to the front
    private var focoDesde = 0L            // since when the window has had the focus after the return (0 = not yet)
    private var semFocoLogado = false
    private var cutucado = false          // Casa (2026-12-19): nudge already tried since this return
    // Casa (2026-12-26): Reddit Confident_Area on 2.1.7 (Xiaomi TV S Pro): the C loop froze at the start of a 4K film
    // (pause and seek dead, then a black screen after Home) while SDL said RESUMED. The watchdog only looked after a
    // return to the front, and there its nudge could do nothing. Now, after startup, it keeps one tick a second while
    // the app is in front: a loop frozen with the focus is logged with WHERE the C thread is (ondeparado.c) and, after
    // PARADO_MS, the same dialog opens with Restart, also in the middle of a film.
    private var quadrosVivo = -1L         // frame counter at the last tick that saw it move
    private var ondeLogado = false        // the "where" lines already written for this stall

    fun iniciar() { if (!desligado) h.postDelayed(tique, 1000) }
    fun parar() { h.removeCallbacksAndMessages(null); dialogo?.dismiss(); dialogo = null }
    fun frente(sim: Boolean) {
        naFrente = sim
        val agora = SystemClock.elapsedRealtime()
        if (sim) { naFrenteDesde = agora; ultMudou = agora }
        // Casa (2026-12-19): after startup, every return re-arms the tick; leaving stops it.
        if (arrancou && !desligado) {
            h.removeCallbacks(tique)
            if (sim) {
                quadrosNaVolta = quadros(); focoDesde = 0L; semFocoLogado = false; cutucado = false
                quadrosVivo = quadrosNaVolta; ondeLogado = false   // Casa (2026-12-26)
                h.postDelayed(tique, 1000)
            }
        }
    }

    private fun quadros(): Long = try { act.nativeQuadros() } catch (_: Throwable) { -1L }
    private fun etapa(): String = try { act.nativeEtapa() } catch (_: Throwable) { "lib-nao-carregou" }

    // true = keep ticking.
    private fun verificar(): Boolean {
        val agora = SystemClock.elapsedRealtime()
        val q = quadros()
        if (arrancou) return verificarVolta(agora, q)
        // A presented frame proves the app opened: the STARTUP watchdog is over (false
        // positive on the TCL: the profile picker was already on screen).
        // Casa (2026-12-19): it no longer switches off for good, it becomes the return watchdog.
        // Casa (2026-12-26): the tick goes on as the stall watchdog (verificarVolta), it no longer stops here.
        // quadrosNaVolta stays -1 until a real return to the front (frente): a stall right after startup is a
        // "laco-parado", not a bad return, and must not change what Back does (marcarVoltaRuim).
        if (q > 0 || etapa() == "pronto") { arrancou = true; quadrosNaVolta = -1L; quadrosVivo = q; return true }
        if (q != ultQuadros) { ultQuadros = q; ultMudou = agora }
        if (dialogo != null || !naFrente || agora < adiadoAte) return true
        val travou = if (q <= 0) agora - maxOf(nascido, naFrenteDesde) >= ARRANQUE_MS
                     else agora - maxOf(ultMudou, naFrenteDesde) >= PARADO_MS
        if (travou) mostrar(if (q <= 0) "sem-quadro" else "laco-parado")
        return true
    }

    // Casa (2026-12-19): see VOLTA_PARADO_MS. Casa (2026-12-26): also the stall watchdog after startup, ticking while in front.
    private fun verificarVolta(agora: Long, q: Long): Boolean {
        if (!naFrente) return false
        // Casa (2026-12-26): a moving loop resets the stall state and keeps ticking (it used to stop here for good).
        if (q != quadrosVivo) {
            quadrosVivo = q; focoDesde = 0L; cutucado = false; ondeLogado = false; semFocoLogado = true
            // A long but passing stall (30 s in a driver or in I/O) must not end the film: the loop is back, the
            // stall dialog goes away by itself.
            if (dialogo != null && !enviando && motivoAberto.let { it == "laco-parado" || it == "volta-parado" }) {
                registrar(resumo("laco-voltou")); dialogo?.dismiss(); dialogo = null
            }
            return true
        }
        if (dialogo != null || agora < adiadoAte) return true
        val foco = act.hasWindowFocus()
        if (!foco) {
            focoDesde = 0L
            if (!semFocoLogado && agora - naFrenteDesde >= VOLTA_SEM_FOCO_LOG_MS) {
                semFocoLogado = true
                registrar(resumo("volta-sem-foco"))
            }
            return true
        }
        if (focoDesde == 0L) focoDesde = agora
        val semVolta = q == quadrosNaVolta   // not a single frame since the return to the front
        if (!cutucado && agora - focoDesde >= VOLTA_CUTUCAR_MS) {
            cutucado = true
            registrar(resumo(if (semVolta) "volta-cutucada" else "laco-cutucado") + " acao=${act.cutucarSdl()}")
        }
        // Casa (2026-12-26): SDL RESUMED and still no frame: the C thread is stuck in our code or in the driver.
        if (!ondeLogado && cutucado && act.sdlRetomado()) { ondeLogado = true; registrarOnde() }
        if (semVolta && agora - focoDesde >= VOLTA_PARADO_MS) mostrar("volta-parado")
        else if (!semVolta && agora - focoDesde >= PARADO_MS) mostrar("laco-parado")
        return true
    }

    // Casa (2026-12-19): the window has the focus and the loop has not drawn since the return.
    private fun voltaParada(agora: Long): Boolean =
        arrancou && naFrente && quadros() == quadrosNaVolta && act.hasWindowFocus() &&
            agora - naFrenteDesde >= VOLTAR_PARADO_MS

    private var desligado = false
    private fun desligar() {
        desligado = true
        h.removeCallbacksAndMessages(null)
    }

    // Back: true = the watchdog took care of it (the C is not answering). Only with ZERO
    // frames presented and more than VOLTAR_PARADO_MS since the process started.
    fun voltar(): Boolean {
        if (desligado) return false
        val agora = SystemClock.elapsedRealtime()
        // Casa (2026-12-19): Back on a black screen after a return opens the dialog too.
        if (arrancou) {
            if (!voltaParada(agora)) return false
            if (dialogo == null) mostrar("volta-parado")
            return true
        }
        // Casa (2026-12-19): drawn = startup over, the return watchdog takes over (not switched off).
        // Casa (2026-12-26): the tick stays on as the stall watchdog.
        if (quadros() > 0 || etapa() == "pronto") { arrancou = true; quadrosNaVolta = -1L; quadrosVivo = quadros(); return false }
        if (agora - nascido < VOLTAR_PARADO_MS) return false
        if (dialogo == null) mostrar("voltar")
        return true
    }

    private fun estadoJava(): String =
        act.estadoSdl()

    private fun resumo(motivo: String): String {
        val seg = (SystemClock.elapsedRealtime() - nascido) / 1000
        return "[vigia] motivo=$motivo etapa=${etapa()} quadros=${quadros()} t=${seg}s " +
            "${estadoJava()} tv=${Build.MANUFACTURER} ${Build.MODEL} android=${Build.VERSION.RELEASE} " +
            "abi=${Build.SUPPORTED_ABIS.firstOrNull() ?: "?"}"
    }

    // Casa (2026-12-19): logcat AND nuvio.log. The log the user sends is the file: a line only in logcat
    // was lost with the forced stop (Reddit Confident_Area). The C writes it without waiting for stdout.
    private fun registrar(linha: String) {
        try { act.nativeRegistrar(linha); return } catch (_: Throwable) {}
        Log.w(TAG, linha)
    }

    // Casa (2026-12-26): see ondeparado.h. Twice per stall at most (at the nudge and when the dialog opens): a sample
    // that moves between the two says the thread is alive but looping, one that stays says it is waiting.
    private fun registrarOnde() {
        registrar(try { act.nativeOndeParado() } catch (e: Throwable) { "[vigia] onde: $e" })
        registrar(act.pilhaJavaSdl())
    }

    private var motivoAberto = ""
    private fun mostrar(motivo: String) {
        motivoAberto = motivo
        val linha = resumo(motivo)
        registrar(linha)
        val travado = arrancou && (motivo == "volta-parado" || motivo == "laco-parado") && act.sdlRetomado()
        if (travado) registrarOnde()
        if (motivo == "volta-parado") act.marcarVoltaRuim()   // Casa (2026-12-23): Back closes for real from now on
        val corpo = TextView(act).apply {
            setPadding(48, 24, 48, 0)
            textSize = 13f
            text = mensagem(motivo, null)
        }
        texto = corpo
        // Casa (2026-12-19): Nuviofy builds have no log-upload service (NUVIO_REC_URL empty): "Send log" only
        // answered "upload unavailable in this build". Without a service the button is not shown; the
        // session stays in the file and the next "Report a problem" carries it (logrede.c, previous session).
        val podeEnviar = try { act.nativeRecUrl().isNotEmpty() } catch (_: Throwable) { false }
        val b = AlertDialog.Builder(act, android.R.style.Theme_DeviceDefault_Dialog_Alert)
            .setTitle(if (motivo == "laco-parado" || motivo == "volta-parado") t("Nuviofy ha smesso di rispondere", "O Nuviofy parou de responder", "Nuviofy stopped responding")
                      else t("Nuviofy non ha finito di aprirsi", "O Nuviofy não terminou de abrir", "Nuviofy didn't finish opening"))
            .setView(corpo)
        // Casa (2026-12-19): without that service the free slot publishes the report on GitHub (owner's choice):
        // the same upload as Settings > Report a problem, done by the C on its own thread (logpublica.c).
        val podePublicar = !podeEnviar && try { act.nativePublicado(); true } catch (_: Throwable) { false }
        if (podeEnviar) b.setPositiveButton(t("Invia registro", "Enviar registro", "Send log"), null)
        else if (podePublicar) b.setPositiveButton(t("Pubblica su GitHub", "Publicar no GitHub", "Publish on GitHub"), null)
        val d = b
            // Casa (2026-12-26): with SDL RESUMED the C thread is stuck for good: waiting does not help, a new process does.
            .setNeutralButton(if (travado) t("Riavvia", "Reiniciar", "Restart") else t("Attendi", "Esperar", "Wait"), null)
            .setNegativeButton(t("Esci", "Sair", "Exit"), null)
            .setCancelable(true)
            .setOnCancelListener { sair() }   // Back in the dialog = exit
            .create()
        d.setOnShowListener {
            d.getButton(AlertDialog.BUTTON_POSITIVE)?.setOnClickListener { if (podeEnviar) enviar(motivo, linha) else publicarAvisar() }
            d.getButton(AlertDialog.BUTTON_NEUTRAL).setOnClickListener {
                if (travado) { Log.w(TAG, "[vigia] reiniciando pelo vigia"); act.reiniciarPeloVigia(); return@setOnClickListener }
                adiadoAte = SystemClock.elapsedRealtime() + 30_000
                d.dismiss(); dialogo = null
            }
            d.getButton(AlertDialog.BUTTON_NEGATIVE).setOnClickListener { sair() }
            (d.getButton(AlertDialog.BUTTON_POSITIVE)?.takeIf { podeEnviar || podePublicar } ?: d.getButton(AlertDialog.BUTTON_NEGATIVE)).requestFocus()
        }
        dialogo = d
        // Casa (2026-12-19): a dialog that cannot open waits 30 s before the next try, not one tick.
        try { d.show() } catch (e: Exception) {
            Log.w(TAG, "vigia: dialogo falhou: $e"); dialogo = null
            adiadoAte = SystemClock.elapsedRealtime() + 30_000
        }
    }

    private fun mensagem(motivo: String, status: String?): String {
        val sb = StringBuilder()
        sb.append(t("Si è fermato a: ", "Parou em: ", "Stuck at: ")).append(etapa())
            .append("  (").append(motivo).append(", ")
            .append((SystemClock.elapsedRealtime() - nascido) / 1000).append(" s)\n")
        sb.append("${Build.MANUFACTURER} ${Build.MODEL} · Android ${Build.VERSION.RELEASE} · ${estadoJava()}\n")
        if (status != null) sb.append('\n').append(status).append('\n')
        sb.append('\n').append(t("Fine del registro:", "Fim do registro:", "End of log:")).append('\n')
        sb.append(fimDoLog(1500).lines().takeLast(10).joinToString("\n"))
        return sb.toString()
    }

    private fun arquivoLog() = File(act.cacheDir, "logs/nuvio.log")

    private fun fimDoLog(max: Int): String = try {
        RandomAccessFile(arquivoLog(), "r").use { f ->
            val n = f.length()
            val de = if (n > max) n - max else 0
            f.seek(de)
            val b = ByteArray((n - de).toInt())
            f.readFully(b)
            String(b, Charsets.UTF_8)
        }
    } catch (_: Exception) { t("(nessun nuvio.log)", "(sem nuvio.log)", "(no nuvio.log)") }

    // The process's own logcat, only the SDL/EGL/Java tags of the app (the C's "nuvio"
    // mirror is already in the file, and the player may log URLs).
    private fun logcat(): String = try {
        val p = Runtime.getRuntime().exec(arrayOf("logcat", "-d", "-t", "300", "-v", "time",
            "--pid=${Process.myPid()}", "-s", "SDL:V", "SDL/APP:V", "SDLActivity:V", "Nuvio:V",
            "libEGL:V", "EGL_emulation:V", "AndroidRuntime:V", "DEBUG:V"))
        val s = p.inputStream.bufferedReader().readText()
        p.waitFor()
        s.takeLast(20 * 1024)
    } catch (e: Exception) { t("(logcat non disponibile: $e)", "(logcat indisponivel: $e)", "(logcat unavailable: $e)") }

    private fun enviar(motivo: String, linha: String) {
        if (enviando) return
        enviando = true
        texto?.text = mensagem(motivo, t("Invio…", "Enviando…", "Sending…"))
        val base = try { act.nativeRecUrl() } catch (_: Throwable) { "" }
        Thread({
            val st = try {
                if (base.isEmpty()) throw IllegalStateException(t("invio non disponibile in questa build", "envio indisponível nesta build", "upload unavailable in this build"))
                val log = fimDoLog(40 * 1024)
                val corpo = JSONObject()
                    .put("versao", versao())
                    .put("plataforma", "android")
                    .put("quando", "arranque $motivo")
                    .put("tv", "${Build.MANUFACTURER}-${Build.MODEL}")
                    .put("texto", "$linha\n--- nuvio.log ---\n$log\n--- logcat ---\n${logcat()}")
                    .toString().toByteArray(Charsets.UTF_8)
                val c = URL("$base/v1/registro/arranque").openConnection() as HttpURLConnection
                c.connectTimeout = 15_000; c.readTimeout = 20_000
                c.requestMethod = "POST"; c.doOutput = true
                c.setRequestProperty("Content-Type", "application/json")
                c.outputStream.use { it.write(corpo) }
                val code = c.responseCode
                val resp = try { (if (code < 400) c.inputStream else c.errorStream)?.bufferedReader()?.readText() ?: "" }
                           catch (_: Exception) { "" }
                c.disconnect()
                val cod = try { JSONObject(resp).optString("codigo", "") } catch (_: Exception) { "" }
                if (code in 200..299 && cod.isNotEmpty())
                    t("Inviato. Codice del registro: $cod", "Enviado. Código do registro: $cod", "Sent. Log code: $cod")
                else if (code in 200..299) t("Inviato.", "Enviado.", "Sent.")
                else t("Non è stato possibile inviare (HTTP $code).", "Não foi possível enviar (HTTP $code).", "Couldn't send (HTTP $code).")
            } catch (e: Exception) {
                t("Non è stato possibile inviare: ", "Não foi possível enviar: ", "Couldn't send: ") + (e.message ?: e.javaClass.simpleName)
            }
            Log.w(TAG, "[vigia] envio: $st")
            h.post { enviando = false; texto?.text = mensagem(motivo, st) }
        }, "nuvio-vigia-envio").start()
    }

    // Casa (2026-12-19): first the warning (the report becomes public), and only its OK uploads. Back or
    // Cancel returns to the stuck dialog, which stays open underneath.
    private fun publicarAvisar() {
        val aviso = TextView(act).apply {
            setPadding(48, 24, 48, 0)
            textSize = 16f
            text = t("Il rapporto verrà pubblicato su dpaste.com: chiunque abbia il link potrà leggerlo per 30 giorni. " +
                         "Prima dell'invio vengono tolti chiavi, password, indirizzi di server privati, IP ed e-mail.",
                     "O relatório será publicado no dpaste.com: qualquer pessoa com o link poderá lê-lo por 30 dias. " +
                         "Antes do envio são removidos chaves, senhas, endereços de servidores privados, IP e e-mail.",
                     "The report will be published on dpaste.com: anyone with the link can read it for 30 days. " +
                         "Keys, passwords, private server addresses, IP and e-mail addresses are removed first.")
        }
        val d = AlertDialog.Builder(act, android.R.style.Theme_DeviceDefault_Dialog_Alert)
            .setTitle(t("Pubblica su GitHub", "Publicar no GitHub", "Publish on GitHub"))
            .setView(aviso)
            .setPositiveButton(t("Pubblica", "Publicar", "Publish")) { _, _ -> publicar() }
            .setNegativeButton(t("Annulla", "Cancelar", "Cancel"), null)
            .create()
        d.setOnShowListener { d.getButton(AlertDialog.BUTTON_POSITIVE)?.requestFocus() }
        try { d.show() } catch (e: Exception) { Log.w(TAG, "vigia: aviso falhou: $e") }
    }

    // Upload and wait (polled every half second, at most 90 s), then the QR of the new GitHub issue, large and
    // with a quiet margin, drawn without smoothing so a phone reads it from the couch.
    private fun publicar() {
        try { act.nativePublicar() } catch (e: Throwable) { Log.w(TAG, "vigia: publicar falhou: $e"); return }
        registrar("[vigia] publicando o relatorio no GitHub")
        val img = ImageView(act).apply { visibility = android.view.View.GONE }
        val msg = TextView(act).apply {
            textSize = 16f
            setPadding(0, 16, 0, 0)
            text = t("Invio del rapporto…", "Enviando o relatório…", "Uploading the report…")
        }
        val caixa = LinearLayout(act).apply {
            orientation = LinearLayout.VERTICAL
            gravity = Gravity.CENTER_HORIZONTAL
            setPadding(48, 24, 48, 0)
            addView(img, LinearLayout.LayoutParams(520, 520))
            addView(msg)
        }
        val d = AlertDialog.Builder(act, android.R.style.Theme_DeviceDefault_Dialog_Alert)
            .setTitle(t("Pubblica su GitHub", "Publicar no GitHub", "Publish on GitHub"))
            .setView(caixa)
            .setPositiveButton(t("Chiudi", "Fechar", "Close"), null)
            .create()
        val inicio = SystemClock.elapsedRealtime()
        val olhar = object : Runnable {
            override fun run() {
                if (!d.isShowing) return
                val partes = try { act.nativePublicado().split('\n') } catch (_: Throwable) { listOf("3") }
                val estado = partes.getOrNull(0)?.toIntOrNull() ?: 3
                val issue = partes.getOrNull(1) ?: ""
                val paste = partes.getOrNull(2) ?: ""
                if (estado == 2 && issue.isNotEmpty()) {
                    val bmp = qrBitmap(issue)
                    if (bmp != null) { img.setImageBitmap(bmp); img.visibility = android.view.View.VISIBLE }
                    msg.text = t("Inquadra con il telefono: si apre una nuova segnalazione su GitHub con il link del registro. " +
                                     "Descrivi cosa è successo e inviala (serve un account GitHub).",
                                 "Aponte a câmera do celular: abre um novo relato no GitHub com o link do registro. " +
                                     "Descreva o que aconteceu e envie (precisa de uma conta GitHub).",
                                 "Scan with your phone: it opens a new GitHub issue with the log link. " +
                                     "Describe what happened and submit it (needs a GitHub account).") +
                               "\n\n" + t("Registro pubblico per 30 giorni:", "Registro público por 30 dias:", "Public log for 30 days:") +
                               "\n" + paste
                } else if (estado == 3 || (estado != 2 && SystemClock.elapsedRealtime() - inicio > 90_000)) {
                    msg.text = t("Non è stato possibile pubblicare il rapporto. Controlla la connessione e riprova.",
                                 "Não foi possível publicar o relatório. Verifique a conexão e tente de novo.",
                                 "Couldn't publish the report. Check the connection and try again.")
                } else h.postDelayed(this, 500)
            }
        }
        d.setOnShowListener { d.getButton(AlertDialog.BUTTON_POSITIVE)?.requestFocus(); h.postDelayed(olhar, 500) }
        try { d.show() } catch (e: Exception) { Log.w(TAG, "vigia: publicar dialogo falhou: $e") }
    }

    private fun qrBitmap(texto: String): Bitmap? {
        val m = try { act.nativeQr(texto) } catch (_: Throwable) { return null }
        if (m.isEmpty()) return null
        val lado = m[0].toInt() and 0xff
        if (lado <= 0 || m.size < 1 + lado * lado) return null
        val margem = 4
        val total = lado + 2 * margem
        val px = IntArray(total * total) { Color.WHITE }
        for (y in 0 until lado) for (x in 0 until lado)
            if (m[1 + y * lado + x].toInt() != 0) px[(y + margem) * total + x + margem] = Color.BLACK
        val pequeno = Bitmap.createBitmap(px, total, total, Bitmap.Config.ARGB_8888)
        val escala = (520 / total).coerceAtLeast(1)
        return Bitmap.createScaledBitmap(pequeno, total * escala, total * escala, false)
    }

    private fun versao(): String = try {
        act.packageManager.getPackageInfo(act.packageName, 0).versionName ?: ""
    } catch (_: Exception) { "" }

    // Really exits: the C thread may be stuck, so no waiting for the SDL join (onDestroy):
    // it kills the process; the next opening starts clean.
    fun sair() {
        Log.w(TAG, "[vigia] saindo pelo vigia (etapa=${etapa()})")
        try { act.finishAndRemoveTask() } catch (_: Exception) {}
        Process.killProcess(Process.myPid())
    }
}
