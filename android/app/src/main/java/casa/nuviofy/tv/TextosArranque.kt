package casa.nuviofy.tv

import java.util.Locale

// Casa (2026-12-14): the start-up dialog spoke only Italian, Portuguese and English. The language
// table lives in the C, which is exactly what is stuck when this dialog opens, so the few texts
// that matter are here too. What is missing falls back to English.
object TextosArranque {
    private val EN = listOf(
        "Nuviofy stopped responding", "Nuviofy didn't finish opening", "Send log", "Wait", "Exit", "Stuck at: ", "End of log:", "Sending…", "Couldn't send: ")

    private val T = mapOf(
        "es" to listOf("Nuviofy ha dejado de responder", "Nuviofy no terminó de abrirse", "Enviar registro", "Esperar", "Salir", "Se detuvo en: ", "Final del registro:", "Enviando…", "No se pudo enviar: "),
        "fr" to listOf("Nuviofy ne répond plus", "Nuviofy n'a pas fini de s'ouvrir", "Envoyer le journal", "Attendre", "Quitter", "Arrêté à : ", "Fin du journal :", "Envoi…", "Envoi impossible : "),
        "de" to listOf("Nuviofy reagiert nicht mehr", "Nuviofy wurde nicht fertig geöffnet", "Protokoll senden", "Warten", "Beenden", "Angehalten bei: ", "Ende des Protokolls:", "Wird gesendet…", "Senden fehlgeschlagen: "),
        "nl" to listOf("Nuviofy reageert niet meer", "Nuviofy is niet volledig geopend", "Logboek verzenden", "Wachten", "Afsluiten", "Gestopt bij: ", "Einde van logboek:", "Verzenden…", "Verzenden mislukt: "),
        "pl" to listOf("Nuviofy przestało odpowiadać", "Nuviofy nie otworzyło się do końca", "Wyślij dziennik", "Czekaj", "Wyjdź", "Zatrzymano na: ", "Koniec dziennika:", "Wysyłanie…", "Nie udało się wysłać: "),
        "ro" to listOf("Nuviofy nu mai răspunde", "Nuviofy nu a terminat de pornit", "Trimite jurnalul", "Așteaptă", "Ieși", "Oprit la: ", "Sfârșitul jurnalului:", "Se trimite…", "Nu s-a putut trimite: "),
        "tr" to listOf("Nuviofy yanıt vermiyor", "Nuviofy açılışı tamamlayamadı", "Günlüğü gönder", "Bekle", "Çık", "Durduğu yer: ", "Günlüğün sonu:", "Gönderiliyor…", "Gönderilemedi: "),
        "ru" to listOf("Nuviofy не отвечает", "Nuviofy не удалось открыть до конца", "Отправить журнал", "Подождать", "Выйти", "Остановка на: ", "Конец журнала:", "Отправка…", "Не удалось отправить: "),
        "uk" to listOf("Nuviofy не відповідає", "Nuviofy не відкрився до кінця", "Надіслати журнал", "Зачекати", "Вийти", "Зупинка на: ", "Кінець журналу:", "Надсилання…", "Не вдалося надіслати: "),
        "sv" to listOf("Nuviofy svarar inte", "Nuviofy öppnades inte helt", "Skicka logg", "Vänta", "Avsluta", "Stannade vid: ", "Slutet av loggen:", "Skickar…", "Det gick inte att skicka: "),
        "da" to listOf("Nuviofy svarer ikke", "Nuviofy blev ikke færdig med at åbne", "Send log", "Vent", "Afslut", "Stoppede ved: ", "Slutningen af loggen:", "Sender…", "Kunne ikke sende: "),
        "nb" to listOf("Nuviofy svarer ikke", "Nuviofy ble ikke ferdig med å åpne", "Send logg", "Vent", "Avslutt", "Stoppet ved: ", "Slutten av loggen:", "Sender…", "Kunne ikke sende: "),
        "cs" to listOf("Nuviofy přestalo reagovat", "Otevírání Nuviofy se nedokončilo", "Odeslat záznam", "Počkat", "Ukončit", "Zastaveno na: ", "Konec záznamu:", "Odesílání…", "Nepodařilo se odeslat: "),
        "sk" to listOf("Nuviofy prestalo reagovať", "Nuviofy sa neotvorilo do konca", "Odoslať záznam", "Počkať", "Ukončiť", "Zastavené na: ", "Koniec záznamu:", "Odosiela sa…", "Nepodarilo sa odoslať: "),
        "sl" to listOf("Nuviofy se ne odziva", "Nuviofy se ni do konca odprl", "Pošlji dnevnik", "Počakaj", "Izhod", "Ustavljeno pri: ", "Konec dnevnika:", "Pošiljanje…", "Pošiljanje ni uspelo: "),
        "hu" to listOf("A Nuviofy nem válaszol", "A Nuviofy nem tudott teljesen megnyílni", "Napló küldése", "Várakozás", "Kilépés", "Itt állt meg: ", "A napló vége:", "Küldés…", "Nem sikerült elküldeni: "),
        "lt" to listOf("Nuviofy nebeatsako", "Nuviofy nepavyko iki galo atsidaryti", "Siųsti žurnalą", "Laukti", "Išeiti", "Sustojo ties: ", "Žurnalo pabaiga:", "Siunčiama…", "Nepavyko išsiųsti: "),
        "bs" to listOf("Nuviofy ne reaguje", "Nuviofy se nije do kraja otvorio", "Pošalji zapisnik", "Sačekaj", "Izađi", "Zaustavljeno na: ", "Kraj zapisnika:", "Slanje…", "Slanje nije uspjelo: "),
        "sr" to listOf("Nuviofy ne reaguje", "Nuviofy se nije do kraja otvorio", "Pošalji dnevnik", "Sačekaj", "Izađi", "Zaustavljeno na: ", "Kraj dnevnika:", "Slanje…", "Slanje nije uspelo: "),
        "bg" to listOf("Nuviofy не отговаря", "Nuviofy не успя да се отвори докрай", "Изпрати дневника", "Изчакай", "Изход", "Спряло на: ", "Край на дневника:", "Изпращане…", "Неуспешно изпращане: "),
        "el" to listOf("Το Nuviofy δεν αποκρίνεται", "Το Nuviofy δεν ολοκλήρωσε το άνοιγμα", "Αποστολή αρχείου", "Αναμονή", "Έξοδος", "Σταμάτησε στο: ", "Τέλος αρχείου:", "Αποστολή…", "Η αποστολή απέτυχε: "),
        "in" to listOf("Nuviofy berhenti merespons", "Nuviofy tidak selesai dibuka", "Kirim log", "Tunggu", "Keluar", "Berhenti di: ", "Akhir log:", "Mengirim…", "Gagal mengirim: "),
        "vi" to listOf("Nuviofy không phản hồi", "Nuviofy chưa mở xong", "Gửi nhật ký", "Chờ", "Thoát", "Dừng tại: ", "Cuối nhật ký:", "Đang gửi…", "Không gửi được: "),
        "ja" to listOf("Nuviofyが応答しません", "Nuviofyの起動が完了しませんでした", "ログを送信", "待つ", "終了", "停止した箇所: ", "ログの末尾:", "送信中…", "送信できませんでした: "),
        "ar" to listOf("توقف Nuviofy عن الاستجابة", "لم يكتمل فتح Nuviofy", "إرسال السجل", "انتظار", "خروج", "توقف عند: ", "نهاية السجل:", "جارٍ الإرسال…", "تعذّر الإرسال: "),
        "zh" to listOf("Nuviofy 停止响应", "Nuviofy 未能完成启动", "发送日志", "等待", "退出", "停在：", "日志末尾：", "正在发送…", "发送失败："),
        "zh-TW" to listOf("Nuviofy 停止回應", "Nuviofy 未能完成啟動", "傳送記錄", "等待", "離開", "停在：", "記錄結尾：", "正在傳送…", "傳送失敗："),
    )

