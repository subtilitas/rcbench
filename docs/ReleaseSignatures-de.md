# Signaturen der Releases

<sub>[English](ReleaseSignatures.md) · **Deutsch**</sub>

Jedes Firmware-Image, das ein Release veröffentlicht, hat eine getrennte
Signatur, `<image>.sig`, neben dem Asset oder neben der Datei in dessen
ZIP-Archiv: das Anwendungs-Image und das zusammengefügte Image des Panels,
Bootloader, Partitionstabelle und OTA-Daten (over-the-air) des Panels, die
IOmcu-Images (`.bin`, `.uf2` und das Installations-`.uf2`, RP2350-CAN und
rbmod), der C6-Funk, das M5Stack Dial, das Leistungsmodul, das Auswuchtmodul und
das Anzeigemodul (Anwendungs-Image und zusammengefügtes Image) und das Bündel
der Etikettendrucker-Dateien `rcbench-printers-vX.Y.Z.txt`. Die Signatur ist
ECDSA (elliptic curve digital signature algorithm) auf der Kurve P-256 über
den SHA-256 der ganzen Datei, in der DER-Form (distinguished encoding rules)
von `openssl dgst -sha256 -sign`, 8 bis 72 Bytes. `SHA256SUMS` führt die
`.sig`-Dateien nicht auf.

Der Release-Workflow (`.github/workflows/release.yml`) signiert jede `.bin`-
und `.uf2`-Datei, die die Build-Jobs übergeben, und das Bündel der
Druckerdateien in einer Schleife (`tools/sign_images.sh sign`), mit dem
privaten Schlüssel im Repository-Secret `RCBENCH_IMAGE_SIGNING` (PEM-Text). Der
Schlüssel wird in eine unter umask 077 angelegte Datei geschrieben und
entfernt, wenn der Schritt endet. Ein Tag-Build ohne das Secret schlägt fehl,
bevor etwas signiert ist. Bevor der Release-Entwurf entsteht, muss jedes Image
neben den Assets und in jedem Archiv sein `.sig` haben, und jedes muss gegen
den eingecheckten öffentlichen Schlüssel
`firmware/panel/main/keys/release_signing_pub.pem` verifizieren
(`tools/sign_images.sh verify`); eine fehlende Signatur oder ein Secret, dessen
öffentliche Hälfte ein anderer Schlüssel ist, lässt das Release fehlschlagen.
Der Fingerabdruck des öffentlichen Schlüssels, der SHA-256 seiner DER-Form, ist
`cf9320e466c7961fca210b1d56f49b3f89c1ddc14a92f15bd62778f880f7eda2`.

Das Panel verifiziert die Signatur seines eigenen Anwendungs-Images mit Mbed
TLS 4.1.0 (`shared/fwupdate/fw_sign.c`) gegen denselben öffentlichen Schlüssel,
der in die Firmware kompiliert ist, über das ganze Image im PSRAM:

- Upload über WLAN: Die Seite nimmt neben dem Image eine optionale
  `.sig`-Datei an, prüft ihre Größe (8 bis 72 Bytes) und sendet sie mit dem
  Upload als Hexadezimalziffern des Query-Parameters `sig` von `POST /update`.
  Das Panel verifiziert sie, sobald die Prüfungen des Images bestanden sind.
  Die Antwort auf den Upload und die Rückfrage auf WI-FI sagen, ob das Image
  signiert ist.
- Download von GitHub: Nach dem Image holt das Panel
  `rcbench-panel-p4-vX.Y.Z.bin.sig` über dieselben erlaubten Hosts. Ein anderer
  HTTP-Status als 200 bedeutet keine Signatur; ein Inhalt außerhalb von 8 bis
  72 Bytes oder eine Weiterleitung falscher Form ist eine Signatur, die nicht
  passt. Eine abgebrochene Verbindung, STOP oder das Zeitbudget beendet den
  Download, und nichts wird installiert.
- PANEL UPDATE zeigt das Urteil, während es schreibt: signiert mit dem
  Release-Schlüssel von rcbench, oder nicht signiert mit dem Grund (keine
  Signatur, oder eine Signatur, die nicht passt).

Das Panel verifiziert die Geräte-Images, die es sendet, auf dieselbe Weise, mit
demselben Prüfcode und Schlüssel, bevor ein Update eines nimmt
(`shared/devupd/devimg.c`, `firmware/panel/main/panel_devimg.c`):

- Download von GitHub: Nach der Datei des C6-Funks, des Dials oder eines Moduls
  und ihrer Prüfung gegen `SHA256SUMS` holt das Panel `<file>.sig` daneben, nach
  den Regeln des Panel-Images: Ein anderer Status als 200 ist keine Signatur,
  ein Inhalt außerhalb von 8 bis 72 Bytes ist eine Signatur, die nicht passt,
  eine abgebrochene Verbindung beendet den Download.
