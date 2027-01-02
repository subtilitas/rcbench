# Die RCbench einstellen

<sub>[English](FirstSetup.md) · **Deutsch**</sub>

Wo stelle ich was ein? In SETUP legst du fest, wie die RCbench aussieht und was an ihr
steckt. Das meiste kann bleiben, wie es ist. Am Anfang brauchst du nur PANEL für die
Sprache und OUTPUTS für dein erstes Servo.

![SETUP mit 9 nummerierten Kacheln: 1 PANEL, 2 SENSORS, 3 OUTPUTS, 4 SD CARD, 5 WI-FI, 6 WIRELESS, 7 UPDATES, 8 IOMCU, 9 LAYOUT. Darunter steht zu jeder, wofür sie ist](img/de/first-setup-tiles.png)

Die Kachel LAYOUT gibt es nur mit dem Carrier, der Grundplatine aus der Bauanleitung.

## Anschließen

Hier steckst du nichts an. Es genügt die eingeschaltete RCbench mit ihrem
Steckernetzteil. Oben auf dem Panel steht SICHER oder SIGNAL AUS: Servo und
Motor bekommen kein Signal.

## Einstellen

Eine Änderung siehst du sofort. Ob sie nach dem Ausschalten noch da ist, hängt von der
Kachel ab:

- **Tippe auf SPEICHERN** bei PANEL, SENSORS, SD CARD und WIRELESS. Bei UPDATES gilt
  das für die Liste OPTIONEN. Die Taste ist unten rechts. Steht dort GESPEICHERT, ist
  alles erledigt.
- **Von selbst gespeichert** wird bei OUTPUTS, WI-FI und LAYOUT. Auch ein Zusatzgerät,
  das du bei WIRELESS verbindest, merkt sich die RCbench selbst.

Du hast SPEICHERN vergessen? Beim Verlassen von SETUP fragt das Panel nach. Tippe dort
auf SPEICHERN. VERWERFEN nimmt deine Änderungen zurück, BLEIBEN führt zurück zu SETUP.

Hast du dich verstellt, setzt KATEGORIE ZURÜCKSETZEN alles in der offenen Liste auf die
Werte ab Werk.

## Beispiel: Sprache und Helligkeit ändern

![Der Weg in 5 Schritten: SETUP auf der Startseite, PANEL, in der Zeile Sprache der Pfeil rechts, in der Zeile Helligkeit die Tasten Minus und Plus, SPEICHERN](img/de/first-setup-panel.png)

1. Tippe auf der Startseite auf SETUP. Die 9 Kacheln erscheinen.
2. Tippe auf PANEL. Eine Liste öffnet sich.
3. **Sprache:** Tippe auf `>`, bis deine Sprache dort steht. Das ganze Panel wechselt
   sofort. Ein neues Panel spricht Englisch, dann heißt die Zeile Language.
4. **Helligkeit:** Tippe auf `-`. Aus 100% werden 95%, und das Bild wird etwas dunkler.
   Mit `+` wird es wieder heller.
5. Tippe unten rechts auf SPEICHERN. Dort steht danach GESPEICHERT.
6. Tippe zweimal links oben auf SETUP. Du bist wieder auf der Startseite.

Arbeitest du draußen in der Sonne? In der ersten Zeile, Design, stellst du mit `>` auf
HELL um. Dann ist der Hintergrund hell und die Schrift dunkel.

