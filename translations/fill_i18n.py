#!/usr/bin/env python3
"""Fill the av1rec .ts files with translations for the 10 supported languages."""
import xml.etree.ElementTree as ET

LANGS = ["es", "zh", "ru", "de", "ja", "pt", "fr", "pl", "it", "ro"]

# english source string -> {lang: translation}
TR = {
    "AV1 Screen Recorder": {
        "es": "Grabadora de pantalla AV1", "zh": "AV1 屏幕录制器", "ru": "AV1-запись экрана",
        "de": "AV1-Bildschirmaufnahme", "ja": "AV1画面レコーダー", "pt": "Gravador de tela AV1",
        "fr": "Enregistreur d'écran AV1", "pl": "Nagrywanie ekranu AV1",
        "it": "Registrazione schermo AV1", "ro": "Înregistrator de ecran AV1"},
    "Record region…": {
        "es": "Grabar región…", "zh": "录制区域…", "ru": "Запись области…",
        "de": "Bereich aufnehmen…", "ja": "領域を録画…", "pt": "Gravar região…",
        "fr": "Enregistrer la zone…", "pl": "Nagraj obszar…",
        "it": "Registra area…", "ro": "Înregistrează zona…"},
    "No region selected": {
        "es": "Ninguna región seleccionada", "zh": "未选择区域", "ru": "Область не выбрана",
        "de": "Kein Bereich ausgewählt", "ja": "領域が選択されていません",
        "pt": "Nenhuma região selecionada", "fr": "Aucune zone sélectionnée",
        "pl": "Nie wybrano obszaru", "it": "Nessuna area selezionata",
        "ro": "Nicio zonă selectată"},
    "SVT-AV1 CRF: lower = better quality, bigger file": {
        "es": "CRF de SVT-AV1: menor = mejor calidad, archivo mayor",
        "zh": "SVT-AV1 CRF：越低质量越好，文件越大",
        "ru": "CRF SVT-AV1: ниже = лучше качество, больше файл",
        "de": "SVT-AV1-CRF: niedriger = bessere Qualität, größere Datei",
        "ja": "SVT-AV1 CRF：低いほど高品質で、ファイルは大きくなります",
        "pt": "CRF do SVT-AV1: menor = melhor qualidade, arquivo maior",
        "fr": "CRF SVT-AV1 : plus bas = meilleure qualité, fichier plus gros",
        "pl": "CRF SVT-AV1: niższy = lepsza jakość, większy plik",
        "it": "CRF SVT-AV1: più basso = migliore qualità, file più grande",
        "ro": "CRF SVT-AV1: mai mic = calitate mai bună, fișier mai mare"},
    "Desktop audio": {
        "es": "Audio del escritorio", "zh": "桌面音频", "ru": "Звук рабочего стола",
        "de": "Desktop-Audio", "ja": "デスクトップ音声", "pt": "Áudio da área de trabalho",
        "fr": "Audio du bureau", "pl": "Dźwięk pulpitu", "it": "Audio del desktop",
        "ro": "Audio desktopului"},
    "Record": {
        "es": "Grabar", "zh": "录制", "ru": "Запись", "de": "Aufnehmen",
        "ja": "録画", "pt": "Gravar", "fr": "Enregistrer", "pl": "Nagrywaj",
        "it": "Registra", "ro": "Înregistrează"},
    "⬤ Record full desktop": {
        "es": "⬤ Grabar escritorio completo", "zh": "⬤ 录制整个桌面",
        "ru": "⬤ Запись всего рабочего стола", "de": "⬤ Ganzen Bildschirm aufnehmen",
        "ja": "⬤ デスクトップ全体を録画", "pt": "⬤ Gravar a área de trabalho inteira",
        "fr": "⬤ Enregistrer tout le bureau", "pl": "⬤ Nagryj cały pulpit",
        "it": "⬤ Registra desktop intero", "ro": "⬤ Înregistrează tot desktopul"},
    "Record the whole screen, no region selection": {
        "es": "Graba toda la pantalla, sin selección de región",
        "zh": "录制整个屏幕，无需选择区域",
        "ru": "Записать весь экран без выбора области",
        "de": "Gesamten Bildschirm aufnehmen, ohne Bereichsauswahl",
        "ja": "領域選択なしで画面全体を録画",
        "pt": "Grava a tela inteira, sem seleção de região",
        "fr": "Enregistre tout l'écran, sans sélection de zone",
        "pl": "Nagraj cały ekran bez wyboru obszaru",
        "it": "Registra l'intero desktop, senza selezione dell'area",
        "ro": "Înregistrează tot ecranul, fără selectare de zonă"},
    " Region: ": {
        "es": " Región: ", "zh": " 区域： ", "ru": " Область: ", "de": " Bereich: ",
        "ja": " 領域： ", "pt": " Região: ", "fr": " Zone : ", "pl": " Obszar: ",
        "it": " Area: ", "ro": " Zona: "},
    " FPS: ": {l: " FPS: " for l in LANGS},
    "  CRF: ": {l: "  CRF: " for l in LANGS},
    "Ready": {
        "es": "Listo", "zh": "就绪", "ru": "Готово", "de": "Bereit",
        "ja": "準備完了", "pt": "Pronto", "fr": "Prêt", "pl": "Gotowe",
        "it": "Pronto", "ro": "Pregătit"},
    "Live preview": {
        "es": "Vista previa en vivo", "zh": "实时预览", "ru": "Живое превью",
        "de": "Live-Vorschau", "ja": "ライブプレビュー",
        "pt": "Pré-visualização ao vivo", "fr": "Aperçu en direct",
        "pl": "Podgląd na żywo", "it": "Anteprima dal vivo",
        "ro": "Previzualizare în direct"},
    "Drag on the screen to select the region to record…": {
        "es": "Arrastra en la pantalla para seleccionar la región a grabar…",
        "zh": "在屏幕上拖动以选择要录制的区域…",
        "ru": "Перетащите на экране, чтобы выбрать область записи…",
        "de": "Ziehen Sie auf dem Bildschirm, um den aufzunehmenden Bereich zu wählen…",
        "ja": "ドラッグして録画する領域を選択…",
        "pt": "Arraste na tela para selecionar a região a gravar…",
        "fr": "Faites glisser sur l'écran pour sélectionner la zone à enregistrer…",
        "pl": "Przeciągnij na ekranie, aby wybrać obszar nagrania…",
        "it": "Trascina sullo schermo per selezionare l'area da registrare…",
        "ro": "Trage pe ecran pentru a selecta zona de înregistrat…"},
    "Region: %1 × %2 on %3": {
        "es": "Región: %1 × %2 en %3", "zh": "区域：%1 × %2，位于 %3",
        "ru": "Область: %1 × %2 на %3", "de": "Bereich: %1 × %2 auf %3",
        "ja": "領域：%1 × %2（%3）", "pt": "Região: %1 × %2 em %3",
        "fr": "Zone : %1 × %2 sur %3", "pl": "Obszar: %1 × %2 na %3",
        "it": "Area: %1 × %2 su %3", "ro": "Zonă: %1 × %2 pe %3"},
    "Region selection cancelled": {
        "es": "Selección de región cancelada", "zh": "已取消选择区域",
        "ru": "Выбор области отменён", "de": "Bereichsauswahl abgebrochen",
        "ja": "領域の選択をキャンセルしました", "pt": "Seleção de região cancelada",
        "fr": "Sélection de zone annulée", "pl": "Anulowano wybór obszaru",
        "it": "Selezione dell'area annullata", "ro": "Selectare anulate"},
    "Select a region first (button “Record region…”).": {
        "es": "Selecciona primero una región (botón “Grabar región…”).",
        "zh": "请先选择区域（“录制区域…”按钮）。",
        "ru": "Сначала выберите область (кнопка «Запись области»).",
        "de": "Wählen Sie zuerst einen Bereich (Schaltfläche „Bereich aufnehmen“).",
        "ja": "まず領域を選択してください（「領域を録画…」ボタン）。",
        "pt": "Selecione primeiro uma região (botão “Gravar região…”).",
        "fr": "Sélectionnez d'abord une zone (bouton « Enregistrer la zone… »).",
        "pl": "Najpierw wybierz obszar (przycisk „Nagraj obszar…”).",
        "it": "Seleziona prima un'area (pulsante “Registra area…”).",
        "ro": "Selectează mai întâi o zonă (butonul „Înregistrează zona…”)."},
    "Starting capture… (accept the screen-sharing prompt if KDE asks)": {
        "es": "Iniciando captura… (acepta el diálogo de compartir pantalla si KDE lo pide)",
        "zh": "开始捕获…（如果 KDE 询问，请允许屏幕共享）",
        "ru": "Запуск захвата… (подтвердите показ экрана, если спросит KDE)",
        "de": "Aufnahme startet… (Bildschirmfreigabe bestätigen, falls KDE fragt)",
        "ja": "キャプチャ開始…（KDE が尋ねたら画面共有を承認）",
        "pt": "Iniciando captura… (aceite o diálogo de compartilhamento de tela se o KDE pedir)",
        "fr": "Démarrage de la capture… (acceptez la demande de partage d'écran si KDE la pose)",
        "pl": "Uruchamianie przechwytywania… (zatwierdź udostępnianie ekranu, jeśli zapyta KDE)",
        "it": "Avvio della cattura… (accetti la richiesta di condivisione dello schermo se la chiede KDE)",
        "ro": "Se începe captarea… (acceptă promptul de partajare a ecranului dacă îl cere KDE)"},
    "Save recording as": {
        "es": "Guardar grabación como", "zh": "保存录制为", "ru": "Сохранить запись как",
        "de": "Aufnahme speichern unter", "ja": "録画の保存先",
        "pt": "Salvar gravação como", "fr": "Enregistrer l'enregistrement sous",
        "pl": "Zapisz nagranie jako", "it": "Salva la registrazione come",
        "ro": "Salvare înregistrare ca"},
    "WebM (*.webm);;Matroska (*.mkv);;All files (*)": {
        "es": "WebM (*.webm);;Matroska (*.mkv);;Todos los archivos (*)",
        "zh": "WebM (*.webm)；;Matroska (*.mkv)；;所有文件 (*)",
        "ru": "WebM (*.webm);;Matroska (*.mkv);;Все файлы (*)",
        "de": "WebM (*.webm);;Matroska (*.mkv);;Alle Dateien (*)",
        "ja": "WebM (*.webm);;Matroska (*.mkv);;すべてのファイル (*)",
        "pt": "WebM (*.webm);;Matroska (*.mkv);;Todos os arquivos (*)",
        "fr": "WebM (*.webm);;Matroska (*.mkv);;Tous les fichiers (*)",
        "pl": "WebM (*.webm);;Matroska (*.mkv);;Wszystkie pliki (*)",
        "it": "WebM (*.webm);;Matroska (*.mkv);;Tutti i file (*)",
        "ro": "WebM (*.webm);;Matroska (*.mkv);;Toate fișierele (*)"},
    "Stop": {
        "es": "Parar", "zh": "停止", "ru": "Стоп", "de": "Stopp",
        "ja": "停止", "pt": "Parar", "fr": "Arrêter", "pl": "Stop",
        "it": "Stop", "ro": "Stop"},
    "Recording… click Stop when done": {
        "es": "Grabando… pulsa Parar al terminar",
        "zh": "录制中…完成后点击停止",
        "ru": "Идёт запись… нажмите «Стоп» по окончании",
        "de": "Aufnahme läuft… zum Beenden „Stopp“ klicken",
        "ja": "録画中… 終了したら「停止」をクリック",
        "pt": "Gravando… clique em Parar ao terminar",
        "fr": "Enregistrement… cliquez sur Arrêter une fois terminé",
        "pl": "Nagrywanie… po zakończeniu kliknij Stop",
        "it": "Registrazione… fai clic su Stop al termine",
        "ro": "Se înregistrează… apasă Stop la final"},
    "Saved": {
        "es": "Guardado", "zh": "已保存", "ru": "Сохранено", "de": "Gespeichert",
        "ja": "保存しました", "pt": "Salvo", "fr": "Enregistré", "pl": "Zapisano",
        "it": "Salvato", "ro": "Salvat"},
    "ffmpeg exited with code %1": {
        "es": "ffmpeg terminó con código %1", "zh": "ffmpeg 以代码 %1 退出",
        "ru": "ffmpeg завершился с кодом %1", "de": "ffmpeg beendete mit Code %1",
        "ja": "ffmpeg がコード %1 で終了しました",
        "pt": "ffmpeg terminou com código %1",
        "fr": "ffmpeg s'est terminé avec le code %1",
        "pl": "ffmpeg zakończył się z kodem %1",
        "it": "ffmpeg è uscito con codice %1",
        "ro": "ffmpeg a ieșit cu codul %1"},
    "Screen capture error: %1": {
        "es": "Error de captura de pantalla: %1", "zh": "屏幕捕获错误：%1",
        "ru": "Ошибка захвата экрана: %1", "de": "Fehler bei der Bildschirmaufnahme: %1",
        "ja": "画面キャプチャエラー：%1", "pt": "Erro de captura de tela: %1",
        "fr": "Erreur de capture d'écran : %1", "pl": "Błąd przechwytywania ekranu: %1",
        "it": "Errore di cattura dello schermo: %1", "ro": "Eroare de captare a ecranului: %1"},
    "Could not create the capture fifo.": {
        "es": "No se pudo crear la fifo de captura.",
        "zh": "无法创建捕获 fifo。", "ru": "Не удалось создать fifo захвата.",
        "de": "Die Capture-FIFO konnte nicht erstellt werden.",
        "ja": "キャプチャ FIFO を作成できませんでした。",
        "pt": "Não foi possível criar a fifo de captura.",
        "fr": "Impossible de créer le fifo de capture.",
        "pl": "Nie udało się utworzyć fifo przechwytywania.",
        "it": "Impossibile creare il fifo di cattura.",
        "ro": "Nu s-a putut crea fifo-ul de captare."},
    "Could not start ffmpeg. Is it installed?": {
        "es": "No se pudo iniciar ffmpeg. ¿Está instalado?",
        "zh": "无法启动 ffmpeg。是否已安装？",
        "ru": "Не удалось запустить ffmpeg. Он установлен?",
        "de": "ffmpeg konnte nicht gestartet werden. Ist es installiert?",
        "ja": "ffmpeg を起動できませんでした。インストールされていますか？",
        "pt": "Não foi possível iniciar o ffmpeg. Ele está instalado?",
        "fr": "Impossible de démarrer ffmpeg. Est-il installé ?",
        "pl": "Nie udało się uruchomić ffmpeg. Czy jest zainstalowany?",
        "it": "Impossibile avviare ffmpeg. È installato?",
        "ro": "Nu s-a putut porni ffmpeg. Este instalat?"},
    "Could not open the capture fifo.": {
        "es": "No se pudo abrir la fifo de captura.",
        "zh": "无法打开捕获 fifo。", "ru": "Не удалось открыть fifo захвата.",
        "de": "Die Capture-FIFO konnte nicht geöffnet werden.",
        "ja": "キャプチャ FIFO を開けませんでした。",
        "pt": "Não foi possível abrir a fifo de captura.",
        "fr": "Impossible d'ouvrir le fifo de capture.",
        "pl": "Nie udało się otworzyć fifo przechwytywania.",
        "it": "Impossibile aprire il fifo di cattura.",
        "ro": "Nu s-a putut deschide fifo-ul de captare."},
    "Selected region is outside the captured screen.": {
        "es": "La región seleccionada está fuera de la pantalla capturada.",
        "zh": "所选区域在捕获屏幕之外。",
        "ru": "Выбранная область вне захватываемого экрана.",
        "de": "Der gewählte Bereich liegt außerhalb des erfassten Bildschirms.",
        "ja": "選択した領域はキャプチャ画面の外です。",
        "pt": "A região selecionada está fora da tela capturada.",
        "fr": "La zone sélectionnée est hors de l'écran capturé.",
        "pl": "Wybrany obszar jest poza przechwytywanym ekranem.",
        "it": "L'area selezionata è fuori dallo schermo catturato.",
        "ro": "Zona selectată este în afara ecranului capturat."},
    "Lost the connection to the encoder (fifo write error).": {
        "es": "Se perdió la conexión con el codificador (error de escritura en la fifo).",
        "zh": "与编码器失去连接（fifo 写入错误）。",
        "ru": "Потеряно соединение с кодировщиком (ошибка записи fifo).",
        "de": "Verbindung zum Encoder verloren (FIFO-Schreibfehler).",
        "ja": "エンコーダとの接続が失われました（FIFO 書き込みエラー）。",
        "pt": "A conexão com o codificador foi perdida (erro de escrita na fifo).",
        "fr": "Connexion perdue avec l'encodeur (erreur d'écriture du fifo).",
        "pl": "Utracono połączenie z enkoderem (błąd zapisu fifo).",
        "it": "Connessione all'encoder persa (errore di scrittura del fifo).",
        "ro": "Conexiunea la encoder pierdută (eroare de scriere în fifo)."},
    "Drag to select the region to record  ·  Enter to accept  ·  Esc to cancel": {
        "es": "Arrastra para seleccionar la región a grabar  ·  Enter para aceptar  ·  Esc para cancelar",
        "zh": "拖动选择要录制的区域  ·  Enter 确认  ·  Esc 取消",
        "ru": "Перетащите для выбора области записи  ·  Enter — подтвердить  ·  Esc — отмена",
        "de": "Ziehen, um den Bereich auszuwählen  ·  Enter zum Bestätigen  ·  Esc zum Abbrechen",
        "ja": "ドラッグで録画領域を選択  ·  Enter で確定  ·  Esc でキャンセル",
        "pt": "Arraste para selecionar a região a gravar  ·  Enter para aceitar  ·  Esc para cancelar",
        "fr": "Faites glisser pour sélectionner la zone  ·  Entrée pour valider  ·  Échap pour annuler",
        "pl": "Przeciągnij, aby wybrać obszar  ·  Enter zatwierdza  ·  Esc anuluje",
        "it": "Trascina per selezionare l'area  ·  Invio per confermare  ·  Esc per annullare",
        "ro": "Trage pentru a selecta zona  ·  Enter acceptă  ·  Esc anulează"},
}

for lang in LANGS:
    path = f"translations/av1rec_{lang}.ts"
    tree = ET.parse(path)
    root = tree.getroot()
    filled = 0
    missing = []
    for msg in root.iter("message"):
        src_el = msg.find("source")
        src = src_el.text if src_el is not None else ""
        if src in TR:
            tr_el = msg.find("translation")
            if tr_el is None:
                tr_el = ET.SubElement(msg, "translation")
            tr_el.text = TR[src][lang]
            if "type" in tr_el.attrib:
                del tr_el.attrib["type"]
            filled += 1
        else:
            missing.append(src)
    tree.write(path, encoding="utf-8", xml_declaration=True)
    print(f"{lang}: filled={filled} missing={missing}")