- SD-Karte: die Datei `<file>.sig` neben der Datei in `BENCH/UPDATES`. Keine
  ist keine Signatur; eine außerhalb von 8 bis 72 Bytes ist eine Signatur, die
  nicht passt.
- Das Urteil folgt `RCBENCH_SIGN_ENFORCE`, siehe unten. Bei 0 wird ein Image
  ohne gültige Signatur behalten und gesendet, nachdem das Band meldet, dass die
  Datei nicht mit dem Release-Schlüssel von rcbench signiert ist, und die Karte
  des Schritts behält diese Warnung mit dem Grund (keine Signatur, oder eine,
  die nicht passt) in der Warnfarbe. Bei 1 wird das Image abgelehnt (`V07`), und
  nichts wird gesendet.

Das Panel nimmt das Bündel der Etikettendrucker-Dateien nur mit einer Signatur,
die verifiziert, was immer `RCBENCH_SIGN_ENFORCE` sagt
(`shared/prnfiles/include/prn_bundle.h`,
`firmware/panel/main/panel_prnfetch.c`). DRUCKERDATEIEN auf UPDATES holt
`rcbench-printers-vX.Y.Z.txt` des Releases, das auf dem Panel läuft, höchstens
65.536B, mit seiner Zeile in `SHA256SUMS`, und `<file>.sig` daneben, nach den
Download-Regeln der Geräte-Images. Keine Signatur ist `B13`, eine Signatur, die
nicht passt, ist `B14`; in beiden Fällen wird nichts auf die Karte geschrieben.
Ein Bündel, dessen Signatur verifiziert, wird danach streng gelesen: Sein Kopf
nennt das laufende Release, der SHA-256 jeder Datei passt zu ihrer Indexzeile,
und jede Datei besteht den Leser der Druckerdateien (`prn_parse()`) vor dem
ersten Schreiben. Eine verletzte Regel schreibt nichts. Von Hand auf die Karte
kopierte Druckerdateien tragen keine Signatur; für sie sind die Grenzen des
Lesers die Schranke (die Zeile `protocols/prnengine` von
[Input parsing](../SECURITY.md#input-parsing)).

Was das Panel mit einem Image tut, für das der Release-Schlüssel nicht bürgt,
ist ein Schalter zur Compile-Zeit, `RCBENCH_SIGN_ENFORCE`
(`shared/fwupdate/include/fw_sig.h`). Bei 0, der Einstellung jedes Builds bis
zu dem stabilen Release, das sie durchsetzt, installiert sich das Image mit dem
einen Halten von 2s auf INSTALLIEREN und der Warnung auf dem Bildschirm. Bei 1
braucht es ein zweites, eigenes Halten von 2s, TROTZDEM INSTALLIEREN, auf PANEL
UPDATE; ABBRECHEN, STOP, das Einschalten von SERVO oder MOTOR und das Verlassen des Bildschirms verwerfen das
Image. Die Nummerierung der Releases nennt als nächstes stabiles Release 0.24.0
(eine gerade Minor-Nummer).

Aktuelle Einschränkungen:

- Die Seite nutzt einfaches HTTP. In einem Heimnetz laufen Zugangscodes und
  Dateien ohne Verschlüsselung der Anwendungsschicht durch das Netz.
- Das gespeicherte Passwort des Heimnetzes liegt unverschlüsselt im NVS
  (nichtflüchtiger Speicher).
- Die Signatur des Releases warnt und lehnt nicht ab (`RCBENCH_SIGN_ENFORCE`
  0), beim Panel-Image wie bei den Geräte-Images. Ein Geräte-Image ohne gültige
  Signatur, aus `BENCH/UPDATES` der SD-Karte oder aus dem Netz, besteht die
  übrigen Prüfungen und wird nach der Warnung gesendet. Ein hochgeladenes Image
  ohne gültige Signatur, gebaut als `rcbench-panel` für den ESP32-P4,
  installiert sich nach der Warnung mit dem einen Halten von 2s. Ein Gerät
  zwischen Browser und Panel kann einen Upload im Netz austauschen und sein
  `.sig` weglassen; das Panel zeigt dann, dass das Image nicht signiert ist.
- Ein heruntergeladenes Image ist durch die Zertifikatskette, `SHA256SUMS` und
  seine Signatur an das Release gebunden. Wer ein Release des Repositorys ohne
  den Signaturschlüssel veröffentlichen kann oder ein falsches Zertifikat einer
  vertrauten Stelle bekommt, kann ein Image liefern, das sich nach der Warnung
  installiert.
- Ein `v*`-Tag führt `release.yml` und `tools/sign_images.sh` aus dem
  getaggten Commit aus, mit `RCBENCH_IMAGE_SIGNING` in der Umgebung des
  Signaturschritts. Wer einen Tag pushen kann, kann beliebigen Code mit dem
  Schlüssel ausführen und ihn so lesen. Das Repository hat einen Mitarbeiter;
  das Secret liegt nicht in einer geschützten Umgebung, und keine Regel
  begrenzt, wer einen Tag anlegt.
- Der öffentliche Schlüssel ist in die Panel-Firmware kompiliert. Ein Wechsel
  des Schlüssels braucht ein Firmware-Release, das mit dem alten Schlüssel
  signiert ist, oder ein Flashen über USB; kein Schlüssel wird widerrufen.
- Die IOmcu-Images, die das Panel trägt, sind Teil des Anwendungs-Images des
  Panels und durch dessen Signatur abgedeckt. Der IOmcu prüft keine Signatur des
  Images, das das Panel ihm über CAN (Controller Area Network) sendet.
- Das Panel verifiziert die Signaturen der Images von C6-Funk, Dial und Modulen
  nicht, weder bei denen, die es trägt, noch bei denen, die es herunterlädt;
  diese Updates prüfen den SHA-256, den das Panel sendet (siehe die drahtlosen
  Geräte unten).
- Der Web-Flasher (`/rcbench/flash/`) lädt das `.sig` jedes Release-Images und
  verifiziert es im Browser mit Web Crypto gegen den eingebetteten öffentlichen
  Release-Schlüssel, nach den Regeln des Panels (P-256-DER-Signatur, 8 bis 72
  Bytes). Er zeigt vor dem Schreiben, ob das Image mit dem Release-Schlüssel
  signiert ist, keine Signatur hat oder die Signatur nicht passt, und warnt nur:
  Schreiben bleibt in jedem Zustand möglich. Eine lokale Datei wird nur gegen
  ein `.sig` geprüft, das daneben gewählt wird; ohne eines zeigt die Seite,
  dass die Signatur der lokalen Datei nicht geprüft ist. Die Seite und ihr
  Schlüssel kommen von derselben GitHub-Pages-Site wie die Images, wer also
  diese Site ändern kann, kann den Schlüssel ändern, gegen den die Seite prüft.
- Die Gültigkeitsdaten der Zertifikate werden nicht geprüft, auch nicht,
  nachdem NTP (Network Time Protocol) die Uhr gestellt hat. mbedTLS ist mit
  `CONFIG_MBEDTLS_HAVE_TIME_DATE` aus gebaut, der Vorgabe von ESP-IDF. Ein
  abgelaufenes Zertifikat wird angenommen, wenn seine Kette die Prüfung besteht.
- `esp_http_client` speichert Werte von Antwort-Headern ohne eigene
  Größengrenze. Nur ein Server, dessen Zertifikatskette die Prüfung besteht,
  erreicht diese Verarbeitung.
- Die Panel-Firmware enthält ein IOmcu-Image. Beim nächsten Aufbau der
  Verbindung bietet sie dieses Image zur Installation nach einem eigenen Halten
  von 2s an.

Aktuelle Einschränkungen, das Heimnetz:

- Die Uhr des Panels wird einmal je Beitritt über SNTP (Simple Network Time
  Protocol) von `pool.ntp.org` gestellt. Die Antwortprüfungen von lwIP sind aus
  (`SNTP_CHECK_RESPONSE` 0 in ESP-IDF v6.1): Quelladresse und
  Originate-Zeitstempel einer Antwort werden nicht mit der Anfrage verglichen.
  Ein Gerät im Heimnetz, das zuerst antwortet oder die DNS-Abfrage des
  Servernamens beantwortet, stellt die Uhr auf eine beliebige Zeit. Der Schritt
  wird ganz übernommen, und jeder Zeitstempel in Logs, Dateien und ZIP danach
  folgt ihm.
- Der mDNS-Responder (Multicast DNS) beantwortet eine Anfrage von einem anderen
  Port als 5353 an deren Absender, ohne zu prüfen, ob der Absender im lokalen
  Netz ist (RFC 6762, Abschnitt 11). Ein Host, der die Adresse des Panels
  erreicht, bekommt eine Antwort von höchstens 512 Bytes (`WA_MDNS_MAX`).
- Der Server der Seite bearbeitet eine Anfrage nach der anderen und wartet je
  5s auf einen Client (`recv_wait_timeout`). Der Kopf einer Anfrage hat als
  Ganzes keine Zeitgrenze: Ein Client, der ihn Byte für Byte sendet, jedes
  innerhalb von 5s, hält den Server, bis der Kopf endet oder die Grenzen von
  esp_http_server erreicht (`CONFIG_HTTPD_MAX_URI_LEN` 1280 Bytes,
  `CONFIG_HTTPD_MAX_REQ_HDR_LEN` 1024 Bytes), und die Seite antwortet
  währenddessen niemandem sonst.

Aktuelle Einschränkung, Berührungseingabe: Jedes Panel-Image, Releases
eingeschlossen, enthält den Touch-Injektor (`RCBENCH_TOUCH_INJECTOR`, Vorgabe
ON). Beim Start sucht das Panel einmal nach einem Gerät, das an der I2C-Adresse
(Inter-Integrated Circuit) 0x14 als GT911-Touchcontroller mit der Produkt-ID
`9INJ` antwortet, neben dem Controller des Glases an 0x5D oder allein. Der
Auslöser ist ein Gerät am zugänglichen PH2.0-I2C-Stecker des Panels, der den
Touch-Bus führt, das an 0x14 mit dieser Produkt-ID antwortet, während das Panel
startet. Ein GT911 an 0x14 mit einer anderen Produkt-ID ist das Glas, wenn an
0x5D nichts antwortet, und wird nicht daneben gelesen. Das Panel liest es dann
bei jeder Touch-Abfrage und führt seine Kontakte mit denen des Glases zusammen,
so dass dieses Gerät die Bildschirme bedienen, STOP drücken und SERVO EIN oder
MOTOR EIN 2s lang halten kann, was die eingerichteten Ausgänge ohne eine Berührung des
Glases ansteuert. Antwortet beim Start an 0x14 nichts, liest oder prüft das
Panel 0x14 bis zum nächsten Start nie wieder, und ein später angeschlossenes
Gerät wird ignoriert. Ein mit `RCBENCH_TOUCH_INJECTOR=OFF` gebautes Panel
spricht 0x14 nie als Injektor an.

Aktuelle Einschränkung, die Bluetooth-IMU: Der Dienst ISSC Transparent UART des
BWT901CL bietet weder Pairing noch Bonding, die BLE-Verbindung (Bluetooth Low
Energy) zu ihm ist also nicht authentifiziert. Das Panel verbindet sich mit der
gespeicherten Adresse und findet den Dienst über seine öffentlichen UUIDs
(universally unique identifiers). Der Auslöser ist ein BLE-Gerät in Reichweite,
das die Verbindung zur gespeicherten Adresse gewinnt, indem es sie bewirbt,
während der Sensor aus oder außer Reichweite ist, und den ISSC-Dienst
bereitstellt: Es kann 0x53-Winkelframes mit gültiger Prüfsumme senden, die das
Panel als Winkel des Sensors nimmt. Mit WINKELQUELLE IMU misst der Lauf von
RUDER AUTO an diesen Winkeln und schreibt die Endpunkte des Servos, die das
Servo behält. Was es begrenzt: AUTO läuft nur bei SERVO EIN, startet nur nach
seinem Halten von 2s am Prüfstand, behält die Strom- und Blockierwächter jedes
Servolaufs und endet bei STOP. Ein Befehl, den das Panel schreibt, erreicht das
Gerät, das die Verbindung hält. Der an der IMU genommene Nullpunkt von RUDER
wird nie gespeichert und ist beim nächsten Neustart weg; nur ein Nullpunkt am
verdrahteten AS5600 bleibt.

Aktuelle Einschränkung, die Sensormodule (`firmware/node`): Ein Modul bietet
weder Pairing noch Bonding, seine BLE-Verbindung ist also nicht
authentifiziert. Der Auslöser ist jede BLE-Zentrale in Reichweite, die sich
verbindet, während keine andere das Modul hält: Sie liest die Messwerte des
Moduls, und ein Schreiben auf CONTROL legt das Modul schlafen (SLEEP) oder
schaltet es bis zu seiner RESET-Taste aus (OFF), beginnt seine Extremwerte des
Laufs neu (RUN) oder ändert am Auswuchtmodul die Blattzahl (BLADES) oder die
Drehzahl des Modus ohne Index (RPM), was seine Messwerte ändert. Das Modul
steuert keinen Ausgang an, und seine Messwerte speisen keinen Schutz.

Das Servo Modul (`firmware/node`, Servorolle) hat ein Bonding mit dem Panel:
nur LE (Low Energy) Secure Connections, Numeric Comparison, ein Schlüssel von
16 Bytes, die Schlüssel auf beiden Seiten im NVS (nichtflüchtiger Speicher)
([Bonding](Nodes-servo-de.md#bonding)). Das Modul nimmt ein Pairing nur in dem
Fenster von 30s an, das ein Halten von 2s auf PAIR auf seinem eigenen Bildschirm
BOND öffnet; außerhalb davon lehnt der Security Manager jeden Pairing Request
ab, bevor ein Schlüssel entsteht. Eine Verbindung, die ohne MITM-Schutz
(man-in-the-middle) oder mit einem kürzeren Schlüssel verschlüsselt ist, wird
sofort gelöscht. Das Modul behält höchstens 3 Bonds und lehnt ein viertes
Pairing ab; kein Bond wird verdrängt. Die GATT-Characteristics tragen kein
Verschlüsselungs-Flag: Das Modul beurteilt jedes Schreiben auf CONTROL nach
seiner Operation und der Verbindung (`rcnode_srv_bond_class()`,
`node_srv_bond.h`) und lehnt mit dem ATT-Fehler 0x80 ab (`RCNODE_ATT_BOND`).

Die Handy-App koppelt auf dieselbe Weise, im selben Fenster, mit dem Vergleich
der Zahl im Dialog von Android und am Modul. Bei jeder Verbindung einer
Zentrale, deren Identitätsadresse gespeicherte Schlüssel hat, sendet das Modul
einen Security Request, die Verbindung verschlüsselt also mit dem gespeicherten
Schlüssel; eine Zentrale ohne gespeicherte Schlüssel bekommt keinen. Eine
gescheiterte Verschlüsselung lässt die Schlüssel bestehen und die Verbindung
ohne Bond. Keine Characteristic verlangt Verschlüsselung, eine Zentrale ohne
Bond liest also weiterhin und sendet die Schreibvorgänge der ersten Zeile.

| Schreiben | Jede Zentrale, APP MODE an | Jede Zentrale, APP MODE aus | Zentrale mit Bond |
| --- | --- | --- | --- |
| Lesen (STATUS, INFO, der Stream), SRV_KA, SRV_KAT, SRV_STOP, SRV_SAFE, SRV_POWER OFF, SRV_SOURCE OFF, SRV_PWREP, SRV_WINREP, SRV_TRIP 0xFF (der Bericht), LANG | ja | ja | ja |
| SRV_ARM, SRV_POWER ON, SRV_SETMV, SRV_TRIP, SRV_PEAKS | ja | nein | ja |
| SRV_ACCEPT, SRV_SOURCE PASS oder BENCH, SRV_CMD, SRV_TUN, SRV_THR, SRV_SUB, SRV_STALL, SRV_RUN, SRV_GRANT | nein | nein | ja |

APP MODE ist eine Einstellung auf dem Bildschirm BOND des Moduls, ab Werk an,
gehalten im NVS. Sie lässt die Handy-App das Modulsignal einschalten, die
Spannung der Schiene und die kritische Grenze jedes Ports setzen und Schiene
und Ports schalten. Eine App ohne Bond schaltet es mit dem Halten der Karte
am Modul ein. Eine Zentrale mit Bond schaltet es ohne die Karte ein,
solange APP MODE an ist: Das Modul beurteilt den Bond aus seinem eigenen
Zustand der schreibenden Verbindung, beim Schreiben und noch einmal, wenn das
ARM genommen wird (verschlüsselt, authentifiziert, Schlüssel gespeichert,
Schlüssel von 16 Bytes; `nbd_bonded()`), und zählt kein Feld, das die Zentrale
sendet. Das Modul kann das Panel nicht von einem Handy unterscheiden, MODULSIGNAL EIN
des Panels auf einer Verbindung mit Bond nimmt also auch keine Karte, solange
APP MODE an ist. Ein Modul ohne Bond nimmt die eigenen Schreibvorgänge des
Panels von niemandem.

Das Panel startet die Verschlüsselung auf jeder Verbindung zu dem Modul, für
das es einen Schlüssel hat. Bis die Verbindung als verschlüsselt,
authentifiziert, mit Bond und mit einem Schlüssel von 16 Bytes gelesen ist,
sendet es nur die Schreibvorgänge, die jede Zentrale senden darf, und lehnt ARM
und ACCEPT des Moduls ab. Ein Modul ohne den Schlüssel lässt die
Verschlüsselung scheitern: Das Panel zeigt den verlorenen Bond und steuert an
ihm nichts an.

Was das Bonding aufhält: Gasbefehl, Servobefehl, Quelle, Sollwert,
Tunnel-Schreiben und ACCEPT einer Zentrale ohne Bond; ein Relais, das einen
Schreibvorgang der Verbindung des Panels ändert oder wiederholt (AES-CCM mit
MIC und Paketzähler: Ein geändertes Paket beendet die Verbindung); ein Modul,
das nicht das gebundene ist und dem Panel Messwerte gibt; ein Pairing ohne den
Bediener.

Ein Lauf von MOTOR & ESC auf den Ausgängen des Moduls braucht den Bond auf
beiden Seiten: Das Panel lehnt das Einschalten auf einer Verbindung ohne Bond ab,
sendet SRV_THR und SRV_SUB nur auf einer Verbindung mit Bond und nimmt das Ende
des Bonds, während für den Lauf MOTOR EIN ist, als Fehler (STOP hält, jeder Ausgang
aus). Das Modul lehnt SRV_THR, SRV_SUB und SRV_STALL von einer Verbindung ohne
den Bond ab und schreibt ein THROTTLE, das älter als 150ms ist, als 0.

Aktuelle Einschränkung, der Bond des Servo Moduls: Ein Relais zwischen Panel
und Modul kann die verschlüsselten Pakete des Panels zurückhalten oder
verwerfen. STOP reist in jedem KEEPALIVE derselben Länge wie eines ohne es, es
kann also nicht allein verworfen werden. Ein KEEPALIVE, das älter als 300ms
ist, schaltet jeden Ausgang des Moduls aus (PANEL LOST), ein zurückgehaltenes
oder verworfenes Schreiben beendet den Lauf also innerhalb von 300ms. Stören
des Funks beendet die Verbindung ebenso. Mit APP MODE an öffnet eine Zentrale
ohne Bond weiterhin die Einschaltkarte des Moduls; die Karte nennt sie
`GERÄT OHNE BOND` in Amber, die Verbindung des Panels `PANEL MIT BOND`. Wer eine
Karte hält, die eine Zentrale ohne Bond nennt, schaltet das Modulsignal für
diese Zentrale ein: Sie bekommt dann die Durchleitung und die Schiene, nie die
eigenen Schreibvorgänge des Panels. APP MODE aus nimmt das weg.

Aktuelle Einschränkung, das Einschalten mit Bond ohne die Karte: Solange APP MODE an
ist, schaltet ein Handy oder Panel mit Bond das Modulsignal ein, beendet dessen
STOP oder PANEL LOST und schaltet die Schiene ein, ohne dass jemand am Modul
ist. Die Servoausgänge und die Schiene können unter Spannung stehen, ohne dass
jemand daneben steht. Der Auslöser ist SRV_ARM einer Zentrale mit Bond in
Funkreichweite, nach ihrem Halten von 2s in der App oder am Panel; ein
KEEPALIVE allein beendet nie eine Verriegelung, und jede Prüfung des Haltens
der Karte gilt (ein KEEPALIVE in den letzten 300ms ohne das STOP-Flag, der
IOmcu antwortet, die Schreibvorgänge für alles aus sind beantwortet). Ein
gekoppeltes Panel wird vom Servo Modul(9x) auf dieselbe Weise angenommen
(SRV_ACCEPT), auf einer neuen Verbindung und nachdem ein Mensch das eigene STOP
des Panels gelöst hat; nach einem am Modul gedrückten STOP erst, wenn auch das
Panel gestoppt hat. Es liest die Ports und schaltet nichts ein. Ein Lauf eines
Stapels braucht das Halten von 2s am Panel, dessen SRV_GRANT ihn an einen Port
und dessen Sollwerte bindet; ohne Portschalter versorgt die Schiene jedes
angesteckte Servo. Das eigene Halten von 2s des Panels auf SERVO MODUL schaltet
die Schiene ebenfalls ein, ohne ein Halten am Modul; das Modul kann nicht
prüfen, dass ein Mensch gehalten hat, nur dass die Zentrale einen Bond hat.
Physischer Zugriff auf ein Handy mit Bond gibt das. APP MODE aus stellt das
Halten der Karte für jede Zentrale wieder her und beendet die Annahme der
Verbindung und einen Lauf sofort, wo kein Halten am Modul sie gab; FORGET ALL
am Modul entfernt jeden Bond. STOP, SAFE und die Ausschaltbefehle jeder Zentrale
halten einen Lauf an: eine Störung, nie ein eingeschalteter Ausgang. Die
Schlüssel im NVS sind nicht verschlüsselt, und Secure Boot wird nicht benutzt:
Physischer Zugriff auf Panel oder Modul gibt die Schlüssel. FORGET ALL am Modul
und ein neues PAIR ersetzen sie.

Das eigene ARM des Panels für das Modul nennt die Rollen des Laufs, der es
anfragt (`srv_pair_ask_need()`, `firmware/panel/main/panel_pair.c`): MODULSIGNAL EIN
schreibt SRV_ARM mit jeder Rolle, der Lauf des Bildschirms SERVO auf einem
Modulport auf Board 4 mit SURFACE allein. Ein Servolauf schaltet so keinen Kanal
ein, der als Motor oder als Gas der Durchleitung zugewiesen ist, versorgt
oder nicht. Ein Modul, das MODULSIGNAL EIN für jede Rolle eingeschaltet gelassen hat,
bleibt so.

Aktuelle Einschränkung, die Bluetooth-Clients des Panels: Das Panel bindet das
M5Stack Dial, das Leistungsmodul, das Auswuchtmodul und das Winkelmodul allein
über ihre gespeicherte Adresse, ohne Pairing und ohne Bonding. Der Auslöser ist
ein BLE-Gerät in Reichweite, das die Verbindung zu einer gespeicherten Adresse
gewinnt, indem es sie bewirbt, während das echte Gerät aus oder außer
Reichweite ist, und den Dienst dieses Geräts und ein INFO bereitstellt, das das
erwartete Protokoll nennt (und bei einem Modul dessen Rolle). Das Panel nimmt
dann die Pakete dieses Geräts als die des echten:

- M5Stack Dial: seine EVENTs. Bei MOTOR EIN bewegt auf MOTOR & ESC eine Raste das
  Gas um den Gasschritt (0,5%, 1%, 2% oder 5%), und bei SERVO EIN auf den SERVO-Bildschirmen,
  die den Drehknopf nehmen, das Horn um den Servoschritt. Jedes EVENT bewegt
  höchstens 16 Rasten, und das Panel begrenzt nicht, wie oft EVENTs kommen, eine
  Folge von EVENTs kann das Gas beim Schritt von 1% also innerhalb von 7 EVENTs
  von 0% auf 100% bringen. Ein PRESS setzt das Gas auf 0% oder das Horn auf
  MITTE, und ein HOLD schaltet aus oder beendet einen Lauf von ESC STICK.
  Das Gerät empfängt außerdem das Bildschirmmodell, das das Panel an das Dial
  sendet: die laufenden Messwerte und den Zustand des Laufs. Es kann SERVO
  und MOTOR nicht einschalten und weder SPANNUNG EIN noch PROG 5V noch
  SCHREIBEN auslösen: Das sind die 2s-Halten des Panels. Auf einem Port des
  Servo Moduls bewegt das Dial das Servo des Moduls bei SERVO und MOTOR
  AUS am Prüfstand; ein verlorenes Dial (1000ms ohne EVENT, oder die Trennung),
  während dieser Lauf anfragt oder läuft, ist ein Fehler, wie bei SERVO oder MOTOR EIN: jeder
  Ausgang aus und das STOP, das den Lauf am Modul mit SRV_SAFE an das Modul beendet
  (`snl_dial_live()`).
  Drehungen bei SERVO und MOTOR AUS bewegen keinen Ausgang und werden nicht für das
  Einschalten behalten. Dann erreicht der Fokus des Dials die Übersicht, SETUP, den Hub
  von SERVO und die Board-Ansicht von OUTPUTS, das Gerät kann also diese
  Bildschirme öffnen, jede Einstellung setzen, die eine Zeile anbietet,
  ZURÜCKSETZEN, SPEICHERN und VERWERFEN antippen und das Protokoll eines Pins
  auf dem Board von OUTPUTS wählen. Es erreicht UPDATES nicht, kann also die
  drahtlosen Geräte nicht öffnen, kein Geräte-Update starten und kein Update
  abbrechen. Das schließt die Schutzeinstellungen ein: ZURÜCKSETZEN auf SENSORS
  setzt die Grenze eines INA3221-Kanals auf ihre Vorgabe, und die Grenze 0
  schaltet die Überstromauslösung dieses Kanals für die Läufe danach aus. Kein
  Halten von 2s wird vom Dial fertig, das Löschen aller Pins und die anderen
  Halten bleiben also beim Panel. Was es begrenzt: STOP am Panel und der
  Hardware-Stopp wirken wie immer, jede Grenze und Auslösung des Laufs gilt wie
  für den eigenen Drehknopf des Panels, und ein Verlust der Verbindung bei SERVO oder MOTOR EIN
  (1.000ms ohne EVENT, oder die Trennung) schaltet beide aus.
- Leistungsmodul: seine Messwerte. Solange die Quelle des INA228 das Modul ist,
  stehen sie auf MOTOR & ESC und dem Dial als Spannung, Strom, Leistung,
  Spitzen und Summen des Prüfstands und gehen in das Log des Laufs, ein falscher
  Wert liest sich also wie der echte. Sie speisen keine Grenze und keine
  Auslösung. Ein Gerät, das zu senden aufhört, beendet den Lauf nach der Regel
  für Aussetzer, wie die Aussetzer des echten Moduls.
- Auswuchtmodul: seine Berichte. Eine Aufnahme nimmt sie, ein falscher Bericht
  ergibt also eine Korrektur mit Masse und Ort und eine CSV-Zeile. Ein Schreiben
  auf CONTROL, das das Panel sendet (BLADES, RPM), erreicht das Gerät, das die
  Verbindung hält.
- Winkelmodul: seine Winkelframes (`RCNODE_T_ANG`). Mit dem Modul als
  WINKELQUELLE sind sie der Winkel der Servoläufe, wie die der IMU mit
  WINKELQUELLE IMU: Der Lauf von RUDER AUTO misst an ihnen und schreibt die
  Endpunkte des Servos, die das Servo behält; der Servotest und der Limit-Lauf
  beurteilen und berichten sie. Was es begrenzt, ist dasselbe wie bei der IMU:
  AUTO läuft nur bei SERVO EIN, startet nur nach seinem Halten von 2s am Prüfstand,
  behält die Strom- und Blockierwächter jedes Servolaufs und endet bei STOP; ein
  Gerät, das zu senden aufhört, beendet den Lauf mit der Meldung, dass das Modul
  nicht antwortet, einem Fehler. Der Nullpunkt von RUDER und der Nullpunkt des
  Moduls, am Modul genommen, werden nie gespeichert und sind beim nächsten
  Neustart weg. Ein Schreiben auf CONTROL, das das Panel sendet (ZERO, LENGTH,
  NAME), erreicht das Gerät, das die Verbindung hält.
- Das Geräte-Update auf UPDATES: Der Update-Client des Panels verbindet sich mit
  derselben gespeicherten Adresse, sendet das Image, das das Halten geholt hat,
  an das Gerät, das sie hält, und nimmt dessen Antworten und dessen Version als
  die des echten. Ein falsches Gerät kann auf dem Band und in der Zeile eine
  Installation zeigen, die nicht stattfand, oder eine Ablehnung; es empfängt das
  Image, das das Halten geholt hat (die nächsten Absätze). Die Geräteseite des
  Updates folgt.

Die geplante Abhilfe ist Pairing mit Bonding (LE Secure Connections), ein
geplanter Schritt, der nicht gebaut ist.

Aktuelle Einschränkung, das Firmware-Update der drahtlosen Geräte: Der
Update-Dienst auf dem M5Stack Dial und den Sensormodulen (`protocols/bleota`)
hat kein Pairing, keine Verschlüsselung und keine Signatur. Ein Image ist an
seine Übertragung durch den SHA-256 gebunden, den die Zentrale in BEGIN sendet,
durch nichts sonst. Der Auslöser ist jede BLE-Zentrale in Reichweite, die sich
verbindet, während keine andere das Gerät hält, und BEGIN mit einem Image der
Art des Geräts schreibt: Das Gerät fragt dann nach der Bestätigung von Hand, und
wer innerhalb von 30s die Bildschirmtaste des Dials drückt oder die BOOT-Taste
eines Moduls 1s hält, installiert das Image dieser Zentrale. Vor der Bestätigung
wird nichts gelöscht, und keine Bestätigung ist eine Ablehnung. Was es begrenzt:
Die Bestätigung nennt auf dem Dial die laufende und die angebotene Version;
nichts wird geschrieben, bevor der Kopf des Images Chip und Rolle des Geräts
nennt; ESP-IDF prüft Chip, Segmente und angehängten SHA-256 des Images, bevor es
der Boot-Slot wird; und der Rollback startet das Image davor wieder, wenn das
neue mit laufendem Bluetooth-LE-Stack keine Verbindung annimmt. Ein Image, das
Bluetooth LE betreibt und eine Verbindung annimmt, bleibt. Der Rollback braucht
den damit gebauten Bootloader: Ein Gerät, das vor dieser Firmware über USB
geflasht wurde, nimmt Updates über Funk ohne Probelauf und ohne Rollback, bis es
einmal über USB geflasht ist. Eine Verbindung, die abbricht, oder ein ABORT, das
kommt, während das Gerät installiert, hält die Installation nicht an: Der
Boot-Slot kann schon umgestellt sein, das Gerät startet also in das Image neu,
wenn es die Prüfung von ESP-IDF bestanden hat, und das Panel erfährt das
Ergebnis aus der Version des Geräts.

Aktuelle Einschränkung, die Geräte-Images, die das Panel sendet: Das Panel-Image
trägt keines der Images von C6-Funk, Dial oder Modulen. Ein Halten lädt die
Datei seines Geräts aus dem Release des Panels über HTTPS von GitHub und prüft
ihre Länge gegen den Slot des Geräts und ihren SHA-256 gegen `SHA256SUMS` des
Releases, geholt über denselben HTTPS-Weg. Ohne Heimnetz oder nach einem
gescheiterten Download liest das Halten die Datei aus `BENCH/UPDATES` der
SD-Karte. Ein Image von der SD-Karte wird auf seine Größe, auf Chip, Projekt und
Rolle des Geräts, auf die Version des Releases, auf seinen eigenen angehängten
SHA-256, gegen ein `SHA256SUMS` auf derselben Karte nur, wenn eines es nennt,
und gegen sein `.sig` geprüft. Solange `RCBENCH_SIGN_ENFORCE` 0 ist, warnt die
Signatur nur: Wer die Karte beschreiben kann, kann ein Image ablegen, das die
übrigen Prüfungen besteht, und das Halten von 2s des Schritts sendet es über
SDIO (Secure Digital input/output) an den C6-Funk oder über Bluetooth LE an das
Dial oder ein Modul, wo die eigene Bestätigung des Geräts weiterhin gilt, nach
der Warnung auf dem Band und der Karte des Schritts. Bei 1 wird ein solches
Image abgelehnt
([Bildschirme: Geräte-Images](Screens-setup-de.md#geräte-images)).
