#include "translations.hpp"

#include <algorithm>
#include <string>
#include <unordered_map>

namespace
{
// clang-format off
constexpr auto kTranslations = std::to_array<launcher::TranslatedText>({
// The window.
{"Convert a Crusader Kings III save into a Europa Universalis V mod",
 "Convertir une partie de Crusader Kings III en mod pour EU5",
 "Crusader-Kings-III-Spielstand in eine EU5-Mod umwandeln",
 "Convierte una partida de Crusader Kings III en un mod de EU5",
 "Превратить сохранение Crusader Kings III в мод для Europa Universalis V",
 "Zamień zapis z Crusader Kings III w mod do Europa Universalis V"},
{"Dark mode", "Mode sombre", "Dunkel", "Modo oscuro", "Тёмная тема", "Tryb ciemny"},
{"Light mode", "Mode clair", "Hell", "Modo claro", "Светлая тема", "Tryb jasny"},
{"Built on Paradox Game Converters' CK3toEU5, but not made or supported by them.",
 "Basé sur CK3toEU5 de Paradox Game Converters, mais ni créé ni pris en charge par eux.",
 "Baut auf CK3toEU5 von Paradox Game Converters auf, wird aber nicht von ihnen entwickelt oder betreut.",
 "Basado en CK3toEU5 de Paradox Game Converters, pero ellos no lo hacen ni le dan soporte.",
 "Основано на CK3toEU5 от Paradox Game Converters, но сделано не ими и ими не поддерживается.",
 "Oparty na CK3toEU5 od Paradox Game Converters, ale nie jest przez nich tworzony ani wspierany."},
{"A new version is available: {}.", "Une nouvelle version est disponible : {}.", "Eine neue Version ist verfügbar: {}.",
 "Hay una versión nueva: {}.", "Доступна новая версия: {}.", "Dostępna jest nowa wersja: {}."},
{"Download it", "La télécharger", "Herunterladen", "Descargarla", "Скачать", "Pobierz"},
{"1. Your Crusader Kings III save", "1. Votre partie de Crusader Kings III", "1. Dein Crusader-Kings-III-Spielstand",
 "1. Tu partida de Crusader Kings III", "1. Ваше сохранение Crusader Kings III", "1. Twój zapis z Crusader Kings III"},
{"Browse...", "Parcourir...", "Suchen...", "Examinar...", "Обзор...", "Przeglądaj..."},
{"EU5 starts on 1 April 1337, so a campaign played to around then fits best, but any save works.",
 "EU5 commence le 1er avril 1337 : une partie jouée jusque-là convient le mieux, mais toutes marchent.",
 "EU5 beginnt am 1. April 1337. Ein bis dahin gespielter Spielstand passt am besten, aber jeder geht.",
 "EU5 empieza el 1 de abril de 1337: lo ideal es una partida jugada hasta entonces, pero vale cualquiera.",
 "EU5 начинается 1 апреля 1337 года: лучше всего партия, доигранная до этих лет, но подойдёт любая.",
 "EU5 zaczyna się 1 kwietnia 1337, więc najlepiej pasuje gra doprowadzona do tego czasu, ale działa każda."},
{"2. Game folders (found automatically)", "2. Dossiers des jeux (trouvés automatiquement)", "2. Spielordner (automatisch gefunden)",
 "2. Carpetas de los juegos (se encuentran solas)", "2. Папки игр (находятся автоматически)", "2. Foldery gier (znajdowane automatycznie)"},
{"Crusader Kings III install", "Installation de Crusader Kings III", "Crusader Kings III: Installation",
 "Instalación de Crusader Kings III", "Crusader Kings III: игра", "Crusader Kings III: instalacja"},
{"Crusader Kings III documents", "Documents de Crusader Kings III", "Crusader Kings III: Dokumente",
 "Documentos de Crusader Kings III", "Crusader Kings III: документы", "Crusader Kings III: dokumenty"},
{"Europa Universalis V install", "Installation d'Europa Universalis V", "Europa Universalis V: Installation",
 "Instalación de Europa Universalis V", "Europa Universalis V: игра", "Europa Universalis V: instalacja"},
{"Europa Universalis V mods", "Mods d'Europa Universalis V", "Europa Universalis V: Mods",
 "Mods de Europa Universalis V", "Europa Universalis V: моды", "Europa Universalis V: mody"},
{"Found", "Trouvé", "Gefunden", "Encontrada", "Найдено", "Znaleziono"},
{"Not found", "Introuvable", "Nicht gefunden", "No encontrada", "Не найдено", "Nie znaleziono"},
{"Will be created", "Sera créé", "Wird erstellt", "Se creará", "Будет создана", "Zostanie utworzony"},
{"3. Vassals", "3. Vassaux", "3. Vasallen", "3. Vasallos", "3. Вассалы", "3. Wasale"},
{"Only vassal kings become their own countries (big realms stay in one piece)",
 "Seuls les rois vassaux deviennent des pays (les grands royaumes restent entiers)",
 "Nur Vasallenkönige werden eigene Länder (große Reiche bleiben ganz)",
 "Solo los reyes vasallos se vuelven países (los grandes reinos siguen enteros)",
 "Только вассальные короли становятся странами (большие державы остаются целыми)",
 "Tylko królowie-wasale stają się krajami (duże państwa pozostają w całości)"},
{"Dukes and kings become their own countries", "Les ducs et les rois deviennent des pays", "Herzöge und Könige werden eigene Länder",
 "Los duques y los reyes se vuelven países", "Герцоги и короли становятся странами", "Książęta i królowie stają się krajami"},
{"Every vassal becomes its own country", "Chaque vassal devient un pays", "Jeder Vasall wird ein eigenes Land",
 "Cada vasallo se vuelve un país", "Каждый вассал становится страной", "Każdy wasal staje się krajem"},
{"Pick realms...", "Choisir...", "Reiche wählen...", "Elegir reinos...", "Выбрать...", "Wybierz..."},
{"The default: a duke's or count's land belongs to their liege's country.",
 "Par défaut : les terres d'un duc ou d'un comte appartiennent au pays de son suzerain.",
 "Standard: Das Land eines Herzogs oder Grafen gehört zum Land seines Lehnsherrn.",
 "Por defecto: la tierra de un duque o conde pertenece al país de su señor.",
 "По умолчанию: земли герцога или графа принадлежат стране его сюзерена.",
 "Domyślnie: ziemie księcia lub hrabiego należą do kraju jego seniora."},
{"In every realm.", "Dans tous les royaumes.", "In jedem Reich.", "En todos los reinos.", "Во всех державах.", "We wszystkich państwach."},
{"Only in the realms you picked ({}).", "Seulement dans les royaumes choisis ({}).", "Nur in den gewählten Reichen ({}).",
 "Solo en los reinos elegidos ({}).", "Только в выбранных державах ({}).", "Tylko w wybranych państwach ({})."},
{"Thousands of small countries make EU5 slower, and overlords may start over their diplomatic limit.",
 "Des milliers de petits pays ralentissent EU5 et peuvent dépasser la limite diplomatique.",
 "Tausende kleine Länder machen EU5 langsamer und können das Diplomatielimit sprengen.",
 "Miles de países pequeños ralentizan EU5 y pueden superar el límite diplomático.",
 "Тысячи мелких стран замедляют EU5 и могут превысить дипломатический лимит.",
 "Tysiące małych krajów spowalniają EU5 i mogą przekroczyć limit dyplomatyczny."},
{"More, smaller countries; some overlords may start over their diplomatic limit.",
 "Des pays plus nombreux et plus petits ; certains suzerains peuvent dépasser leur limite diplomatique.",
 "Mehr, kleinere Länder; manche Oberherren liegen am Anfang über ihrem Diplomatielimit.",
 "Más países y más pequeños; algunos señores pueden superar su límite diplomático.",
 "Стран больше, но они мельче; у некоторых сюзеренов может быть превышен дипломатический лимит.",
 "Więcej mniejszych krajów; niektórzy seniorzy mogą przekroczyć limit dyplomatyczny."},
{"Holy Roman Empire: make the emperor's vassals its princes, like in EU5 (untick to keep it one country)",
 "Saint-Empire : les vassaux de l'empereur en sont les princes, comme dans EU5 (sinon, un seul pays)",
 "Heiliges Römisches Reich: Vasallen des Kaisers werden Fürsten wie in EU5 (sonst ein einziges Land)",
 "Sacro Imperio: los vasallos del emperador son sus príncipes, como en EU5 (si no, un solo país)",
 "Священная Римская империя: вассалы императора — её князья, как в EU5 (иначе одна страна)",
 "Święte Cesarstwo: wasale cesarza są jego książętami, jak w EU5 (odznacz, by był to jeden kraj)"},
{"4. Mod name and other options", "4. Nom du mod et autres options", "4. Name der Mod und weitere Optionen",
 "4. Nombre del mod y otras opciones", "4. Название мода и другие настройки", "4. Nazwa moda i inne opcje"},
{"Leave empty to name the mod after the save", "Laisser vide pour lui donner le nom de la partie", "Leer lassen, um die Mod nach dem Spielstand zu benennen",
 "Déjalo vacío para usar el nombre de la partida", "Оставьте пустым, чтобы назвать мод по сохранению", "Zostaw puste, by nazwać mod tak jak zapis"},
{"More options...", "Plus d'options...", "Weitere Optionen...", "Más opciones...", "Ещё настройки...", "Więcej opcji..."},
{"Convert", "Convertir", "Umwandeln", "Convertir", "Начать", "Konwertuj"},
{"Choose your save, then press Convert.", "Choisissez votre partie, puis cliquez sur Convertir.", "Wähle deinen Spielstand und klicke auf Umwandeln.",
 "Elige tu partida y pulsa Convertir.", "Выберите сохранение и нажмите «Начать».", "Wybierz zapis i naciśnij Konwertuj."},
{"Open mod folder", "Ouvrir le dossier", "Mod-Ordner öffnen", "Abrir la carpeta", "Открыть папку", "Otwórz folder"},
{"Show every step", "Afficher chaque étape", "Jeden Schritt zeigen", "Mostrar cada paso", "Показывать каждый шаг", "Pokaż każdy krok"},
{"Show every step (technical warnings: {})", "Afficher chaque étape (avertissements techniques : {})", "Jeden Schritt zeigen (technische Warnungen: {})",
 "Mostrar cada paso (avisos técnicos: {})", "Показывать каждый шаг (технических предупреждений: {})", "Pokaż każdy krok (ostrzeżenia techniczne: {})"},
{"Ready. Press Convert.", "Prêt. Cliquez sur Convertir.", "Bereit. Klicke auf Umwandeln.", "Listo. Pulsa Convertir.", "Готово. Нажмите «Начать».", "Gotowe. Naciśnij Konwertuj."},
{"Choose the CK3 save to convert", "Choisissez la partie de CK3 à convertir", "Wähle den CK3-Spielstand", "Elige la partida de CK3", "Выберите сохранение CK3", "Wybierz zapis z CK3"},
{"CK3 saves (*.ck3)", "Parties de CK3 (*.ck3)", "CK3-Spielstände (*.ck3)", "Partidas de CK3 (*.ck3)", "Сохранения CK3 (*.ck3)", "Zapisy z CK3 (*.ck3)"},
{"Choose the folder: {}", "Choisissez le dossier : {}", "Wähle den Ordner: {}", "Elige la carpeta: {}", "Выберите папку: {}", "Wybierz folder: {}"},
// While it works.
{"Converting... this usually takes under a minute.", "Conversion en cours... cela prend en général moins d'une minute.", "Wird umgewandelt... das dauert meist unter einer Minute.",
 "Convirtiendo... suele tardar menos de un minuto.", "Преобразование... обычно это занимает меньше минуты.", "Konwertowanie... zwykle trwa to mniej niż minutę."},
{"Still converting", "Conversion en cours", "Wird noch umgewandelt", "Aún convirtiendo", "Ещё не закончено", "Konwersja trwa"},
{"A conversion is still running. It usually finishes within a minute.", "Une conversion est encore en cours. Elle finit en général en moins d'une minute.",
 "Es läuft noch eine Umwandlung. Sie ist meist in einer Minute fertig.", "Aún hay una conversión en marcha. Suele acabar en menos de un minuto.",
 "Преобразование ещё идёт. Обычно оно занимает меньше минуты.", "Konwersja jeszcze trwa. Zwykle kończy się w ciągu minuty."},
{"Copying the mod into EU5...", "Copie du mod dans EU5...", "Mod wird nach EU5 kopiert...", "Copiando el mod a EU5...", "Мод копируется в EU5...", "Kopiowanie moda do EU5..."},
{"Mod copied to {}", "Mod copié dans {}", "Mod kopiert nach {}", "Mod copiado en {}", "Мод скопирован в {}", "Mod skopiowano do {}"},
{"Done! Your mod is in EU5's mod folder.", "Terminé ! Votre mod est dans le dossier des mods d'EU5.", "Fertig! Deine Mod liegt im Mod-Ordner von EU5.",
 "¡Listo! Tu mod está en la carpeta de mods de EU5.", "Готово! Мод лежит в папке модов EU5.", "Gotowe! Twój mod jest w folderze modów EU5."},
{"Conversion complete", "Conversion terminée", "Umwandlung fertig", "Conversión terminada", "Преобразование завершено", "Konwersja zakończona"},
{"Your mod \"{}\" is ready.\n\nTo play it:\n1. Start Europa Universalis V.\n2. Click the shield icon on the main menu to open Mods & DLCs.\n3. Enable \"{}\" and start a new game.",
 "Votre mod « {} » est prêt.\n\nPour y jouer :\n1. Lancez Europa Universalis V.\n2. Cliquez sur l'icône de bouclier du menu principal pour ouvrir les mods et DLC.\n3. Activez « {} » et commencez une nouvelle partie.",
 "Deine Mod „{}“ ist fertig.\n\nSo spielst du sie:\n1. Starte Europa Universalis V.\n2. Klicke im Hauptmenü auf das Schildsymbol, um Mods und DLCs zu öffnen.\n3. Aktiviere „{}“ und beginne ein neues Spiel.",
 "Tu mod «{}» está listo.\n\nPara jugarlo:\n1. Abre Europa Universalis V.\n2. Pulsa el icono del escudo en el menú principal para abrir los mods y DLC.\n3. Activa «{}» y empieza una partida nueva.",
 "Ваш мод «{}» готов.\n\nЧтобы сыграть:\n1. Запустите Europa Universalis V.\n2. Нажмите значок щита в главном меню, чтобы открыть моды и DLC.\n3. Включите «{}» и начните новую игру.",
 "Twój mod „{}” jest gotowy.\n\nAby w niego zagrać:\n1. Uruchom Europa Universalis V.\n2. Kliknij ikonę tarczy w menu głównym, by otworzyć mody i DLC.\n3. Włącz „{}” i zacznij nową grę."},
{"Error: ", "Erreur : ", "Fehler: ", "Error: ", "Ошибка: ", "Błąd: "},
{"Warning: ", "Avertissement : ", "Warnung: ", "Aviso: ", "Предупреждение: ", "Ostrzeżenie: "},
// What can go wrong.
{"Before converting", "Avant de convertir", "Vor dem Umwandeln", "Antes de convertir", "Перед преобразованием", "Przed konwersją"},
{"Choose the Crusader Kings III save you want to convert.", "Choisissez la partie de Crusader Kings III à convertir.", "Wähle den Crusader-Kings-III-Spielstand, den du umwandeln willst.",
 "Elige la partida de Crusader Kings III que quieres convertir.", "Выберите сохранение Crusader Kings III, которое нужно преобразовать.", "Wybierz zapis z Crusader Kings III, który chcesz przekonwertować."},
{"The save file can't be found: {}", "La partie est introuvable : {}", "Der Spielstand wurde nicht gefunden: {}", "No se encuentra la partida: {}", "Файл сохранения не найден: {}", "Nie znaleziono zapisu: {}"},
{"Crusader Kings III isn't installed in the folder chosen for it. Choose the folder that contains its \"game\" folder.",
 "Crusader Kings III n'est pas installé dans le dossier choisi. Choisissez celui qui contient son dossier « game ».",
 "Crusader Kings III ist nicht im gewählten Ordner installiert. Wähle den Ordner, in dem sein Ordner „game“ liegt.",
 "Crusader Kings III no está instalado en la carpeta elegida. Elige la que contiene su carpeta «game».",
 "В выбранной папке нет Crusader Kings III. Выберите папку, в которой лежит его папка «game».",
 "W wybranym folderze nie ma Crusader Kings III. Wybierz folder, w którym jest jego folder „game”."},
{"The Crusader Kings III documents folder can't be found. It's usually Documents/Paradox Interactive/Crusader Kings III.",
 "Le dossier de documents de Crusader Kings III est introuvable. C'est en général Documents/Paradox Interactive/Crusader Kings III.",
 "Der Dokumente-Ordner von Crusader Kings III wurde nicht gefunden. Meist ist es Dokumente/Paradox Interactive/Crusader Kings III.",
 "No se encuentra la carpeta de documentos de Crusader Kings III. Suele ser Documentos/Paradox Interactive/Crusader Kings III.",
 "Папка документов Crusader Kings III не найдена. Обычно это Документы/Paradox Interactive/Crusader Kings III.",
 "Nie znaleziono folderu dokumentów Crusader Kings III. Zwykle to Dokumenty/Paradox Interactive/Crusader Kings III."},
{"Europa Universalis V isn't installed in the folder chosen for it. Choose the folder that contains its \"game\" folder.",
 "Europa Universalis V n'est pas installé dans le dossier choisi. Choisissez celui qui contient son dossier « game ».",
 "Europa Universalis V ist nicht im gewählten Ordner installiert. Wähle den Ordner, in dem sein Ordner „game“ liegt.",
 "Europa Universalis V no está instalado en la carpeta elegida. Elige la que contiene su carpeta «game».",
 "В выбранной папке нет Europa Universalis V. Выберите папку, в которой лежит его папка «game».",
 "W wybranym folderze nie ma Europa Universalis V. Wybierz folder, w którym jest jego folder „game”."},
{"Choose where Europa Universalis V keeps its mods.", "Choisissez où Europa Universalis V garde ses mods.", "Wähle, wo Europa Universalis V seine Mods ablegt.",
 "Elige dónde guarda sus mods Europa Universalis V.", "Выберите, где Europa Universalis V хранит моды.", "Wybierz, gdzie Europa Universalis V trzyma mody."},
{"The converter is missing from the launcher's folder. Unzip the whole download again and run the launcher from there.",
 "Le convertisseur manque dans le dossier du lanceur. Décompressez à nouveau tout le téléchargement et lancez-le de là.",
 "Der Konverter fehlt im Ordner des Launchers. Entpacke den ganzen Download noch einmal und starte den Launcher von dort.",
 "Falta el conversor en la carpeta del lanzador. Descomprime otra vez toda la descarga y ábrelo desde ahí.",
 "В папке лаунчера нет конвертера. Распакуйте весь архив ещё раз и запустите лаунчер оттуда.",
 "W folderze launchera brakuje konwertera. Rozpakuj ponownie całe pobrane archiwum i uruchom launcher stamtąd."},
{"The converter's settings couldn't be saved. If the launcher is in a protected folder such as Program Files, move it to your Desktop or Documents.",
 "Impossible d'enregistrer les réglages. Si le lanceur est dans un dossier protégé comme Program Files, déplacez-le sur le Bureau ou dans Documents.",
 "Die Einstellungen konnten nicht gespeichert werden. Liegt der Launcher in einem geschützten Ordner wie Program Files, verschiebe ihn auf den Desktop oder in Dokumente.",
 "No se pudieron guardar los ajustes. Si el lanzador está en una carpeta protegida como Program Files, muévelo al Escritorio o a Documentos.",
 "Не удалось сохранить настройки. Если лаунчер лежит в защищённой папке вроде Program Files, перенесите его на рабочий стол или в документы.",
 "Nie udało się zapisać ustawień. Jeśli launcher jest w chronionym folderze, np. Program Files, przenieś go na pulpit lub do dokumentów."},
{"The converter couldn't be started.", "Le convertisseur n'a pas pu démarrer.", "Der Konverter konnte nicht gestartet werden.", "No se pudo abrir el conversor.", "Не удалось запустить конвертер.", "Nie udało się uruchomić konwertera."},
{"Your save couldn't be read. The details below say why.", "Votre partie n'a pas pu être lue. Les détails ci-dessous disent pourquoi.", "Dein Spielstand konnte nicht gelesen werden. Unten steht, warum.",
 "No se pudo leer tu partida. Abajo se explica por qué.", "Не удалось прочитать сохранение. Причина указана ниже.", "Nie udało się odczytać zapisu. Przyczyna jest poniżej."},
{"The conversion failed. The details below say why.", "La conversion a échoué. Les détails ci-dessous disent pourquoi.", "Die Umwandlung ist fehlgeschlagen. Unten steht, warum.",
 "La conversión ha fallado. Abajo se explica por qué.", "Преобразование не удалось. Причина указана ниже.", "Konwersja się nie powiodła. Przyczyna jest poniżej."},
{"The mod was converted, but couldn't be copied into EU5: {}", "Le mod a été converti, mais n'a pas pu être copié dans EU5 : {}", "Die Mod wurde erstellt, konnte aber nicht nach EU5 kopiert werden: {}",
 "El mod se convirtió, pero no se pudo copiar a EU5: {}", "Мод создан, но его не удалось скопировать в EU5: {}", "Mod powstał, ale nie udało się go skopiować do EU5: {}"},
{"the converter didn't say which mod it made.", "le convertisseur n'a pas dit quel mod il a créé.", "der Konverter hat nicht gemeldet, welche Mod er erstellt hat.",
 "el conversor no dijo qué mod creó.", "конвертер не сообщил, какой мод он создал.", "konwerter nie podał, jaki mod utworzył."},
{"the converted mod wasn't where the converter left it.", "le mod converti n'était pas à l'endroit prévu.", "die Mod lag nicht dort, wo sie sein sollte.",
 "el mod no estaba donde lo dejó el conversor.", "мода нет там, где его оставил конвертер.", "moda nie ma tam, gdzie zostawił go konwerter."},
{"an earlier copy couldn't be removed. Close EU5 if it's running and try again.", "une copie précédente n'a pas pu être supprimée. Fermez EU5 s'il est ouvert et réessayez.",
 "eine ältere Kopie konnte nicht entfernt werden. Schließe EU5, falls es läuft, und versuche es noch einmal.", "no se pudo borrar una copia anterior. Cierra EU5 si está abierto e inténtalo otra vez.",
 "не удалось удалить прежнюю копию. Закройте EU5, если он запущен, и попробуйте снова.", "nie udało się usunąć wcześniejszej kopii. Zamknij EU5, jeśli działa, i spróbuj ponownie."},
// Picking realms.
{"Before picking realms", "Avant de choisir", "Vor der Auswahl", "Antes de elegir", "Перед выбором", "Przed wyborem"},
{"The launcher reads your save to list its realms, so first:", "Le lanceur lit votre partie pour lister ses royaumes, donc d'abord :", "Der Launcher liest deinen Spielstand, um die Reiche aufzulisten. Vorher:",
 "El lanzador lee tu partida para listar sus reinos, así que primero:", "Лаунчер читает сохранение, чтобы показать державы, поэтому сначала:", "Launcher czyta zapis, by wypisać państwa, więc najpierw:"},
{"Reading your save to list its realms...", "Lecture de votre partie...", "Dein Spielstand wird gelesen...", "Leyendo tu partida...", "Чтение сохранения...", "Odczytywanie zapisu..."},
{"This save has no realms with vassals to pick from.", "Cette partie n'a aucun royaume avec des vassaux.", "In diesem Spielstand gibt es keine Reiche mit Vasallen.",
 "Esta partida no tiene reinos con vasallos.", "В этом сохранении нет держав с вассалами.", "W tym zapisie nie ma państw z wasalami."},
{"Whose vassals become countries?", "Quels vassaux deviennent des pays ?", "Wessen Vasallen werden Länder?", "¿Qué vasallos se vuelven países?", "Чьи вассалы станут странами?", "Czyi wasale staną się krajami?"},
{"Tick the realms whose vassals should become countries of their own. With none ticked, your choice applies to every realm.",
 "Cochez les royaumes dont les vassaux deviennent des pays. Sans aucune coche, votre choix vaut pour tous.",
 "Hake die Reiche an, deren Vasallen eigene Länder werden. Ohne Haken gilt deine Wahl für alle Reiche.",
 "Marca los reinos cuyos vasallos se vuelven países. Si no marcas ninguno, vale para todos.",
 "Отметьте державы, чьи вассалы станут странами. Если ничего не отмечено, выбор действует для всех.",
 "Zaznacz państwa, których wasale staną się krajami. Bez zaznaczenia wybór dotyczy wszystkich."},
{"Tick all", "Tout cocher", "Alle", "Marcar todos", "Отметить все", "Zaznacz"},
{"Clear", "Tout décocher", "Keine", "Quitar todos", "Снять все", "Wyczyść"},
{"OK", "OK", "OK", "Aceptar", "ОК", "OK"},
{"Cancel", "Annuler", "Abbrechen", "Cancelar", "Отмена", "Anuluj"},
{"Realm", "Royaume", "Reich", "Reino", "Держава", "Państwo"},
{"Rank", "Rang", "Rang", "Rango", "Ранг", "Ranga"},
{"Counties", "Comtés", "Grafsch.", "Condados", "Графства", "Hrabstwa"},
{"Vassals", "Vassaux", "Vasallen", "Vasallos", "Вассалы", "Wasale"},
{"kings: {}", "rois : {}", "Könige: {}", "reyes: {}", "короли: {}", "królowie: {}"},
{"dukes: {}", "ducs : {}", "Herzöge: {}", "duques: {}", "герцоги: {}", "książęta: {}"},
{"counts: {}", "comtes : {}", "Grafen: {}", "condes: {}", "графы: {}", "hrabiowie: {}"},
{"Hegemony", "Hégémonie", "Hegemonie", "Hegemonía", "Гегемония", "Hegemonia"},
{"Empire", "Empire", "Kaiserreich", "Imperio", "Империя", "Cesarstwo"},
{"Kingdom", "Royaume", "Königreich", "Reino", "Королевство", "Królestwo"},
{"Duchy", "Duché", "Herzogtum", "Ducado", "Герцогство", "Księstwo"},
{"County", "Comté", "Grafschaft", "Condado", "Графство", "Hrabstwo"},
// More options.
{"More options", "Plus d'options", "Weitere Optionen", "Más opciones", "Ещё настройки", "Więcej opcji"},
{"Every option starts on what suits most games, so change only what you want different.",
 "Les réglages de départ conviennent à la plupart des parties : ne changez que ce que vous voulez.",
 "Die Voreinstellungen passen für die meisten Spiele. Ändere nur, was du anders willst.",
 "Los valores iniciales sirven para casi todas las partidas: cambia solo lo que quieras.",
 "Начальные настройки подходят для большинства партий: меняйте только то, что хотите.",
 "Ustawienia początkowe pasują do większości gier, więc zmień tylko to, co chcesz."},
{"Back to defaults", "Par défaut", "Zurücksetzen", "Restablecer", "Сбросить", "Domyślne"},
{"Yes", "Oui", "Ja", "Sí", "Да", "Tak"},
{"No", "Non", "Nein", "No", "Нет", "Nie"},
{"EU5 starts in (or type a date)", "EU5 commence en (ou tapez une date)", "EU5 beginnt (oder Datum eingeben)", "EU5 empieza en (o escribe una fecha)", "Начало EU5 (или введите дату)", "Początek EU5 (lub wpisz datę)"},
{"1 April 1337, as usual", "1er avril 1337, comme d'habitude", "1. April 1337, wie üblich", "1 de abril de 1337, como siempre", "1 апреля 1337 года, как обычно", "1 kwietnia 1337, jak zwykle"},
{"The date of your save", "La date de votre partie", "Das Datum deines Spielstands", "La fecha de tu partida", "Дата вашего сохранения", "Data twojego zapisu"},
{"Cultures and religions", "Cultures et religions", "Kulturen und Religionen", "Culturas y religiones", "Культуры и религии", "Kultury i religie"},
{"Each CK3 culture becomes its closest EU5 one", "Chaque culture de CK3 devient la plus proche dans EU5", "Jede CK3-Kultur wird die ähnlichste in EU5",
 "Cada cultura de CK3 pasa a la más parecida de EU5", "Каждая культура CK3 — ближайшая в EU5", "Każda kultura z CK3 to najbliższa w EU5"},
{"Split CK3 cultures by region, like EU5's map", "Diviser les cultures de CK3 par région, comme EU5", "CK3-Kulturen nach Region aufteilen, wie in EU5",
 "Dividir las culturas de CK3 por región, como EU5", "Разделить культуры CK3 по регионам, как в EU5", "Podziel kultury z CK3 według regionów, jak w EU5"},
{"Keep EU5's own; only rulers come from CK3", "Garder celles d'EU5 ; seuls les souverains changent", "EU5 behalten; nur Herrscher kommen aus CK3",
 "Mantener las de EU5; solo cambian los gobernantes", "Оставить как в EU5; из CK3 только правители", "Zostaw te z EU5; z CK3 tylko władcy"},
{"Development", "Développement", "Entwicklung", "Desarrollo", "Развитие", "Rozwój"},
{"From your save", "Celui de votre partie", "Aus deinem Spielstand", "El de tu partida", "Из вашего сохранения", "Z twojego zapisu"},
{"EU5's own", "Celui d'EU5", "Wie in EU5", "El de EU5", "Как в EU5", "Jak w EU5"},
{"What countries know of the map", "Ce que les pays connaissent de la carte", "Was Länder von der Karte kennen", "Qué conoce del mapa cada país", "Что страны знают о карте", "Co kraje wiedzą o mapie"},
{"The regions their land is in", "Les régions où ils ont des terres", "Die Regionen ihres Landes", "Las regiones donde tienen tierras", "Регионы, где у них есть земли", "Regiony, w których mają ziemie"},
{"What EU5's countries knew in 1337", "Ce que savaient les pays d'EU5 en 1337", "Was EU5s Länder 1337 kannten", "Lo que sabían los países de EU5 en 1337", "То, что знали страны EU5 в 1337 году", "To, co kraje z EU5 znały w 1337"},
{"Cores on de jure land others hold", "Noyaux sur les terres de jure des autres", "Kerngebiete auf fremdem De-jure-Land", "Núcleos en tierras de iure ajenas", "Центральные земли де-юре у других стран", "Rdzenie na ziemiach de iure innych"},
{"Keep tribal confederations together", "Garder les confédérations tribales", "Stammesbünde bleiben zusammen", "Mantener las confederaciones tribales", "Сохранять племенные союзы", "Zachowaj konfederacje plemienne"},
{"Who is EU5's Holy Roman Empire", "Qui est le Saint-Empire d'EU5", "Wer das Heilige Römische Reich ist", "Quién es el Sacro Imperio de EU5", "Кто станет Священной Римской империей", "Kto jest Świętym Cesarstwem w EU5"},
{"The Holy Roman Empire", "Le Saint-Empire", "Das Heilige Römische Reich", "El Sacro Imperio", "Священная Римская империя", "Święte Cesarstwo"},
{"The Byzantine Empire", "L'Empire byzantin", "Das Byzantinische Reich", "El Imperio bizantino", "Византийская империя", "Cesarstwo Bizantyjskie"},
{"The restored Roman Empire", "L'Empire romain restauré", "Das wiederhergestellte Römische Reich", "El Imperio romano restaurado", "Восстановленная Римская империя", "Odrodzone Cesarstwo Rzymskie"},
{"Break up the other empires", "Diviser les autres empires", "Andere Kaiserreiche aufteilen", "Dividir los demás imperios", "Разделить остальные империи", "Podziel pozostałe cesarstwa"},
{"No, they stay as they are", "Non, ils restent tels quels", "Nein, sie bleiben, wie sie sind", "No, se quedan como están", "Нет, оставить как есть", "Nie, zostają bez zmian"},
{"Yes, all of them", "Oui, tous", "Ja, alle", "Sí, todos", "Да, все", "Tak, wszystkie"},
{"Empires break up into", "Les empires se divisent en", "Kaiserreiche zerfallen in", "Los imperios se dividen en", "Империи делятся на", "Cesarstwa dzielą się na"},
{"Kingdoms, where there are any", "Royaumes, s'il y en a", "Königreiche, wo es welche gibt", "Reinos, si los hay", "Королевства, если они есть", "Królestwa, jeśli istnieją"},
{"Duchies", "Duchés", "Herzogtümer", "Ducados", "Герцогства", "Księstwa"},
{"China's Mandate of Heaven", "Le Mandat du Ciel de la Chine", "Chinas Mandat des Himmels", "El Mandato del Cielo de China", "Небесный мандат Китая", "Mandat Niebios w Chinach"},
{"Whoever rules China, or the most of it", "Qui règne sur la Chine, ou sa plus grande part", "Wer China beherrscht, oder das meiste davon", "Quien gobierne China o la mayor parte", "Правитель Китая или большей его части", "Władca Chin lub ich większości"},
{"Only a ruler of all China in CK3", "Seul un souverain de toute la Chine dans CK3", "Nur ein Herrscher ganz Chinas in CK3", "Solo quien gobierne toda China en CK3", "Только правитель всего Китая в CK3", "Tylko władca całych Chin w CK3"},
{"Nobody", "Personne", "Niemand", "Nadie", "Никто", "Nikt"},
});
// clang-format on

launcher::Language language_in_use = launcher::Language::kEnglish;
}  // namespace