    // Casa (2026-12-19): "Publish on GitHub" from the stuck dialog (ArranqueVigia.publicar).
    private val EN2 = listOf(
        "Publish on GitHub", "Publish", "Cancel", "The report will be published on dpaste.com: anyone with the link can read it for 30 days. Keys, passwords, private server addresses, IP and e-mail addresses are removed first.", "Uploading the report…", "Scan with your phone: it opens a new GitHub issue with the log link. Describe what happened and submit it (needs a GitHub account).", "Couldn't publish the report. Check the connection and try again.", "Public log for 30 days:", "Close")

    private val T2 = mapOf(
        "es" to listOf("Publicar en GitHub", "Publicar", "Cancelar", "El informe se publicará en dpaste.com: cualquiera con el enlace podrá leerlo durante 30 días. Antes se eliminan claves, contraseñas, direcciones privadas de servidores, direcciones IP y de e-mail.", "Subiendo el informe…", "Escanea con el móvil: se abre una nueva incidencia de GitHub con el enlace del registro. Describe lo ocurrido y envíala (hace falta una cuenta de GitHub).", "No se pudo publicar el informe. Comprueba la conexión e inténtalo de nuevo.", "Registro público durante 30 días:", "Cerrar"),
        "fr" to listOf("Publier sur GitHub", "Publier", "Annuler", "Le rapport sera publié sur dpaste.com : toute personne disposant du lien pourra le lire pendant 30 jours. Les clés, mots de passe, adresses privées de serveurs, adresses IP et e-mail sont d'abord supprimés.", "Envoi du rapport…", "Scannez avec votre téléphone : une nouvelle issue GitHub s'ouvre avec le lien du journal. Décrivez ce qui s'est passé et envoyez-la (compte GitHub requis).", "Impossible de publier le rapport. Vérifiez la connexion et réessayez.", "Journal public pendant 30 jours :", "Fermer"),
        "de" to listOf("Auf GitHub veröffentlichen", "Veröffentlichen", "Abbrechen", "Der Bericht wird auf dpaste.com veröffentlicht: Jeder mit dem Link kann ihn 30 Tage lang lesen. Schlüssel, Passwörter, private Serveradressen, IP- und E-Mail-Adressen werden vorher entfernt.", "Bericht wird hochgeladen…", "Scanne mit deinem Handy: Es öffnet ein neues GitHub-Issue mit dem Link zum Protokoll. Beschreibe, was passiert ist, und sende es ab (GitHub-Konto erforderlich).", "Der Bericht konnte nicht veröffentlicht werden. Prüfe die Verbindung und versuche es erneut.", "Öffentliches Protokoll für 30 Tage:", "Schließen"),
        "nl" to listOf("Publiceren op GitHub", "Publiceren", "Annuleren", "Het rapport wordt gepubliceerd op dpaste.com: iedereen met de link kan het 30 dagen lezen. Sleutels, wachtwoorden, privéserveradressen, IP- en e-mailadressen worden eerst verwijderd.", "Rapport uploaden…", "Scan met je telefoon: er opent een nieuw GitHub-issue met de link naar het logboek. Beschrijf wat er gebeurde en verstuur het (GitHub-account nodig).", "Het rapport kon niet worden gepubliceerd. Controleer de verbinding en probeer het opnieuw.", "Openbaar logboek gedurende 30 dagen:", "Sluiten"),
        "pl" to listOf("Opublikuj na GitHubie", "Opublikuj", "Anuluj", "Raport zostanie opublikowany na dpaste.com: każdy, kto ma link, będzie mógł go czytać przez 30 dni. Klucze, hasła, prywatne adresy serwerów oraz adresy IP i e-mail zostaną wcześniej usunięte.", "Wysyłanie raportu…", "Zeskanuj telefonem: otworzy się nowe zgłoszenie (issue) na GitHubie z linkiem do logu. Opisz, co się stało, i wyślij je (wymagane konto GitHub).", "Nie udało się opublikować raportu. Sprawdź połączenie i spróbuj ponownie.", "Publiczny log przez 30 dni:", "Zamknij"),
        "ro" to listOf("Publică pe GitHub", "Publică", "Anulează", "Raportul va fi publicat pe dpaste.com: oricine are linkul îl poate citi timp de 30 de zile. Cheile, parolele, adresele private de servere, adresele IP și e-mail sunt eliminate mai întâi.", "Se încarcă raportul…", "Scanează cu telefonul: se deschide un nou issue pe GitHub cu linkul jurnalului. Descrie ce s-a întâmplat și trimite-l (ai nevoie de un cont GitHub).", "Raportul nu a putut fi publicat. Verifică conexiunea și încearcă din nou.", "Jurnal public timp de 30 de zile:", "Închide"),
        "tr" to listOf("GitHub'da yayınla", "Yayınla", "İptal", "Rapor dpaste.com'da yayınlanacak: bağlantıya sahip herkes 30 gün boyunca okuyabilir. Anahtarlar, parolalar, özel sunucu adresleri, IP ve e-posta adresleri önce kaldırılır.", "Rapor yükleniyor…", "Telefonunla tara: günlük bağlantısıyla yeni bir GitHub issue açılır. Ne olduğunu anlat ve gönder (GitHub hesabı gerekir).", "Rapor yayınlanamadı. Bağlantını kontrol edip tekrar dene.", "30 gün herkese açık günlük:", "Kapat"),
        "ru" to listOf("Опубликовать на GitHub", "Опубликовать", "Отмена", "Отчёт будет опубликован на dpaste.com: любой, у кого есть ссылка, сможет читать его 30 дней. Ключи, пароли, частные адреса серверов, IP-адреса и e-mail предварительно удаляются.", "Загрузка отчёта…", "Отсканируйте телефоном: откроется новый issue на GitHub со ссылкой на лог. Опишите, что произошло, и отправьте (нужен аккаунт GitHub).", "Не удалось опубликовать отчёт. Проверьте подключение и повторите попытку.", "Публичный лог на 30 дней:", "Закрыть"),
        "uk" to listOf("Опублікувати на GitHub", "Опублікувати", "Скасувати", "Звіт буде опубліковано на dpaste.com: будь-хто з посиланням зможе читати його 30 днів. Ключі, паролі, приватні адреси серверів, IP-адреси та e-mail попередньо видаляються.", "Завантаження звіту…", "Скануйте телефоном: відкриється новий issue на GitHub із посиланням на лог. Опишіть, що сталося, і надішліть (потрібен обліковий запис GitHub).", "Не вдалося опублікувати звіт. Перевірте підключення та повторіть спробу.", "Публічний лог на 30 днів:", "Закрити"),
        "sv" to listOf("Publicera på GitHub", "Publicera", "Avbryt", "Rapporten publiceras på dpaste.com: alla med länken kan läsa den i 30 dagar. Nycklar, lösenord, privata serveradresser samt IP- och e-postadresser tas bort först.", "Laddar upp rapporten…", "Skanna med mobilen: det öppnas ett nytt GitHub-ärende med länken till loggen. Beskriv vad som hände och skicka in det (GitHub-konto krävs).", "Det gick inte att publicera rapporten. Kontrollera anslutningen och försök igen.", "Offentlig logg i 30 dagar:", "Stäng"),
        "da" to listOf("Udgiv på GitHub", "Udgiv", "Annuller", "Rapporten udgives på dpaste.com: alle med linket kan læse den i 30 dage. Nøgler, adgangskoder, private serveradresser, IP- og e-mailadresser fjernes først.", "Uploader rapporten…", "Scan med din telefon: den åbner en ny GitHub-issue med linket til loggen. Beskriv, hvad der skete, og send den (kræver en GitHub-konto).", "Rapporten kunne ikke udgives. Tjek forbindelsen, og prøv igen.", "Offentlig log i 30 dage:", "Luk"),
        "nb" to listOf("Publiser på GitHub", "Publiser", "Avbryt", "Rapporten publiseres på dpaste.com: alle med lenken kan lese den i 30 dager. Nøkler, passord, private serveradresser, IP- og e-postadresser fjernes først.", "Laster opp rapporten…", "Skann med telefonen: den åpner en ny GitHub-issue med lenken til loggen. Beskriv hva som skjedde og send den inn (krever GitHub-konto).", "Kunne ikke publisere rapporten. Sjekk tilkoblingen og prøv igjen.", "Offentlig logg i 30 dager:", "Lukk"),
        "cs" to listOf("Zveřejnit na GitHubu", "Zveřejnit", "Zrušit", "Hlášení bude zveřejněno na dpaste.com: kdokoli s odkazem si ho může přečíst po dobu 30 dní. Klíče, hesla, soukromé adresy serverů, adresy IP a e-maily se předem odstraní.", "Nahrávání hlášení…", "Naskenujte telefonem: otevře se nový GitHub issue s odkazem na log. Popište, co se stalo, a odešlete ho (je potřeba účet GitHub).", "Hlášení se nepodařilo zveřejnit. Zkontrolujte připojení a zkuste to znovu.", "Veřejný log na 30 dní:", "Zavřít"),
        "sk" to listOf("Zverejniť na GitHube", "Zverejniť", "Zrušiť", "Hlásenie sa zverejní na dpaste.com: ktokoľvek s odkazom si ho môže prečítať 30 dní. Kľúče, heslá, súkromné adresy serverov, adresy IP a e-maily sa predtým odstránia.", "Nahrávanie hlásenia…", "Naskenujte telefónom: otvorí sa nový GitHub issue s odkazom na log. Opíšte, čo sa stalo, a odošlite ho (vyžaduje sa účet GitHub).", "Hlásenie sa nepodarilo zverejniť. Skontrolujte pripojenie a skúste to znova.", "Verejný log na 30 dní:", "Zavrieť"),
        "sl" to listOf("Objavi na GitHubu", "Objavi", "Prekliči", "Poročilo bo objavljeno na dpaste.com: kdor ima povezavo, ga lahko bere 30 dni. Ključi, gesla, zasebni naslovi strežnikov, naslovi IP in e-pošte se prej odstranijo.", "Nalaganje poročila…", "Skeniraj s telefonom: odprlo se bo novo vprašanje (issue) na GitHubu s povezavo do dnevnika. Opiši, kaj se je zgodilo, in ga pošlji (potreben je račun GitHub).", "Poročila ni bilo mogoče objaviti. Preveri povezavo in poskusi znova.", "Javni dnevnik za 30 dni:", "Zapri"),
        "hu" to listOf("Közzététel a GitHubon", "Közzététel", "Mégse", "A jelentés a dpaste.com oldalon lesz közzétéve: a hivatkozással bárki elolvashatja 30 napig. A kulcsokat, jelszavakat, privát szervercímeket, IP- és e-mail-címeket előtte eltávolítjuk.", "Jelentés feltöltése…", "Olvasd be a telefonoddal: új GitHub issue nyílik meg a napló hivatkozásával. Írd le, mi történt, és küldd el (GitHub-fiók szükséges).", "A jelentést nem sikerült közzétenni. Ellenőrizd a kapcsolatot, és próbáld újra.", "Nyilvános napló 30 napig:", "Bezárás"),
        "lt" to listOf("Paskelbti GitHub", "Paskelbti", "Atšaukti", "Ataskaita bus paskelbta dpaste.com: bet kas, turintis nuorodą, galės ją skaityti 30 dienų. Raktai, slaptažodžiai, privatūs serverių adresai, IP ir el. pašto adresai pirmiausia pašalinami.", "Įkeliama ataskaita…", "Nuskaitykite telefonu: atsidarys nauja GitHub problema su žurnalo nuoroda. Aprašykite, kas nutiko, ir pateikite (reikia GitHub paskyros).", "Nepavyko paskelbti ataskaitos. Patikrinkite ryšį ir bandykite dar kartą.", "Viešas žurnalas 30 dienų:", "Uždaryti"),
        "bs" to listOf("Objavi na GitHubu", "Objavi", "Otkaži", "Izvještaj će biti objavljen na dpaste.com: svako s linkom može ga čitati 30 dana. Ključevi, lozinke, privatne adrese servera, IP i e-mail adrese prethodno se uklanjaju.", "Otpremanje izvještaja…", "Skeniraj telefonom: otvorit će se novi GitHub issue s linkom na zapisnik. Opiši šta se desilo i pošalji ga (potreban je GitHub račun).", "Izvještaj nije moguće objaviti. Provjeri vezu i pokušaj ponovo.", "Javni zapisnik 30 dana:", "Zatvori"),
        "sr" to listOf("Objavi na GitHubu", "Objavi", "Otkaži", "Izveštaj će biti objavljen na dpaste.com: svako ko ima link može ga čitati 30 dana. Ključevi, lozinke, privatne adrese servera, IP i e-mail adrese prethodno se uklanjaju.", "Otpremanje izveštaja…", "Skeniraj telefonom: otvoriće se novi GitHub issue sa linkom ka logu. Opiši šta se desilo i pošalji ga (potreban je GitHub nalog).", "Izveštaj nije moguće objaviti. Proveri vezu i pokušaj ponovo.", "Javni log 30 dana:", "Zatvori"),
        "bg" to listOf("Публикуване в GitHub", "Публикувай", "Отказ", "Отчетът ще бъде публикуван в dpaste.com: всеки с връзката може да го чете 30 дни. Ключовете, паролите, личните адреси на сървъри, IP и e-mail адресите се премахват предварително.", "Качване на отчета…", "Сканирай с телефона: ще се отвори нов проблем в GitHub с връзката към журнала. Опиши какво се е случило и го изпрати (нужен е GitHub акаунт).", "Отчетът не можа да бъде публикуван. Провери връзката и опитай отново.", "Публичен журнал за 30 дни:", "Затвори"),
        "el" to listOf("Δημοσίευση στο GitHub", "Δημοσίευση", "Ακύρωση", "Η αναφορά θα δημοσιευτεί στο dpaste.com: οποιοσδήποτε έχει τον σύνδεσμο μπορεί να τη διαβάσει για 30 ημέρες. Πρώτα αφαιρούνται κλειδιά, κωδικοί, ιδιωτικές διευθύνσεις διακομιστών, διευθύνσεις IP και e-mail.", "Μεταφόρτωση της αναφοράς…", "Σάρωσε με το κινητό σου: ανοίγει νέο GitHub issue με τον σύνδεσμο του αρχείου καταγραφής. Περίγραψε τι συνέβη και υπέβαλέ το (απαιτείται λογαριασμός GitHub).", "Δεν ήταν δυνατή η δημοσίευση της αναφοράς. Έλεγξε τη σύνδεση και δοκίμασε ξανά.", "Δημόσιο αρχείο καταγραφής για 30 ημέρες:", "Κλείσιμο"),
        "in" to listOf("Publikasikan di GitHub", "Publikasikan", "Batal", "Laporan akan dipublikasikan di dpaste.com: siapa pun yang memiliki tautan dapat membacanya selama 30 hari. Kunci, kata sandi, alamat server pribadi, alamat IP dan e-mail dihapus terlebih dahulu.", "Mengunggah laporan…", "Pindai dengan ponselmu: akan terbuka issue GitHub baru berisi tautan log. Jelaskan apa yang terjadi lalu kirim (perlu akun GitHub).", "Laporan tidak dapat dipublikasikan. Periksa koneksi lalu coba lagi.", "Log publik selama 30 hari:", "Tutup"),
        "vi" to listOf("Đăng lên GitHub", "Đăng", "Hủy", "Báo cáo sẽ được đăng trên dpaste.com: bất kỳ ai có liên kết đều đọc được trong 30 ngày. Khóa, mật khẩu, địa chỉ máy chủ riêng, địa chỉ IP và e-mail sẽ được xóa trước.", "Đang tải báo cáo lên…", "Quét bằng điện thoại: sẽ mở một issue GitHub mới kèm liên kết nhật ký. Hãy mô tả sự việc rồi gửi đi (cần tài khoản GitHub).", "Không thể đăng báo cáo. Hãy kiểm tra kết nối và thử lại.", "Nhật ký công khai trong 30 ngày:", "Đóng"),
        "ja" to listOf("GitHubに公開", "公開", "キャンセル", "レポートはdpaste.comに公開され、リンクを知っている人は誰でも30日間読めます。キー、パスワード、プライベートなサーバーアドレス、IPアドレス、メールアドレスは事前に削除されます。", "レポートをアップロード中…", "スマートフォンでスキャンしてください。ログのリンク付きで新しいGitHub issueが開きます。状況を記入して送信してください（GitHubアカウントが必要です）。", "レポートを公開できませんでした。接続を確認して、もう一度お試しください。", "30日間公開されるログ:", "閉じる"),
        "ar" to listOf("النشر على GitHub", "نشر", "إلغاء", "سيُنشر التقرير على dpaste.com: يمكن لأي شخص لديه الرابط قراءته لمدة 30 يومًا. تتم إزالة المفاتيح وكلمات المرور وعناوين الخوادم الخاصة وعناوين IP والبريد الإلكتروني أولًا.", "جارٍ رفع التقرير…", "امسح الرمز بهاتفك: سيفتح مشكلة جديدة على GitHub مع رابط السجل. صف ما حدث وأرسلها (يلزم حساب GitHub).", "تعذّر نشر التقرير. تحقق من الاتصال وحاول مرة أخرى.", "السجل متاح للجميع لمدة 30 يومًا:", "إغلاق"),
        "zh" to listOf("发布到 GitHub", "发布", "取消", "报告将发布在 dpaste.com：任何拿到链接的人都可以在 30 天内查看。密钥、密码、私有服务器地址、IP 和电子邮件地址会先被移除。", "正在上传报告…", "用手机扫描：会打开带有日志链接的新 GitHub issue。请描述发生的情况并提交（需要 GitHub 账号）。", "无法发布报告。请检查网络连接后重试。", "公开日志，保留 30 天：", "关闭"),
        "zh-TW" to listOf("發布到 GitHub", "發布", "取消", "報告將發布在 dpaste.com：任何拿到連結的人都可以在 30 天內檢視。金鑰、密碼、私人伺服器位址、IP 和電子郵件位址會先被移除。", "正在上傳報告…", "用手機掃描：會開啟附有記錄檔連結的新 GitHub issue。請描述發生的情況並送出（需要 GitHub 帳號）。", "無法發布報告。請檢查網路連線後再試一次。", "公開記錄檔，保留 30 天：", "關閉"),
    )