**Im Browser ausprobieren:** In der
[RCbench im Browser](https://subtilitas.github.io/rcbench/panel-sim/?lang=de) machst du
dieselben Schritte. Lädst du die Seite neu, sind deine Änderungen dort wieder weg.

## Erweiterungen

### Ein Servo oder einen Motorregler anmelden: OUTPUTS

Die RCbench muss wissen, was am Servo-Port (J2) steckt. Für ein Servo wählst du bei
PROTOKOLL SERVO PWM und tippst auf J2-1. Mit Bildern:
[Servo anschließen und testen](FirstServo-de.md#einstellen). Für einen Motorregler
(ESC) nimmst du nie SERVO PWM, sonst läuft der Motor beim Einschalten mit halbem Gas:
[Der erste Motor](FirstMotor-de.md).

### Neue Software holen: WI-FI und UPDATES

1. Tippe auf WI-FI, dann auf HEIMNETZ WÄHLEN. Nach der Suche tippst du auf dein WLAN,
   gibst das Passwort ein und tippst auf OK. Die RCbench merkt es sich.
2. Tippe links oben auf WI-FI, dann auf UPDATES.
3. Tippe auf NACH UPDATES SUCHEN. Rechts steht dann, ob es etwas Neues gibt und was du
   als Nächstes drückst. Der Ausgang von SUPPLY muss dabei aus sein.

Mehr: [Updates](Screens-setup-de.md#updates).

### Messungen aufzeichnen und Einstellungen sichern: SD CARD

Stecke eine SD-Speicherkarte in das Panel. Aufzeichnungen sind ab Werk eingeschaltet,
dafür änderst du nichts. Tippst du unten in der Liste auf Einstellungen sichern, legt
die RCbench eine Kopie deiner Einstellungen auf die Karte. Mehr:
[SD CARD](Screens-setup-de.md#sd-card-die-sicherung-der-einstellungen).

### Die SD-Karte leeren oder lesbar machen: SD CARD

![Der Weg in 4 Schritten: SETUP auf der Startseite, SD CARD, die Zeile Karte formatieren, die Taste 2s HALTEN ZUM FORMATIEREN](img/de/first-setup-format.png)

Das Panel liest deine Karte nicht, oder sie soll leer werden? Dann formatiere sie hier.
Das löscht **alles** darauf: deine Messungen, Modelle und Servo-Backups. Deine
Einstellungen bleiben in der RCbench.

1. Tippe auf der Startseite auf SETUP, dann auf SD CARD.
2. Schiebe die Liste nach oben und tippe auf Karte formatieren, die letzte Zeile. Du
   siehst, was auf der Karte ist.
3. Brauchst du etwas davon? Dann lade es erst herunter:

   ![Karte formatieren antippen. Ist alles gesichert, was du brauchst? Nein: WI-FI: ERST HERUNTERLADEN und die ZIP-Datei ansehen. Ja: 2s HALTEN ZUM FORMATIEREN. Steht dort Formatiert? Nein: den Grund lesen und AKTUALISIEREN antippen. Ja: Die Karte ist leer und bereit](img/de/first-setup-format-way.png)

   Eine Karte, die das Panel nicht lesen kann, kann es auch nicht herunterladen. Versuche
   es mit ihr am Computer.
4. Halte 2s HALTEN ZUM FORMATIEREN 2 Sekunden gedrückt. Die Taste wird dabei rot. Kurz
   antippen bewirkt nichts.
5. Lass die Karte stecken, bis dort `Formatiert` steht. Dann ist sie fertig.

Ist die Taste grau, steht darüber, was du erst ausschalten oder schließen musst.
Mehr: [Karte formatieren](Screens-setup-de.md#sd-card-karte-formatieren).

### Ein Zusatzgerät verbinden: WIRELESS

Ein Zusatzgerät ohne Kabel, zum Beispiel das Winkelmodul für Ruderausschläge,
verbindest du einmal. Danach findet die RCbench es von selbst:
[Ein Modul mit dem Panel verbinden](Nodes-de.md#ein-modul-mit-dem-panel-verbinden).

### Sensoren mit Kabel: SENSORS

Mit dem Carrier ist die Strommessung der Servos schon eingestellt. Du brauchst die
Kachel, wenn du den Stromsensor eines RC-Modells ansteckst:
[Mit einem Sensor aus dem Modell messen](FirstBusSensor-de.md). Oder wenn du selbst
einen Sensor anlötest:
[SENSORS](Screens-setup-de.md#sensors-die-geteilte-ansicht).

### Wie herum gehört der Stecker: LAYOUT

LAYOUT zeigt die Anschlüsse der RCbench von vorn. Du änderst dort nur beim älteren
Carrier V1 etwas: Tippe bei CARRIER auf V1. Mehr: [Layout](Screens-setup-de.md#layout).

## Etwas klappt nicht?

- Die Einstellungen sind weg, nachdem du die Software über USB aufgespielt hast:
  [Einstellungen fehlen](Problems-de.md#nach-dem-flashen-über-usb-fehlen-die-einstellungen-des-panels)
- Auf WI-FI lässt sich nichts antippen:
  [Graue Tasten](Problems-de.md#die-tasten-auf-wi-fi-sind-grau)
- Die Kachel LAYOUT fehlt, obwohl dein Carrier eingebaut ist:
  [Die Software für den Carrier](Problems-de.md#auf-dem-rbmod-carrier-lassen-sich-pins-ändern-oder-pd-mini-tx-und-rx-zeigen--1)

Jede Einzelheit: [Alle Seiten von SETUP](Screens-setup-de.md).