std::span<const launcher::TranslatedText> launcher::AllTranslations()
{
   return kTranslations;
}

launcher::Language launcher::LanguageFromCode(const std::string& code)
{
   static constexpr std::array<const char*, kLanguageCount> kCodes = {"en", "fr", "de", "es", "ru", "pl"};
   const auto found = std::ranges::find(kCodes, code, [](const char* const known) {
      return std::string(known);
   });
   return found == kCodes.end() ? Language::kEnglish
                                : static_cast<Language>(std::ranges::distance(kCodes.begin(), found));
}

void launcher::SetLanguage(const Language language)
{
   language_in_use = language;
}

std::string launcher::Translate(const std::string& english, const std::initializer_list<std::string> values)
{
   static const auto kByEnglish = [] {
      std::unordered_map<std::string, const TranslatedText*> by_english;
      for (const auto& text: kTranslations)
      {
         by_english.emplace(text.front(), &text);
      }
      return by_english;
   }();
   const auto known = kByEnglish.find(english);
   std::string text =
       known == kByEnglish.end() ? english : (*known->second).at(static_cast<std::size_t>(language_in_use));
   std::size_t from = 0;
   for (const auto& value: values)
   {
      const auto gap = text.find("{}", from);
      if (gap == std::string::npos)
      {
         break;
      }
      text.replace(gap, 2, value);
      from = gap + value.size();
   }
   return text;
}