    // Casa (2026-12-26): "Restart" in the stuck dialog when SDL is RESUMED and the C thread is stuck for good.
    private val EN3 = listOf("Restart")

    private val T3 = mapOf(
        "es" to listOf("Reiniciar"),
        "fr" to listOf("Redémarrer"),
        "de" to listOf("Neu starten"),
        "nl" to listOf("Opnieuw starten"),
        "pl" to listOf("Uruchom ponownie"),
        "ro" to listOf("Repornește"),
        "tr" to listOf("Yeniden başlat"),
        "ru" to listOf("Перезапустить"),
        "uk" to listOf("Перезапустити"),
        "sv" to listOf("Starta om"),
        "da" to listOf("Genstart"),
        "nb" to listOf("Start på nytt"),
        "cs" to listOf("Restartovat"),
        "sk" to listOf("Reštartovať"),
        "sl" to listOf("Znova zaženi"),
        "hu" to listOf("Újraindítás"),
        "lt" to listOf("Paleisti iš naujo"),
        "bs" to listOf("Ponovo pokreni"),
        "sr" to listOf("Ponovo pokreni"),
        "bg" to listOf("Рестартирай"),
        "el" to listOf("Επανεκκίνηση"),
        "in" to listOf("Mulai ulang"),
        "vi" to listOf("Khởi động lại"),
        "ja" to listOf("再起動"),
        "ar" to listOf("إعادة التشغيل"),
        "zh" to listOf("重新启动"),
        "zh-TW" to listOf("重新啟動"),
    )

    fun de(en: String, l: Locale = Locale.getDefault()): String {
        val i = EN.indexOf(en)
        val i2 = EN2.indexOf(en)
        val i3 = EN3.indexOf(en)
        if (i < 0 && i2 < 0 && i3 < 0) return en
        val cod = when (val c = l.language) {
            "no", "nn" -> "nb"
            "id" -> "in"
            "hr" -> "bs"
            "zh" -> if (l.script == "Hant" || l.country in setOf("TW", "HK", "MO")) "zh-TW" else "zh"
            else -> c
        }
        return (if (i >= 0) T[cod]?.getOrNull(i) else if (i2 >= 0) T2[cod]?.getOrNull(i2) else T3[cod]?.getOrNull(i3)) ?: en
    }
}
