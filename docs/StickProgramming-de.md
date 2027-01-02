# Stick-Programmierung

[English](StickProgramming.md)

![ESC STICK mit 3 Nummern: der Weg mit Hersteller und Modell, die Werte mit - und +, START](img/de/menu-stick.png)

ESC STICK stellt einen Motorregler (ESC) so ein, wie du es sonst mit dem
Gasknüppel am Sender machst. Die RCbench bewegt das Gas und zählt die Pieptöne
mit. Das Zählen nimmt sie dir ab.

## Was du brauchst

- den Motorregler mit fest montiertem Motor, **ohne Propeller**
- den Phasenabgriff, eine kleine Zusatzschaltung an einer Motorleitung. Damit hört
  die RCbench die Pieptöne ([Teile und
  Anschluss](Screens-setup-de.md#sensors-der-phasenabgriff)).
- das freigegebene Netzteil: Unter SUPPLY > OPTIONEN steht PD mini auf EIN.

**So steckst du an:**

- Das Signalkabel kommt an den Servo-Port (J2), Platz 2, wie beim
  [Motortest](FirstMotor-de.md#anschließen). Die mittlere Ader bleibt frei und isoliert.
- Der Akkustecker des Reglers kommt an die XT60-Buchse der RCbench, nicht an einen
  Akku. So kann die RCbench den Regler selbst ein- und ausschalten.
- Servos ziehst du von J2 ab: Dort liegt während des Laufs dieselbe Spannung an.

## Den ersten Wert ändern

1. Öffne MOTOR & ESC, dann PROGRAMMIEREN, dann `ESCs per Gasknüppel`.
2. Wähle den Hersteller, dann das Modell deines Reglers.
3. Ändere mit `-` und `+` einen Wert. BEHALTEN heißt: Er bleibt, wie er ist.
4. Tippe auf START. Die Zahl daneben sagt, wie viele Werte geändert werden.
5. Lies die Warnung. Ist der Propeller ab und der Motor fest, halte 2s HALTEN:
   STARTEN 2 Sekunden.
6. Warte. Die RCbench schaltet den Regler ein und bewegt das Gas. Die Leuchte wird
   bei jedem erkannten Piepton grün.
7. Steht dort FERTIG, tippe auf OK.
8. Prüfe am Motor, ob die Einstellung stimmt: Ob der Regler sie gespeichert hat,
   kann die RCbench nicht sehen.

ABBRECHEN und STOP beenden den Lauf sofort. Der Regler ist dann ohne Spannung.

Startet nichts, steht der Grund neben START:
[STARTEN wird abgelehnt](Problems-de.md#starten-bei-der-esc-stick-programmierung-wird-abgelehnt).

## Extras

- **SUCHE** findet ein Modell in der langen Liste.
- **MANUELL** steht bei Reglern, an denen du selbst etwas tun musst, zum Beispiel
  einen Jumper stecken. Das Panel sagt dir, wann ([Handgriffe](#handgriffe)).
- **OPTIONEN** ändert Spannung, Strombegrenzung und die Zeiten der Pieptöne.

## Genauer

Anstelle des Motors geht auch ein Lastwiderstand am ESC (Electronic Speed
Controller). Der Prüfstand bewegt das Gas in die
Stellungen, die das [ESC-Profil](EscProfiles-de.md) nennt, und zählt die
Pieptöne des Menüs am Phasenabgriff oder an einem INA3221-Kanal in der
Versorgungsleitung des ESC
([Woher die Pieptöne kommen](#woher-die-pieptöne-kommen)). Auf dem
Bildschirm ist es ESC STICK, die Zeile `ESCs per Gasknüppel` von MOTOR & ESC >
PROGRAMMIEREN ([Programmieren](Screens-bench-de.md#programmieren)).

Was nicht bekannt ist:

- Es liegt die Aufzeichnung eines ESC vor, eines Flycolor FlyDragon Lite 40A
  ([Aktuelle Einschränkungen](#aktuelle-einschränkungen)). Für jeden anderen
  ESC sind die folgenden Zeitwerte Vorgaben anstelle von Messwerten. Sie bleiben einstellbar, damit du sie
  nach einer Messung ohne neues Image ersetzen kannst.
- Jedes andere Profil folgt seinem Handbuch: Nummern der Menüpunkte und Werte sowie
  die Schritte zum Menüeinstieg stammen daraus.
- Die Antworttöne des ESC nach einer Auswahl werden nicht ausgewertet.
  FERTIG bestätigt, dass jede Auswahlbewegung auf eine gezählte Gruppe in
  der Menüfolge erfolgte. Es bestätigt nicht, dass der ESC den Wert
  gespeichert hat.

## Vor einem Lauf

1. Nimm den Propeller ab. Ein Lauf fährt das Gas auf MAX und zurück,
   während der ESC versorgt ist. Der ESC ist dann in seinem
   Programmiermenü und treibt nicht, aber in seltenen Fällen kann ein Motor
   anlaufen und drehen.
2. Lasse entweder den fest montierten Motor am ESC angeschlossen oder
   verbinde stattdessen einen Lastwiderstand mit den Motorleitungen des ESC.
   Der Wert des Widerstands ist nicht festgelegt. Er muss
   den Strom bei der Spannung des Laufs unter dessen Strombegrenzung
   halten. Wie gut Pieptöne durch die Wicklungen eines Motors im Strom zu
   lesen sind, ist nicht gemessen.
3. Gib dem Lauf eine Pieptonquelle. Schließe entweder den
   [Phasenabgriff](Screens-setup-de.md#sensors-der-phasenabgriff) an eine
   Motorleitung an und schalte ihn unter SETUP > SENSORS ein, oder lege den
   Shunt eines INA3221-Kanals in die Leitung vom Netzteil-Ausgang zum ESC
   und stelle die Zeile des Kanals, etwa `0x40 CH2 misst`, auf NETZTEIL
   ([SENSORS: die INA3221-Bausteine](Screens-setup-de.md#sensors-die-ina3221-bausteine)).
   Ohne beide wird START abgelehnt
   (`Keine Pieptonquelle. Schalte unter SENSORS den Phasenabgriff ein oder stelle einen INA3221-Kanal auf NETZTEIL.`).
4. Schließe die Signalleitung des ESC an einen Pin an, der auf OUTPUTS
   als Gasausgang zugeordnet ist. Ein Lauf steuert jeden Kanal mit dieser
   Rolle, ebenso wie MOTOR & ESC. START wird abgelehnt, solange kein Pin
   als Gasausgang zugeordnet ist (`Kein Gas-Pin zugeordnet. Ordne einen auf der Seite OUTPUTS zu.`) und solange das Panel
   die Zuordnung noch nicht vom IOmcu ausgelesen hat (`Der Gas-Pin ist noch nicht ausgelesen. Prüfe die Verbindung zum IOmcu.`).
5. Schließe die Versorgungsleitungen des ESC an den Netzteil-Ausgang an.
   Als Netzteil dient der PD mini. Ist er in den OPTIONEN von SUPPLY abgeschaltet, verwendet
   das Panel seine Netzteilsimulation, die keine Hardware schaltet,
   und START wird abgelehnt mit `Netzteil ist simuliert. START benötigt einen PD mini.`. Ein Grund, der entsteht, während die Warnung PROPELLER AB? MOTOR GESICHERT? offen ist, schließt sie, und die Zeile neben START
   nennt den Grund.
6. Schalte den Netzteil-Ausgang aus. START wird abgelehnt, wenn der Ausgang an
   ist oder eine Einschaltanforderung aussteht. Dasselbe gilt, wenn das Netzteil
   im neuesten Messwert EIN meldet oder mehr als 20mA (`ESC_STICK_OFF_MA`) durch
   den Ausgang fließen. Die Zeile neben START fordert dann zum Ausschalten auf.
   Für START muss AUS bestätigt sein: durch einen höchstens 1000ms alten
   Messwert (`ESC_STICK_STALE_MS`), in dem das Netzteil selbst seinen Ausgang
   als aus meldet, mit einem Strom von höchstens 20mA über 200ms. Kein Messwert,
   ein älterer oder ein Netzteil, das nicht antwortet, lehnt START ab mit
   `Prüfe die Kabel des PD mini oder schalte ihn auf SUPPLY aus: Das Panel sieht nicht, ob er aus ist.`.
   Ein Lauf schaltet den Motor ein: solange die
   [Servoprogrammierung](ServoProgrammer-de.md) einen Port hält, wird START
   abgelehnt mit
   `Servoprogrammierung belegt einen Port. Tippe zuerst auf SERVO auf VERLASSEN.`

## Auf dem Bildschirm

MOTOR & ESC, dann PROGRAMMIEREN, dann die Zeile `ESCs per Gasknüppel`:

![Die Liste von PROGRAMMIEREN](img/de/motor-program.png)

ESC STICK öffnet über die volle Breite, unter dem Ausgangsstreifen, der die
Pins nennt, die der Lauf treibt, das Netzteil und den Motor:
`ZIEL GPIO 0 DSHOT300   NETZTEIL --   MOTOR AUS`.

Die Liste hat zwei Ebenen.

- **Hersteller.** Eine Zeile je Hersteller, alphabetisch ohne Rücksicht
  auf Groß- und Kleinschreibung: sein Name, wie viele seiner aufgeführten Modelle
  ausführbar sind (`40 VON 82 AUSFÜHRBAR`), und das gelbe Schild
  MANUELL, wo ein Modell [Handgriffe](#handgriffe) hat. Ein Hersteller, von
  dem kein Modell läuft, ist dunkel gezeichnet. Ein Tippen öffnet seine
  Modelle.
- **Modelle.** Eine Zeile je Modell dieses Herstellers, nach Strom, dann
  nach höchster Eingangsspannung, dann nach Name; ein Modell ohne Angabe
  von Strom oder Spannung steht beim jeweiligen Sortierkriterium zuletzt. Eine Zeile
  zeigt das Modell, seinen Strom und seine Spannung, seine Familie, das
  Schild MANUELL und was das Profil seiner Familie ist (Punkte, ein- oder
  zweistufig, KARTE für ein Profil von der SD-Karte (Secure Digital)) oder
  warum es nicht läuft. Der Pfad lautet `ESC STICK > Kontronik`. ZURÜCK
  führt zur zuvor geöffneten Seite der Herstellerliste.

Ein Tipp auf ein Modell öffnet das Profil seiner Familie mit dem
Modellnamen: `ESC STICK > Kontronik > JAZZ 55 LV (JAZZ / MINIJAZZ)`. Ist die
Familie breiter als der Platz des Pfads, 70 Zellen zu 12px, zeigt der Pfad ihre ganzen Wörter, die passen,
und ` ..`, oder nichts, wenn schon ihr erstes Wort nicht passt; ein Wort wird
nie abgeschnitten. Das
Netzteil verwendet die niedrigste Zellenzahl dieses Modells, sofern sie
angegeben ist, sonst die niedrigste der Familie. Ein Modell, dessen Profil der
Prüfstand nicht ausführen kann, nennt den Grund in seiner Zeile und öffnet
nichts; ebenso eines, dessen Spannung über der Grenze von SUPPLY liegt.
Eines, dessen Profil Handgriffe hat, öffnet stattdessen diese, mit dem Grund für dieses Modell. Die Handgriffe, die Netzteilzeile der Seite, START und die Warnung beurteilen alle das geöffnete Modell, nicht das niedrigste der Familie. Zeilen und
Zählungen folgen SPANNUNG und der Grenze, wenn sie sich ändern. Ein Profil
von der Karte reiht sich bei den Modellen seines Herstellers ein; ein
Hersteller von der Karte, den der Satz nicht hat, reiht sich alphabetisch
bei den Herstellern ein. Jedes eingebaute Profil nennt seinen Hersteller;
der Kartenleser lehnt eine Datei ohne ihn ab. Er lehnt auch eine Datei ab,
die ihren Hersteller über 512 Modelle brächte, also führt ein Hersteller
höchstens 512 Modelle.

Unter der Liste steht, dass die Profile den Handbüchern folgen und die
Pieptonzeiten Vorgaben sind. Die Anzahl rechts
daneben bezieht sich auf die gezeigte Ebene: `1-7/21 Hersteller, 7 ausführbar` (die Hersteller mit einem laufenden Modell) oder `1-9 von 82, 40
ausführbar` für die Modelle eines Herstellers.

![Die Hersteller](img/de/motor-stick.png)

![Die Modelle von Kontronik mit dem Schild MANUELL](img/de/motor-stick-hand-list.png)

### Suche

SUCHE in der Pfadzeile filtert die gezeigte Ebene. Ein Tippen darauf dockt
die Texttastatur rechts an, und die Zeilen werden links daneben schmaler:
der Hersteller oder das Modell, die gefundenen Modelle des Herstellers oder
der Strom eines Modells, und ein Zeichen, ob es läuft (ein gefüllter Punkt)
oder nicht (ein Ring); die Zählung steht unter den schmalen Zeilen. Jede
Taste filtert sofort, und die Ebene geht zu ihrer ersten Zeile zurück,
sobald sich die Suche ändert.

- Ein Modell wird gefunden, wenn der Suchtext irgendwo in seinem
  Hersteller und dem Namen seiner Familie steht, als ein Text gelesen,
  "Hobbywing Skywalker V2 15A-100A, 11-item menu", oder in seinem
  Hersteller und seinem eigenen Namen, "Kontronik JAZZ 55 LV".
- Ein Hersteller erscheint, wenn die Suche eines seiner Modelle findet;
  seine Zeile zählt sie dann: `1 VON 82 GEFUNDEN, 1 AUSFÜHRBAR`. Kein
  Hersteller öffnet sich von selbst, auch nicht als einziger gefundener.
- Groß- und Kleinschreibung spielen keine Rolle: `KONTR*Jazz` findet
  Kontronik und darin die Modelle von JAZZ und MINIJAZZ.
- `*` steht für eine beliebige Folge von Zeichen, auch keine. Die Taste
  `*` sitzt dort, wo die Namenstastatur `_` hat. `sky*v2` findet Hobbywing
  und darin die 14 Skywalker-V2-Modelle; `*kontr*jazz*55*` findet
  Kontronik und darin nur JAZZ 55 LV.
- Eine leere Suche zeigt jeden Hersteller und jedes Modell. Die Suche
  fasst bis zu 16 Zeichen und gilt auf beiden Ebenen.
- Die Zählung sagt, was gefunden wurde: `1-1/1 gefunden, 1 ausführbar`.
  Ohne Treffer sagt die Liste `Nichts gefunden: Kürze die Suche.`

OK schließt die Tastatur und übernimmt die Suche. ABBRECHEN stellt den
Suchtext wieder her, mit dem du die Tastatur geöffnet hast. Mit CLR und
anschließend OK leerst du ihn. Tippst du bei offener Tastatur auf eine
Zeile, wird sie geöffnet und die Suche bleibt erhalten. Bei geschlossener
Tastatur löscht X im Suchfeld den Text. Die Suche bleibt beim Wechsel
zwischen den Ebenen, beim Öffnen und Verlassen eines Profils und beim
Verlassen der Seite erhalten. Nach einem Neustart ist sie leer.

![Eine Suche auf den Herstellern wird getippt](img/de/motor-stick-find.png)

![Eine Suche angewendet, die Modelle von Hobbywing](img/de/motor-stick-found.png)

Die Suche ignoriert Groß- und Kleinschreibung nur bei A bis Z. Ä, Ö und Ü in einem Profil von der Karte passen nur auf
denselben Buchstaben in derselben Schreibung, und die Tastatur hat keine
Taste für sie; `*` steht für einen davon. Kein eingebautes Profil hat einen
Buchstaben außerhalb von ASCII (American Standard Code for Information
Interchange) im Namen.

### Ein Profil und sein Lauf

Die Seite eines Profils listet seine Menüpunkte. Jeder steht anfangs auf
BEHALTEN und bleibt dann, wie er ist; mit den Schritttasten wählst du einen Wert des
Menüpunkts. Die Auswahl endet jeweils am ersten und letzten Wert. Punkte mit dem Schlüssel `reset` oder
`exit` sind Aktionen, keine Einstellungen: der ESC handelt auf die
Auswahlbewegung und gibt keine Werte aus, deshalb zeigen ihre Zeilen AKTION, KEINE EINSTELLUNG und bieten nichts an. Ein Punkt mit einem einzigen Wert (die
einzige Einstellung, die es gibt, oder eine Regel, die als Wert geschrieben
ist, wie die Zellenzahl von `hobbywing-flyfun-hv-9item`, "N Pieptöne = N
Zellen") bietet nichts zur Wahl; seine Zeile zeigt KEINE AUSWAHL. Die Zeile unter der Liste nennt die
Werte des gewählten Punkts und den Standardwert. START erscheint, sobald ein
Wert gewählt ist und der Lauf starten kann; kann er es nicht, sagt die Zeile
neben START, warum.

Die Seite listet nur die Punkte des Modells, für das sie geöffnet wurde:
ein Punkt mit `applies_to` steht bei den Modellen, die er nennt, und bei
den anderen nicht. Zwei Punkte können sich an verschiedenen Modellen
Nummer und Werte teilen (Jetis Cutoff mode an sechs kleinen 3P-Modellen
und Switching frequency an den übrigen, beide Punkt 3), und der ESC gibt
nur den aus, den er hat; eine Änderung am anderen würde diesen speichern.
START lehnt als letzte Prüfung eine Änderung an einem Punkt ab, den das
Modell nicht hat (`3 Cutoff mode gibt es bei diesem Modell nicht: Wähle einen anderen Punkt.`). Eine
Seite ohne gewähltes Modell, die nur ein Kartenprofil ohne Modelle öffnet,
listet die Punkte, die jedes Modell hat.

![Zwei Werte gewählt](img/de/motor-stick-items.png)

### Die Einschaltstellung

Beim Einschalten steht der Knüppel in der Stellung, die das Handbuch für
die Programmierung des Werts verlangt. Das ist `entry_throttle` des Werts,
sofern angegeben, sonst die Einstiegsstellung des Profils. Ein Kontronik-Car-Modus wird mit
dem Knüppel in der Motor-Aus-Stellung in der Mitte programmiert, der
Neutralstellung, die der Modus lernt; der Lauf schaltet ihn bei MID ein.
Die Einschaltstellung wird nur bei ausgeschaltetem Netzteil angefahren: vor dem ersten
Einschalten, und zwischen zwei Einschaltungen erst, wenn das Netzteil
selbst seinen Ausgang aus meldet und der Strom unter der festgelegten Grenze liegt
(`ESC_STICK_OFF_MA`, `ESC_STICK_OFF_SETTLE_MS`). Er bleibt dort 1000ms
(`ESC_STICK_SIGNAL_MS`), bevor das Netzteil einschaltet, wie bei jedem
Einstieg.

- Ein einstufiges Menü nimmt eine Änderung je Einschalten, und jedes
  Einschalten nimmt die Stellung des Werts, den es speichern wird.
- Ein zweistufiges Menü, oder eines mit mehreren Änderungen je Einschalten,
  macht seine Änderungen in der Reihenfolge, in der der ESC sie ausgibt;
  alle Änderungen eines Laufs teilen sich deshalb ein Einschalten. Ein Lauf,
  dessen Änderungen verschiedene Stellungen brauchen, wird abgelehnt, mit
  `Änderungen brauchen unterschiedliche Einschaltstellungen`, und einer, dessen
  Änderungen verschiedene Einstiegszeiten brauchen (was der Lauf wartet:
  das `entry_hold_ms` des Werts oder das des Einstiegs, und nicht kürzer
  als das längste Halten `at_power_up`), mit
  `Änderungen brauchen unterschiedliche Einstiegszeiten`; keiner wird
  umsortiert. Kein Profil im Satz hat eine solche Mischung.
- Wo das Profil keine Ruhestellung nennt, ruht der Knüppel in der
  Einschaltstellung, und die Auswahlbewegung muss sich von ihr
  unterscheiden.

Die Warnung und die Ablaufkarte zeigen EINSCHALTEN BEI mit der Stellung,
falls diese nicht MIN ist. Die Warnung nennt alle Einschaltstellungen, die
der Lauf verwendet.

START öffnet eine Warnung über den ganzen Bildschirm mit dem Titel PROPELLER AB? MOTOR GESICHERT?. Sie sagt, was der Lauf tut: er versorgt den
ESC aus dem Netzteil und bewegt das Gas auf MAX und zurück, um durch das
Programmiermenü zu schalten. In seltenen Fällen kann ein Motor anlaufen und
drehen, deshalb muss ein angeschlossener Motor fest montiert sein und darf
keinen Propeller tragen; ein Lastwiderstand anstelle des Motors geht
ebenso. Ihre letzte Zeile nennt, woher der Lauf die Pieptöne zählt:
`Die Pieptöne werden am Phasenabgriff gezählt.` oder
`Die Pieptöne werden anhand des Stroms an INA 0x40 CH2 gezählt.` Darunter stehen das
Profil, die Sollwerte des Netzteils mit der Zahl der Änderungen und die
Zeile, dass das Profil dem Handbuch folgt und jede Pieptonzeit ein Vorgabewert ist.

Halte 2s HALTEN: STARTEN für 2s, um den Lauf zu starten. Wie bei MOTOR EIN wird
das Halten abgebrochen, wenn dein Finger die Taste verlässt, ein Touch-Ereignis
verloren geht oder währenddessen STOP ausgelöst wird; ABBRECHEN schließt die
Warnung. Das Einschalten, das das Halten anfordert, verlässt den Bildschirm mit
den Befehlen des nächsten Frames; ein STOP oder ein verlorenes Touch-Ereignis
davor nimmt es zurück und beendet den Lauf, damit es keinen Stopp lösen kann,
der danach kam.

![Die Warnung](img/de/motor-stick-warning.png)

Während des Laufs zeigt die Seite die Phase, die Pieptöne der laufenden
Gruppe, die letzte Gruppe und ob sie in der Reihenfolge war, und woher die
Pieptöne kommen: `PIEPTÖNE VOM PHASENABGRIFF`, oder der INA3221-Kanal mit
seinem Strom im Vergleich zu seinem Grundwert und dem Abstand seiner Fenster,
`INA 0x40 CH2   STROM 750mA   GRUNDSTROM 150mA   ALLE 50ms`. ABBRECHEN beendet den Lauf, ebenso das Home-Feld im
Band, STOP im Band und das Verlassen des Bildschirms. Das Home-Feld beendet ihn
wie ABBRECHEN, und das Ergebnis bleibt auf der Seite. ZURÜCK und OPTIONEN sind
nicht verfügbar. Die
Signalsäule neben der Pieptonzahl ist [unten](#die-signalsäule)
beschrieben.

![Ein Lauf zählt Punktgruppen, ein Piepton läuft](img/de/motor-stick-run.png)

Ist der Phasenabgriff unter SETUP bei SENSORS eingeschaltet, ergänzt die
Seite unter der Stromzeile eine reine Anzeige des Abgriffs: seinen Zustand,
die Tonhöhe seines letzten 8-ms-Fensters, die Zähler der verlorenen
Pieptöne und der nicht gelesenen Pieptöne, und die letzten vier Pieptöne mit Nummer, Länge in ms und Tonhöhe in Hz
([die Zeilen und Zustände des Abgriffs](Screens-setup-de.md#sensors-der-phasenabgriff)).
Ein Lauf, der startet, während die Erfassung läuft, zählt diese Pieptöne.

![Ein Lauf mit laufendem Phasenabgriff](img/de/motor-stick-tone.png)

Das Ergebnis bleibt bis OK: welche Auswahlen getroffen wurden, und bei einem
abgebrochenen Lauf der Grund. Bei mehr als fünf Änderungen zählt die letzte
Zeile den Rest. Unter FERTIG sagen zwei Zeilen, dass der Ablauf vollständig
ist und die Töne des ESC nicht geprüft werden: Prüfe jeden Wert am ESC oder
mit seiner Programmierkarte.

![Fertig](img/de/motor-stick-done.png)

![Gestoppt: STOP, Rot aus](img/de/motor-stick-aborted.png)

![Vom Netzteil beendet: NETZTEIL AUS, Rot an](img/de/motor-stick-failed.png)

OPTIONEN in der Fußleiste öffnet die Einstellungen unten, bei MOTOR AUS und ohne
laufenden Lauf. SPEICHERN in der Leiste der Liste fordert das Speichern an;
gespeichert wird, während SERVO, MOTOR und der Ausgang des Netzteils aus sind.

![Die Zeiteinstellungen](img/de/motor-stick-timing.png)

### Handgriffe

Manche ESCs gehen nur in ihren Programmiermodus, wenn ein Mensch außer Gas
und Versorgung etwas am ESC tut: vor dem Einschalten einen Jumper auf zwei
Kontakte stecken und ihn nach den ersten Pieptönen abziehen, oder danach einen
Taster am ESC drücken. Jeder Kontronik-ESC im Satz gehört dazu. Das Profil
listet diese Schritte in `manual` ([ESC-Profile](EscProfiles-de.md)), jeden
mit dem Zeitpunkt, an dem er fällig ist:

| Fällig | Der Lauf |
| --- | --- |
| `before_power` | nennt ihn in der Warnung; mit abgeschlossenem 2s HALTEN: STARTEN bestätigst du, dass er erledigt ist. Ab dem zweiten Einschalten eines Laufs hält er vor jedem Einschalten an und fragt erneut |
| `at_power_up` | hält vor jedem Einschalten mit ausgeschaltetem Netzteil an und fragt; ERLEDIGT, 2s gehalten, schaltet das Netzteil ein, und der Lauf zählt das Halten herunter, das das Profil nennt |
| `before_menu` | fragt nach Ablauf der Einstiegszeit, mit versorgtem ESC und dem Knüppel in der Einschaltstellung. Ein Schritt mit `starts_menu` ist die Handlung, die das Menü startet, und der Lauf zählt die Pieptöne ab dem Moment, in dem er fragt (siehe unten); jeder andere wartet auf ERLEDIGT |
| `during_menu` | kann den Zeitpunkt nicht kennen: das Profil läuft nicht, `Handgriff` |
| `before_power_off` | hält nach der letzten Bewegung des Speicherns an, mit versorgtem ESC und dem Knüppel, wo das Speichern ihn ließ, und schaltet das Netzteil erst auf ERLEDIGT aus. Berühre den ESC nicht; beobachte seine Bestätigung des Werts (Pieptöne, LED) |
| `after_programming` | zeigt ihn auf dem Ergebnis |

Ein Profil mit Handgriffen zeigt im Kopf seiner Punktliste in Bernstein MANUELLER
EINGRIFF NÖTIG. Ein Tippen öffnet die Schritte über dem ganzen Bildschirm:
wann jeder fällig ist, was er ist und ob der Lauf danach fragt. Beim ersten
Öffnen des Profils nach einem Start erscheinen sie von selbst; OK schließt
sie.

![Ein Profil mit Handgriffen](img/de/motor-stick-hand.png)

![Seine Handgriffe](img/de/motor-stick-hand-info.png)

Die Warnung vor dem Lauf nennt die Schritte vor dem Einschalten und die
Zeitpunkte weiterer Unterbrechungen. Die Schritte erscheinen und
2s HALTEN: STARTEN zählt nur, solange AUS bestätigt ist: durch einen
höchstens 1000ms alten Messwert (`ESC_STICK_STALE_MS`), in dem das Netzteil
selbst seinen Ausgang als aus meldet, mit höchstens 20mA über 200ms. Bis
dahin fordert die Warnung zum Ausschalten auf. Ein begonnenes Halten wird
abgebrochen, sobald diese AUS-Bestätigung fehlt.

Der Lauf fordert anschließend selbst AUS an. Er schaltet nichts ein und
fordert keinen Handgriff für einen unversorgten ESC an, bevor seine eigenen
Messwerte AUS bestätigen. Das Ergebnis und die Schritte nach dem Lauf
weisen darauf hin, den ESC erst zu berühren, wenn das Netzteil AUS meldet.

![Die Warnung mit einem Schritt vor dem Einschalten](img/de/motor-stick-hand-warning.png)

Schritte, die nicht alle ganz auf die Warnung passen (jeder auf zwei
Zeilen umbrochen, über 2s HALTEN: STARTEN), erscheinen nicht
abgeschnitten: die Warnung zählt sie und bietet ALLE HANDGRIFFE neben
2s HALTEN: STARTEN an. 2s HALTEN: STARTEN zählt erst, wenn ALLE HANDGRIFFE
über dieser Warnung geöffnet und mit OK geschlossen wurde; das Halten
bestätigt so jeden Schritt, und eine neue Warnung fragt wieder danach.

![Vier Schritte vor dem Einschalten, unter ALLE HANDGRIFFE zu lesen (ein Beispielprofil)](img/de/motor-stick-hand-steps.png)

Eine Aufforderung während des Laufs überdeckt die Seite. Sie zeigt den
Handgriff, den Zustand des Netzteils, die Knüppelstellung und die Wartezeit.
Mit ERLEDIGT setzt du den Lauf fort. Die Taste bleibt die ersten 1000ms
gesperrt (`ESC_STICK_HAND_MIN_MS`), damit ein Tipp für den vorherigen
Schritt nicht zugleich den nächsten bestätigt. Sie wirkt im nächsten
Frame, nachdem STOP, der Zustand MOTOR EIN, die Verbindung und das Netzteil
geprüft wurden. Vor einem Einschalten schaltet ERLEDIGT danach das Netzteil
ein und ist dort darum eine Halte-Taste von 2s, mit der Überblendung von
NETZTEIL EIN von Grün nach Rot, gezählt ab einem Druck nach den ersten
1000ms; Loslassen vor 2s zeigt `Halte 2s, um den Schritt vor dem
Einschalten der Versorgung zu bestätigen.` Ein Berührungsverlust, der nach
diesem Halten gefunden wird, bevor das Netzteil als eingeschaltet gelesen
wird, beendet den Lauf mit ausgeschaltetem Netzteil und MOTOR AUS. ERLEDIGT
der anderen Schritte nimmt ein Tippen. ABBRECHEN und STOP im Band beenden den Lauf.

Ohne ERLEDIGT innerhalb von 60s (`ESC_STICK_HAND_WAIT_MS`) endet der Lauf mit
NICHT BESTÄTIGT. Während des Wartens gelten dieselben Regeln wie sonst: Bei
eingeschaltetem Ausgang überwacht der Lauf das Netzteil und seine Messwerte.
Jedes Ende setzt das Gas auf MIN, schaltet das Netzteil und den Motor aus.

![Der Lauf wartet auf den Jumper](img/de/motor-stick-hand-prompt.png)

**Bevor das Netzteil ausschaltet.** Ein Kontronik-ESC bestätigt einen
gespeicherten Modus durch eine wiederholte Pieptonfolge, etwa sieben
Pieptöne für Modus 7. Die Handbücher nennen dies Kontrollausgabe und
verlangen, den Akku erst danach abzustecken. SPEICHERN (vorgegeben 2000ms)
kann vor dem Ende einer langen Wiederholung ablaufen. Jedes Profil für einen Kontronik-ESC, das läuft, und die fünf
unten tragen einen Schritt `before_power_off`: nach der letzten Bewegung
des Speicherns hält der Lauf den ESC versorgt, den Knüppel, wo das
Speichern ihn ließ, und bittet den Bediener, den ESC zu beobachten und
ERLEDIGT zu tippen, sobald die Bestätigung zu Ende ist; ERLEDIGT schaltet
das Netzteil aus, und der Lauf endet oder schaltet aus und ein wie jeder
andere. Die Abfrage sagt, dass der ESC versorgt ist und nicht berührt
werden darf. Kein ERLEDIGT innerhalb von 60s beendet den Lauf mit NICHT
BESTÄTIGT. Dieses Ende, und jedes andere ab der Auswahl des Werts --
während der ESC speichert (SPEICHERN) oder während der Schritt gefragt
ist --, schaltet das Netzteil während des Speicherns oder der Bestätigung
aus, und das Ergebnis sagt, dass der Modus womöglich nicht gespeichert
ist, und markiert die Änderung UNKLAR statt AUSGEFÜHRT: die Zählung der
ausgeführten Auswahlen lässt sie aus, und liegt sie hinter der vierten
Änderung, zählt die letzte Zeile sie (`UND 2 WEITERE, 1 AUSGEFÜHRT, 1 UNKLAR`). Dasselbe gilt
für jedes Profil, dessen Wert durch Bewegungen nach der Auswahl
gespeichert wird (`scheme.store`, `after_select`), mit oder ohne einen
solchen Schritt, bis die letzte dieser Bewegungen gemacht ist.

Ein KOBY, JIVE Pro, KOLIBRI, KONTROL-X / KOLIBRI-X oder KOSMIK, der vor
dem Ende dieser Bestätigung seine Versorgung verliert, wertet die
Programmierung als abgebrochen und sperrt sich: 8-fach Blinken an einem
KONTROL-X (Kontronik_Kontrol-X_Kolibri-X.pdf S. 4, S. 11), 9-fach an KOBY,
JIVE Pro oder KOLIBRI, 10-fach an KOSMIK. Ihr Schritt kennzeichnet das
(`"locks": true`), und dort sagen Abfrage und Ergebnis, dass der ESC
gesperrt sein kann und geprüft werden muss, bei jedem Schritt vor dem
Ausschalten eines solchen Profils, bis alle bestätigt sind, nicht nur
bei dem, der es kennzeichnet. Von den fünf läuft
KONTROL-X; die anderen zeigen den Schritt in ihrer Liste der Handgriffe.
Die übrigen Kontronik-Handbücher nennen keine Sperre für ein Ausschalten
während der Wiederholung.

![Der Lauf wartet auf die Bestätigung des ESCs](img/de/motor-stick-hand-end.png)

![Kein ERLEDIGT: der ESC kann gesperrt sein](img/de/motor-stick-hand-locked.png)

**Die Handlung, die das Menü startet.** Ein Profil kennzeichnet den
Schritt, dessen Handlung die Modusfolge startet, mit `"starts_menu": true`;
ein Schritt ohne das wartet auf ERLEDIGT, wo er auch steht. 16 Profile für
Kontronik-ESCs kennzeichnen ihren letzten Schritt `before_menu`: der ESC
beantwortet den
abgezogenen Jumper oder den gedrückten Taster mit einer Dreitonfolge und gibt
danach Modus 1, 2, 3 ... aus (zum Beispiel Kontronik_Jazz.pdf S. 6,
"Jumper abziehen", gefolgt von der Tonfolge und der Folge;
Kontronik_Pix1000_3000.pdf S. 4 Schritte 5 und 6, "Taster drücken",
gefolgt von den absteigenden Pieptönen und der Folge; KOSMIK S. 8 Schritt 6).
CYBER-Line und HELI-Line, deren Jumper beim Anstecken des Akkus abgezogen
wird und die etwa 5s auf ein Signal warten, kennzeichnen ihn nicht. Die
Hand des Bedieners ist dann am ESC, nicht am Bildschirm. Deshalb zählt
der Lauf die Pieptöne ab dem Moment, in dem er nach diesem Schritt fragt,
mit dem Knüppel in der Einschaltstellung:

- Der Schritt gilt als erledigt, sobald eine Gruppe gemäß der
  Reihenfolgeregel auf die vorherige folgt (das Menü läuft) oder du
  ERLEDIGT drückst, je nachdem, was zuerst eintritt. Die Dreitonfolge des ESC ist eine
  Gruppe von 3 und nicht in Folge mit Modus 1, er zählt also nicht.
- Die Regeln der ruhigen Leitung und der Reihenfolge gelten ab der Frage:
  keine Gruppe zählt vor GRUPPENPAUSE Stille, und auf einen Wert wird erst mit
  der dritten Gruppe in Folge reagiert. Auf eine angeschnittene erste
  Gruppe wird nie reagiert.
- STILLE und ZEITLIMIT laufen ab dem Moment, in dem der Schritt erledigt
  ist; bis dahin schweigt der ESC planmäßig. Kein erledigter Schritt
  innerhalb von 60s beendet den Lauf mit NICHT BESTÄTIGT.
- Der Knüppel bewegt sich nicht, solange nach dem Schritt gefragt wird. Ein
  Profil, dessen Menü in einer anderen Stellung als der Einschaltstellung
  ruht (`scheme.listen` abseits des Einstiegs, oder ein Wert, der
  abseits von `scheme.listen` eingeschaltet wird), bräuchte eine Bewegung
  unter der Hand des Bedieners an einem versorgten ESC, und erst auf
  ERLEDIGT zu warten, verlöre die Gruppen, die die Handlung startet.
  Generator und Kartenleser lehnen eine solche Datei ab
  (`manual[0].starts_menu: the menu rests elsewhere (scheme.listen)`), und
  der Ablauf lehnt ein anders gebautes Profil als `Menü startet außerhalb der Ruhestellung` ab.

Um einen Schritt an einem versorgten ESC wird nur mit dem Knüppel in der
Motor-Aus-Stellung gebeten: MIN, oder MID, wo das `entry_throttle` eines
Werts sie nennt, die Motor-Aus-Stellung des Handbuchs in der Mitte. Ein
Profil, dessen Schritt `at_power_up` oder `before_menu` mit einem Einstieg
auf MID oder MAX kommt, läuft nicht, `Handgriff`, und ein Wert, den es bei
MAX einschalten würde, wird ebenso abgelehnt. Die 60s geben dir Zeit, den ESC zu erreichen. Sie sagen nicht aus, wie
lange der ESC selbst wartet. Wie lange ein ESC auf
seinen Einstiegs-Jumper oder -Taster wartet, nennen nur die Handbücher von
HELI JIVE und JIVE Pro: 10s nach dem Einschalten, und keines der beiden
Profile läuft. Spätere Schritte eines Ablaufs haben eigene Fenster, und
auch von diesen Profilen läuft keines: OPTO, BEC und OPTOMAX nehmen den
Starttaster innerhalb von ca. 5s nach dem Doppel-Signal
(Kontronik_Opto.pdf S. 3, Kontronik_BEC.pdf, Kontronik_Optomax.pdf), 3P
den Jumper abgezogen und wieder gesteckt innerhalb von ca. 5s nach dem
Ende der zweiten Phase (Kontronik_3P_de.pdf), und CYBER-Line den Jumper
wieder gesteckt während ca. 30s Signalen.

Das Ergebnis eines Laufs nennt die Schritte `after_programming` des
Profils in zwei Zeilen unter den Änderungen; brauchen sie mehr, sagt es
stattdessen, wie viele es sind. Endet ein Lauf eines Profils mit solchen
Schritten, öffnen sich seine Schritte von selbst, alle, auch wenn ein
Tippen im selben Frame das Ergebnis schon geschlossen hat,
und MANUELLER EINGRIFF NÖTIG im Kopf des Ergebnisses öffnet sie wieder.

![Vier Handgriffe nach dem Programmieren, über dem Ergebnis (ein Beispielprofil)](img/de/motor-stick-hand-after.png)

Nach einem abgebrochenen Lauf mit einem Handgriff vor oder beim
Einschalten fordert das Ergebnis zur Prüfung des ESC auf. Ein für den Lauf
gesteckter Jumper kann noch vorhanden sein.

24 Profile haben Handgriffe: die 22 Familien der Kontronik-ESCs,
`turnigy-aquastar` und `greatplanes-electrifly-c-series`. 10 laufen, jedes auch mit seinem
Schritt, bevor das Netzteil ausschaltet:

| Profil | Schritte | Werte, bei MID eingeschaltet |
| --- | --- | --- |
| `kontronik-3sl` | Jumper vor dem Einschalten auf, nach 2s oder der Dreitonfolge ab | Modus 6 |
| `kontronik-beat` | Jumper auf 2 beliebige der 3 Kontakte, ab nach 2s oder den Pieptönen | Modi 6, 8 |
| `kontronik-beat-car` | wie BEAT | Modi 2 bis 6, 8 |
| `kontronik-beat-fai` | wie BEAT | keine |
| `kontronik-jazz` | JAZZ: Jumper wie BEAT; MINIJAZZ: Taster nach 2s oder den Pieptönen | Modi 6, 8 |
| `kontronik-kontrol-x` | Taster unter dem Schrumpfschlauch nach 2s oder den Pieptönen; der Schritt vor dem Ausschalten kennzeichnet die Sperre | Modus 3 |
| `kontronik-pix` | Taster mit der Aufschrift Taster nach 2s oder den Pieptönen | keine |
| `kontronik-smile` | Taster drücken und loslassen nach 2s oder den Pieptönen | Modus 6 |
| `kontronik-star-line` | Jumper vor dem Einschalten auf, nach 5s oder den Pieptönen ab | Modus 6 |
| `kontronik-sun-plus` | Taster nach den Pieptönen: 2s, 5s bei Modi 4 bis 6 | Modus 6 |

Die anderen 14 zeigen ihre Schritte und nennen den Grund in ihrer Zeile:
`Handgriff` bei `kontronik-3p`, `kontronik-cyber-line`,
`kontronik-heli-line`, `kontronik-mini20` und `kontronik-optomax`, deren
Jumper oder Brücke während des Menüs bewegt wird, und bei
`turnigy-aquastar`, dessen Schalter bei Vollgas eingeschaltet wird; bei den
übrigen der Grund ihres Menüs.

### Die Signalsäule

Rechts auf der Ablaufkarte und dem Ergebnis steht eine Signalsäule: Rot
über Grün auf einem hellgrauen Fuß. Die beiden Leuchten zeigen Folgendes:

- **Grün** leuchtet, solange der Pieptondetektor einen Puls hält: vom
  Messwert, der über Grundwert plus SCHWELLE stieg, bis zu dem, der unter
  Grundwert plus SCHWELLE minus HYSTERESE fiel. Jeder Puls schaltet es ein, ob auf
  seine Gruppe später reagiert wird oder nicht. Ein Puls, kürzer als ein
  Frame, ist trotzdem zu sehen: Grün bleibt mindestens 150ms
  (`ESC_STICK_BEEP_LIGHT_MS`) an, ab dem Frame, der den Puls zuerst sieht.
  Am Phasenabgriff ist jeder Piepton, der beim Lauf ankommt, ein solcher
  Puls: Grün leuchtet 150ms ab dem Frame, der ihn übergibt, nach seinem Ende.
  Auf dem Ergebnis ist Grün aus.
- **Rot** leuchtet auf einem Ergebnis, dessen Lauf endete, weil etwas nicht
  wie erwartet war, und bleibt bis OK an. Die Gründe stehen unter
  [Wie ein Lauf endet](#wie-ein-lauf-endet). Bei FERTIG und bei den Enden,
  die ein Bediener wählt, bleibt es aus: gedrücktes STOP, ABBRECHEN oder das
  Home-Feld und das Verlassen des Bildschirms. Ein Stopp, den der Prüfstand selbst auslöst,
  PRÜFSTAND GESTOPPT, schaltet es ein.

Ändert sich eine der beiden Leuchten, werden beide Bildpuffer neu
gezeichnet.

## Was ein Lauf tut

| Phase | Gas | Netzteil | Endet |
| --- | --- | --- | --- |
| MOTOR SCHALTET EIN | MIN | aus, angefordert aus | wenn der Prüfstand MOTOR EIN meldet; das Einschalten abgelehnt: sofort MOTOR GING NICHT AN; nach 3000ms: MOTOR GING NICHT AN. An den Ausgängen des Servo Moduls, solange seine Einschaltkarte wartet, auf die 11000ms des Paars; die 3000ms zählen ab der Antwort der Karte; eine aufgegebene oder abgelehnte Karte: sofort MOTOR GING NICHT AN |
| SIGNAL | MIN, dann Einschaltstellung | aus | der Knüppel bleibt auf MIN, bis das Netzteil in Messwerten seit der Ausschaltanforderung des Laufs aus meldet (sein eigener Zustand aus, der Strom 200ms lang bei höchstens 20mA), geht dann in die Einschaltstellung und bleibt dort 1000ms, damit der ESC das Signal beim Start sieht; nicht innerhalb von 3000ms aus: NETZTEIL BLEIBT EIN. Hat sich der Knüppel bewegt, beendet ein Messwert mit Ausgang an oder Strom oben den Lauf sofort mit NETZTEIL BLEIBT EIN, 1000ms ohne Messwert mit KEINE MESSWERTE |
| HANDGRIFF | Einschaltstellung | aus, gemeldet aus | vor einem Einschalten mit fälligem Schritt, erst gefragt, wenn das Netzteil aus meldet: ERLEDIGT, dann EINSCHALTEN; kein ERLEDIGT in 60s: NICHT BESTÄTIGT; ein Messwert mit Ausgang an oder Strom oben: sofort NETZTEIL BLEIBT EIN; 1000ms kein Messwert: KEINE MESSWERTE |
| EINSCHALTEN | Einstiegsstellung | an | wenn ein Messwert den Ausgang an meldet; das ON abgelehnt: sofort EINSCHALTEN NICHT BESTÄTIGT; nach 3000ms: EINSCHALTEN NICHT BESTÄTIGT |
| MENÜEINSTIEG | Einstiegsstellung | an | MENÜEINSTIEG nach dem Einschalten: das `entry_hold_ms` des Werts, sonst das `hold_ms` des Profils, wo es eines nennt, und nicht kürzer als das längste `hold_ms` eines Schritts `at_power_up` |
| HANDGRIFF, SPANNUNG EIN | Einschaltstellung | an | nach MENÜEINSTIEG mit einem fälligen Schritt `before_menu`, der nicht der Start des Menüs ist: ERLEDIGT, dann der nächste Schritt oder das Menü; kein ERLEDIGT in 60s: NICHT BESTÄTIGT. Nach dem letzten Schritt wird aus PUNKTE oder WERTE gefragt, schon zählend |
| WARTEN AUF DEN ESC | wo es speicherte | an | nach SPEICHERN mit einem fälligen Schritt `before_power_off`: ERLEDIGT, dann der nächste solche Schritt oder das Netzteil aus (AUS- UND EINSCHALTEN oder AUSSCHALTEN); kein ERLEDIGT in 60s: NICHT BESTÄTIGT, und das Ergebnis sagt, dass der ESC gesperrt sein kann |
| PUNKTE | Ruhestellung | an | eine Punktgruppe in Reihenfolge nennt einen gewünschten Punkt: die Auswahlbewegung |
| WERTE | wo die letzte Bewegung es ließ | an | eine Wertgruppe in Reihenfolge nennt den gewünschten Wert: die Wertbewegung |
| SPEICHERN | die Wertbewegung, dann die Speicherbewegung, dann die eigenen Bewegungen des Werts (`after_select`) | an | nach SPEICHERN, und nach SPEICHERN noch einmal für jede Bewegung: die Speicherbewegung des Profils, dann jede des Werts |
| AUS- UND EINSCHALTEN | wo es speicherte, dann Einstiegsstellung | aus | das Netzteil meldet den Ausgang aus und den Strom 200ms unten, dann AUSSCHALTZEIT (mindestens 1000ms) in der Einstiegsstellung, dann wieder EINSCHALTEN; nicht innerhalb von 3000ms aus: NETZTEIL BLEIBT EIN. Hat sich der Knüppel bewegt, beendet ein Messwert mit Ausgang an oder Strom oben den Lauf sofort mit NETZTEIL BLEIBT EIN, 1000ms ohne Messwert mit KEINE MESSWERTE; das nächste Einschalten oder ein Schritt davor braucht einen Messwert, nicht älter als 1000ms |
| AUSSCHALTEN | wo es speicherte | aus | das Netzteil meldet den Ausgang aus und den Strom 200ms unten; nicht innerhalb von 3000ms: NETZTEIL BLEIBT EIN |
| FERTIG | MIN | aus | Motor ausgeschaltet |
| ABGEBROCHEN | MIN | aus | Motor ausgeschaltet, alles in einem Schritt |

MIN, MID und MAX sind 0, 50 und 100% des Stellbereichs des Gasausgangs. Die
Ruhestellung ist `scheme.listen` des Profils, oder die Einstiegsstellung, wo
es keines hat. Ein zweistufiges Menü (`value_select` gesetzt) wählt den
Punkt mit `select` und speichert den Wert mit `value_select`, dann zählt es
wieder Punkte; ein einstufiges Menü zählt Werte und speichert mit `select`,
gefolgt von der Bewegung `scheme.store` des Profils, wo es eine nennt. Ein
Profil mit `"changes_per_entry": "one"` nimmt eine Änderung je Einschalten,
also schaltet ein Lauf mit mehreren Änderungen das Netzteil zwischen ihnen
für AUSSCHALTZEIT aus.

Ein Lauf, der wie geplant endet oder die Versorgung aus- und einschaltet,
schaltet zuerst das Netzteil aus und lässt den Knüppel, wo er gespeichert
hat. Er bewegt ihn erst, wenn das Netzteil selbst den Ausgang aus meldet,
in Messwerten, die nach der Anforderung genommen sind, mit dem Strom
200ms lang bei höchstens 20mA (`ESC_STICK_OFF_MA`,
`ESC_STICK_OFF_SETTLE_MS`). Das OFF des Panels ist eine Anforderung: der
PD mini schaltet einen Link-Austausch und eine Modultransaktion später ab,
und bis dahin ist der ESC versorgt und in seinem Menü.

Zwei Teile dieser Regel sind nicht gemessen:
- Der Strom, den der PD mini bei ausgeschaltetem Ausgang meldet. Die Regel
  nimmt unter 20mA an. Ein Modul, das mehr meldet, beendet jeden geplanten
  Lauf mit ABGEBROCHEN und NETZTEIL BLEIBT EIN, und ein Lauf mit einer Änderung je
  Einschalten kommt nie zur zweiten Änderung.
- Wie lange der ESC aus seinen Eingangskondensatoren weiterläuft, nachdem
  der Schalter des PD mini geöffnet hat. Der Strom zeigt, dass der Schalter
  offen ist, nicht, dass der ESC aus ist. Die Wartezeit von 200ms bestätigt nicht, dass der ESC aus ist. Zum
  Beispiel brauchen 2000µF bei 30mA rund 270ms, um um 4V zu fallen. Eine
  größere Kapazität braucht unter denselben Bedingungen länger.

Jede Bewegung wird über dieselben Wege wie die Befehle auf MOTOR & ESC gesendet:
das Einschalten über dieselben Regeln, THROTTLE an die Gaskanäle und das
Netzteil über das eigene ON und OFF von SUPPLY. Nichts umgeht STOP oder die
Regeln zum Einschalten.

## Woher die Pieptöne kommen

Ein Lauf legt seine Quelle beim Start fest und behält sie bis zu seinem
Ende. Er wechselt die Quelle nicht, während er läuft.

| Quelle | Genutzt, wenn START den Lauf beginnt | Jeder Piepton ist |
| --- | --- | --- |
| der Phasenabgriff | der Abgriff ist unter SETUP > SENSORS eingeschaltet und seine Erfassung läuft: Bit 0 der Flags von TONE, aus einem Statuslesen, das jünger als 500ms ist, mit einer Fensternummer, die sich innerhalb von 1500ms bewegt hat | ein Piepton, den der IOmcu an der Motorleitung gemessen hat: sein erster Anstieg in ms seit dem Start der Erfassung und seine Länge auf 0,1ms, auf der Uhr des IOmcu |
| ein INA3221-Kanal | der Abgriff läuft nicht, und ein Fenster des niedrigsten Kanals eines bestückten Bausteins mit Shunt, der NETZTEIL misst, kam innerhalb der letzten 1000ms (`ESC_STICK_STALE_MS`) an | ein Puls in den 50-ms-Fenstern des Kanals, der höchste Strom jedes Fensters |
| keine | keins von beiden | START wird abgelehnt |

Der Strom des PD mini selbst ist keine Quelle. Er misst alle 100 bis 152ms
(152ms auf dem Prüfstand, der es gemessen
hat), und ein kurzer Piepton des Flycolor FlyDragon Lite 40A dauert
127,9ms: ein Piepton kann zwischen zwei Messwerte fallen. Der PD mini
versorgt den ESC weiterhin, und seine Messwerte entscheiden weiterhin jede
Netzteilregel des Laufs: Ausgang an, Ausgang aus mit dem Strom unten, KEINE
MESSWERTE und NETZTEIL BLEIBT EIN.

**Der Abgriff.** Jeder Frame übergibt dem Lauf die Pieptöne, die seit dem
Frame davor ankamen, den ältesten zuerst, und danach den Status des
Abgriffs. In die Gruppen gehen die Zeiten des IOmcu, nicht der Zeitpunkt,
zu dem das Panel den Piepton las. Eine Gruppe endet nur auf einen Status,
der sagt, dass nichts klingt, gelesen alle 40ms (`TONE_LINK_READ_MS`):

- kein Piepton im Gang (Bit 3 der Flags von TONE gelöscht) und kein Ton im
  letzten 8-ms-Fenster (Bit 4 gelöscht);
- die neueste Pieptonnummer ist der letzte Piepton, den der Lauf übernommen
  hat, also ist kein Piepton, den der IOmcu abgeschlossen hat, noch auf dem
  Weg zum Panel;
- dieses Fenster endet GRUPPENPAUSE oder mehr nach dem Ende des letzten
  Pieptons, auf der Uhr des IOmcu.

Ein Piepton, der GRUPPENPAUSE nach dem vorigen noch klingt, hält seine
Gruppe offen und kommt in sie, wenn er ankommt. Das Ende kommt so spät wie
das Statuslesen, das die Stille zeigt, durch die Altersgrenze des Status
unter 500ms, und nie vor der Stille. Eine Gruppe, deren Ende erst der
nächste Piepton zeigt, weil vor diesem Piepton kein solcher Status ankam,
gilt als unklar, und auf sie wird nicht reagiert: eine Bewegung käme dann
erst, wenn die nächste Gruppe schon begonnen hat. Die Tonhöhe
wird angezeigt und nicht benutzt. Ein Lauf, der am Abgriff zählt, endet:

- mit PIEPTON VERLOREN, wenn eine Pieptonnummer fehlt: der Verlustzähler
  des IOmcu oder der Zähler der verpassten Pieptöne des Panels steigt, die
  Erfassung läuft über, oder zwischen zwei Frames kamen mehr als 4
  Pieptöne an (die Anzeige hält die neuesten 4);
- mit ABGRIFF ANGEHALTEN, wenn ein Statuslesen sagt, dass die Erfassung
  nicht läuft, oder keines, das jünger als 500ms ist, sagt, dass sie läuft,
  oder 1000ms lang kein Zustand des Abgriffs beim Lauf ankam.

**Der INA3221.** Die Fenster werden nach ihrer Nummer getaktet, 50ms
auseinander auf der Uhr des IOmcu. Der IOmcu liest jeden Kanal mit Shunt
außer dem 1-kHz-Servokanal reihum, einen je Millisekunde: 1000 / n Messwerte
je Sekunde für jeden von n solchen Kanälen, 4ms auseinander bei 4 davon,
11ms bei allen 11. Jeder Messwert ist eine Wandlung von 140µs für die
Shuntspannung und 140µs für die Busspannung, Mittelung 1
(`INA3221_CONFIG_BENCH_ALL`, 0x7007); ein Fenster enthält also 4 bis 50
Messwerte, und sein höchster Strom zeigt einen Piepton an jeder Stelle
darin. Ein Messwert am oberen Ende des Bereichs, 1,638A an einem
0,1-Ω-Shunt, zählt als hoher. Ein Lauf, der am INA3221 zählt, endet mit
INA3221 VERLOREN, wenn 1000ms lang kein neues Fenster ankam, während der
ESC versorgt ist oder bevor er versorgt wird.

## Wie die Pieptöne gezählt werden

Die Regeln unten gelten für beide Quellen, außer wo eine Regel eine nennt.

- **Grundwert.** Nur INA3221. Während MENÜEINSTIEG, ab 500ms nach dem Einschalten, ist der
  Grundwert der niedrigste gelesene Strom. Ein Piepton kann ihn nicht
  anheben. Während das Menü gezählt wird, folgt der Grundwert ruhigen
  Messwerten um 1/16 des Unterschieds je Messwert.
- **Piepton.** INA3221: ein Fenster über Grundwert plus SCHWELLE beginnt einen
  Puls; eines unter Grundwert plus SCHWELLE minus HYSTERESE beendet ihn.
  Abgriff: jeder Piepton, den der IOmcu meldet.
- **Längen.** INA3221, in Fenstern: Die Mindestzahl der Fenster ergibt sich aus
  PIEPTON MIN beziehungsweise PAUSE MIN und dem längsten beobachteten
  Abstand. Enthält ein Puls oder eine Pause zu wenige Fenster, wird
  die Gruppe ungültig. Dasselbe gilt, wenn erstes und letztes Fenster
  eines Pulses mehr als LANG MAX auseinanderliegen. Abgriff, gemessen: ein
  Piepton kürzer als PIEPTON MIN oder länger als LANG MAX, oder eine Stille
  davor kürzer als PAUSE MIN, macht seine Gruppe ungültig. In beiden Fällen
  zählt ein Piepton ab LANG als langer Piepton. Er macht die Gruppe ungültig, wenn das Profil keine
  langen Pieptöne vorsieht oder wenn er nach einem kurzen Piepton folgt.
- **Gruppe.** Stille von GRUPPENPAUSE nach dem letzten Puls beendet eine
  Gruppe. Ihre Zahl sind die kurzen Pieptöne plus `long_equals_short` für
  jeden langen.
- **Erst Stille.** Wenn eine Phase zu hören beginnt, wird keine Gruppe
  gezählt, bevor GRUPPENPAUSE Stille gehört ist; die erste Gruppe ist also
  ganz und nicht das Ende einer schon laufenden.
- **Reihenfolge.** Eine Gruppe passt zur Folge, wenn ihre Zahl um eins
  größer als die vorherige ist oder wenn auf die höchste Nummer der
  Schleife die niedrigste folgt. Wiederholt das Profil jede Gruppe
  (`repeat` über 0), ist dieselbe Zahl erneut zulässig, sofern schon die
  vorherige Gruppe zur Folge passte, höchstens jedoch `repeat`-mal. Eine
  Gruppe löst nur dann eine Auswahl aus, wenn sie und die vorherige zur
  Folge passen. Damit müssen drei aufeinanderfolgende Gruppen die
  Reihenfolge bestätigen. Eine Zahl, die ein verlorener Piepton
  falsch macht, ist kleiner als die wahre, also ist sie nur in Reihenfolge,
  wenn die Gruppen davor auch falsch waren. Ein verlorener Piepton übergeht
  deshalb seine Gruppe, und die nächste Schleife wird genutzt; eine falsche
  Auswahl braucht einen verlorenen Piepton in jeder von drei Gruppen
  hintereinander, oder, in einem Menü mit wiederholten Gruppen, eine ganz
  verlorene Gruppe und einen verlorenen Piepton in der nächsten.
- **Schleifenmarke.** Setzt das Profil `loop_marker`
  ([ESC-Profile](EscProfiles-de.md)), spielt der ESC zwischen der höchsten
  und der niedrigsten Nummer der Punkteschleife einen Ton, der kein Punkt
  ist, etwa die Melodie 12321 des FlyDragon. In der Punkteschleife wird
  eine Gruppe, die nicht zur Folge passt, direkt nach der in Reihenfolge
  erreichten höchsten Nummer übergangen: Sie bricht die Folge nicht und
  zählt nicht für sie, und die Gruppe danach passt nur als niedrigste
  Nummer der Schleife. Eine zweite Gruppe außer der Folge bricht sie. Die
  Werteschleifen übergehen keine Gruppe. Eine falsche Auswahl der
  niedrigsten Nummer entsteht dann auch, wenn die Marke oder diese Nummer
  ganz verloren geht und in der Gruppe danach ein Piepton fehlt.
- **Späte Fenster.** Nur INA3221. Ein Fenster, das mehr als das Kürzere von PIEPTON MIN
  und PAUSE MIN nach dem vorigen kommt, ist spät, ebenso eines, dessen Nummer
  ein übersprungenes Fenster zeigt, oder eines ohne Stromwerte: es macht die
  zugehörige Gruppe ungültig und unterbricht die bestätigte Reihenfolge. 3
  späte Fenster hintereinander beenden den Lauf mit MESSRATE. Die Fenster
  liegen 50ms auseinander; spät werden sie also nur bei PIEPTON MIN oder
  PAUSE MIN unter 50ms oder bei Fenstern, die das Panel nicht rechtzeitig
  abholt. Der Abgriff hat diese Regel nicht: seine Pieptöne sind nummeriert,
  und ein fehlender beendet den Lauf.

## Die Einstellungen

Öffne OPTIONEN in der Fußleiste der Seite eines Profils. Diese Werte werden
mit SPEICHERN mit den anderen Einstellungen gespeichert. Keine Vorgabe ist
gemessen. SCHWELLE und HYSTERESE gelten nur für den INA3221. Wo das Profil
eine Piepton- oder Pausenlänge nennt, kommt der Wert, den sie festlegt, aus
dem Profil und nicht aus der Einstellung
([Zeiten aus dem Profil](#zeiten-aus-dem-profil)).

| Einstellung | Vorgabe | Bereich | Was sie ist |
| --- | --- | --- | --- |
| Spannung | 0V | 0 bis 20V | die Spannung des Netzteils; 0 nimmt sie aus dem Profil |
| Strombegrenzung | 1,00A | 0,10 bis 3,00A | die Strombegrenzung des Netzteils während des Laufs |
| Piepton min | 200ms | 20 bis 2000ms | kürzester Piepton, den der ESC gibt |
| Pause min | 200ms | 20 bis 2000ms | kürzeste Stille zwischen zwei Pieptönen |
| Lang | 500ms | 50 bis 5000ms | ein Piepton ab dieser Länge ist ein langer |
| Lang max | 1500ms | 100 bis 10000ms | ein längerer Puls ist kein Piepton |
| Gruppenpause | 700ms | 50 bis 10000ms | Stille, die eine Gruppe beendet |
| Einstieg | 5000ms | 1000 bis 60000ms | Einschalten bis zum Menü, wo das Profil kein `hold_ms` nennt |
| Speichern | 2000ms | 0 bis 10000ms | gehalten an der letzten Auswahl vor dem Ausschalten |
| Ausschaltzeit | 3000ms | 500 bis 20000ms | Netzteil aus zwischen zwei Einstiegen |
| Stille | 10000ms | 1000 bis 60000ms | endet der Zeitraum ohne Piepton, wird der Lauf beendet |
| Zeitlimit | 180000ms | 5000 bis 600000ms | endet der Zeitraum ohne Auswahl einer gewünschten Gruppe, wird der Lauf beendet |
| Schwelle | 100mA | 10 bis 2000mA | über dem Grundwert: ein Piepton (INA3221) |
| Hysterese | 40mA | 0 bis 1000mA | unter der Schwelle minus diesem Wert: Stille (INA3221) |

Ein Lauf wird abgelehnt, nicht angepasst, wenn die Einstellungen sich
widersprechen: LANG höchstens PIEPTON MIN, LANG MAX höchstens LANG, GRUPPENPAUSE
höchstens PAUSE MIN, SCHWELLE höchstens HYSTERESE, MENÜEINSTIEG höchstens 500ms,
oder GRUPPENPAUSE plus das Kürzere von PIEPTON MIN und PAUSE MIN mindestens das
`within_ms` des Profils für seine Auswahl- oder Wertbewegung.

### Zeiten aus dem Profil

Ein Profil kann die Längen seiner Pieptöne und Pausen nennen
(`scheme.announce.beep_ms`, `long_ms`, `gap_ms`, `group_gap_ms`; siehe
[ESC-Profile](EscProfiles-de.md)). Wo es eine nennt, nimmt der Lauf die
Werte, die diese Länge festlegt, aus dem Profil, und die Werte der
Einstellungen gelten nicht. Wo es keine nennt, nimmt der Lauf die
Einstellungen unverändert. Jeder Wert liegt zwischen den beiden Längen, die
er trennt, mit einem Faktor 2 oder dem halben Abstand Reserve zu jeder
Seite:

| Das Profil nennt | Wert | Regel |
| --- | --- | --- |
| `beep_ms` S (und in einem `short_long`-Profil `long_ms` L) | PIEPTON MIN | S / 2 |
| | LANG | (S + L) / 2; ohne lange Pieptöne 2 x S |
| | LANG MAX | 2 x L; ohne lange Pieptöne 4 x S |
| `gap_ms` G | PAUSE MIN | G / 2 |
| `beep_ms` S, kein `gap_ms` | PAUSE MIN | die Einstellung oder S / 2, der kleinere Wert |
| `group_gap_ms` GG | GRUPPENPAUSE | (G + GG) / 2, mit G als 0, wo `gap_ms` null ist |

Die Werte sind in ms, abgerundet. Ein `short_long`-Profil mit `beep_ms`,
aber ohne `long_ms` legt keinen der drei fest. Der Lauf misst das Ergebnis
an denselben Regeln wie die Einstellungen und lehnt es unverändert ab, wo
es eine verletzt (oben), mit demselben Grund wie eine von Hand
eingegebene Einstellung.

PAUSE MIN weist nur eine Pause ab, die zu kurz ist, um echt zu sein. Nennt
ein Profil seine Pieptonlängen, aber keine Pause, nimmt der Lauf den halben
kurzen Piepton, wenn er unter der Einstellung liegt: Eine Menüpause unter
der Hälfte des eigenen kurzen Pieptons ist nicht plausibel. Der
Phasenabgriff meldet Anfang und Ende jedes Pieptons aus der Erfassung des
IOmcu, seine Pulspakete schon zusammengefasst, also ist eine Pause, die er
meldet, Stille zwischen zwei Pieptönen. Für den FlyDragon sind das 64ms
statt der Vorgabe von 200ms, unter die seine Pause fiele, wenn sie so kurz
ist wie sein Piepton von 128ms. Am INA3221 bleiben 64ms über dem Fenster
von 50ms, also löst MESSRATE (ein Fenster später als das Kürzere von
PIEPTON MIN und PAUSE MIN) nicht aus.

Die Karte oben über einem Lauf und seinem Ergebnis zeigt die Werte, an
denen der Lauf seine Pieptöne unterscheidet, PIEPTON MIN und LANG, hinter
Netzteil und Einstiegszeit, mit "(Profil)", wenn die Längen des Profils sie
festlegen, und mit "(Einstellung)", wenn die Einstellungen es tun. PAUSE
MIN fehlt dort: Auf Deutsch hat die Zeile keinen Platz dafür. Die
Seitenspalte der Seite eines Profils zeigt alle drei, wo das Profil seine
Pieptonlängen nennt, für den FlyDragon `PIEPTON MIN 64ms  LANG 256ms` und
darunter `PAUSE MIN 64ms (Profil)`; wo es keine nennt, fehlen die Zeilen
dort, damit die Werte des gewählten Punkts ihren Platz behalten. Die Liste
OPTIONEN behält die Einstellungen, wie sie gespeichert sind; ihre
Hilfezeilen sagen, dass sie gelten, wo das Profil keine Länge nennt.

2 Profile nennen Pieptonlängen: `flycolor-flydragon-lite` und
`flycolor-flydragon-lite-plus`, `beep_ms` 128 und `long_ms` 384, vom Phasenabgriff an einem Flycolor FlyDragon Lite 40A
an 7,6V (kurze Pieptöne 127,9ms bei 2090Hz, lange 383,7ms bei 1866Hz, kein
Piepton verloren). Ein Lauf auf einem der beiden nimmt:

| Wert | Aus | ms | Abstand zu den gemessenen Pieptönen |
| --- | --- | --- | --- |
| PIEPTON MIN | 128 / 2 | 64 | 63,9ms unter dem kurzen von 127,9ms |
| LANG | (128 + 384) / 2 | 256 | 128,1ms über dem kurzen, 127,7ms unter dem langen von 383,7ms |
| LANG MAX | 2 x 384 | 768 | 384,3ms über dem langen |
| PAUSE MIN | 128 / 2, unter der Vorgabe 200 | 64 | seine Pausen sind nicht gemessen; eine Pause von 128ms, so lang wie sein kurzer Piepton, liegt 64ms darüber |
| GRUPPENPAUSE | die Einstellung | 700 als Vorgabe | nicht gemessen |

LANG MAX bei 768ms legt auch STROM BLEIBT HOCH fest, nur am INA3221: ein
Puls länger als 1536ms.

## Das Netzteil

SPANNUNG 0 nimmt das `cells_min` des aus der Liste geöffneten Modells, wo
es eines nennt, sonst das niedrigste `cells_min` unter den Modellen des
Profils,
mit 3,8V je LiPo-Zelle (Lithium-Polymer) oder 1,2V je NiMH-Zelle
(Nickel-Metallhydrid): über der Abschaltung dieses Modells und unter dem
Maximum jedes Modells. Nennt keines der Modelle eine Zellenzahl, musst du
SPANNUNG selbst einstellen. Eine Spannung über der Grenze des Bildschirms SUPPLY oder
unter dem Minimum des Netzteils, und eine Strombegrenzung über der Grenze
von SUPPLY, werden abgelehnt. Die Sollwerte des Laufs werden die Sollwerte
des Bildschirms SUPPLY.

Die zulässigen Werte des Modells begrenzen die Sollwerte ebenfalls: in der
Modellzeile, auf der Profilseite und bei START, der letzten Prüfung vor dem
Einschalten:

| Sollwert | Abgelehnt, wenn | Die Zeile sagt | START sagt |
| --- | --- | --- | --- |
| SPANNUNG, oder die der Zellenzahl | über dem `v_max_mv` des Modells | `20.0V; ESC höchstens 8.4V` | `SPANNUNG 20.0V liegt über der ESC-Grenze von 8.4V.` |
| SPANNUNG, oder die der Zellenzahl | unter dem `v_min_mv` des Modells, wo genannt | `11.9V; ESC mindestens 12.0V` | `SPANNUNG 11.9V liegt unter der ESC-Untergrenze von 12.0V.` |
| STROMBEGRENZUNG | über dem `current_a` des Modells, wo genannt | `2.0A; ESC höchstens 1A` | `STROMBEGRENZUNG 2.0A liegt über der ESC-Grenze von 1A.` |

Ein Modell, das kein `v_max_mv` nennt, läuft, mit einer Warnung an Stelle
der Zusammenfassung seiner Zeile und als Hinweis neben START, in der
Warnfarbe:

| Sollwert | Die Zeile sagt | Der Hinweis sagt |
| --- | --- | --- |
| SPANNUNG von Hand | `Grenze unbekannt: Lies das Etikett des ESC.` | `SPANNUNG 7.4V: Prüfe die zulässige ESC-Spannung. Sie ist unbekannt.` |
| SPANNUNG 0, das Modell nennt keine Zellenzahl: die niedrigste der Familie steht dafür | `Grenze unbekannt: Lies das Etikett des ESC.` | `7.6V gehört zur kleinsten Zellenzahl dieser Baureihe. Prüfe die Grenze auf dem Etikett des ESC.` |

SPANNUNG 0 an einem Modell, das seine Zellenzahl, aber kein `v_max_mv`
nennt, läuft mit dieser Zellenzahl ohne Warnung: der eigenen Angabe der
Daten. Ein genanntes `v_min_mv` oder `current_a` gilt, ob `v_max_mv`
genannt ist oder nicht. Auf der
Seite der Familie ohne gewähltes Modell ist die Grenze das niedrigste
`v_max_mv` ihrer Modelle, unbekannt, wenn eines keines nennt, und die
niedrigste Eingangsspannung das höchste `v_min_mv`. STROMBEGRENZUNG geht
höchstens bis 3,0A; jedes Modell im Satz, das einen Strom nennt, ist für
4A oder mehr ausgelegt, also trifft diese Regel nur ein Kartenprofil.

## Welche Profile laufen

Der Ablauf unterstützt 26 der 74 Profile: 15
zweistufige und 11 einstufige. Mit den 20V des PD mini und den
vorgegebenen Grenzen öffnet die Liste 25 davon:
hobbywing-skywalker-v2-hv-opto braucht 22,8V. Auch 4 Modellzeilen von
Familien, die sich öffnen, werden bei 20V abgelehnt, jede mit 22,8V:
FLYFUN 130A und 160A HV OPTO V5 sowie Gecko 120A und 150A OPTO HV. 4
Zeilen öffnen mit der Warnung zur Grenze (siehe [Das
Netzteil](#das-netzteil)): das eine Modell von dualsky-xcontroller und von
kontronik-beat-car, die weder Zellenzahl noch Spannungsgrenze nennen und
deshalb SPANNUNG brauchen, und KOLIBRI-X 60 LV und 90 LV von
kontronik-kontrol-x, die mit der niedrigsten Zellenzahl der Familie
laufen. Ein Profil läuft, wenn es
`"automatable": "full"` ist, oder `"assisted"` mit Handgriffen, auf die der
Lauf warten kann (siehe [Handgriffe](#handgriffe)), vor dem Einschalten
betreten wird, mit `count`
oder `short_long` zählt und eine Auswahlbewegung hat. Eine Ruhestellung
außer der Einstiegsstellung braucht das `hold_ms` des Profils: die Bewegung
am Ende eines Einstiegs unbekannter Länge kann in einer anderen Stufe davon
landen. Ein zweistufiges Profil sagt zudem `item_then_value` an, seine
Bewegungen unterscheiden sich voneinander und von der Ruhestellung, und es
hat keine Speicherbewegung. Ein einstufiges Profil sagt `value` an, oder
`item` mit einem Punkt; nimmt eine Änderung je Einschalten; hat keine
Wertnummer in zwei Punkten; seine Auswahlbewegung unterscheidet sich von der
Ruhestellung, und seine Speicherbewegung, wo es eine hat, von der
Auswahlbewegung. Die Speicherbewegung darf die Ruhestellung sein: in den
Mode-Setups der YGE-ESCs geht der Knüppel zum Speichern zurück auf Minimum, wo er
ruhte.

| Die Zeile sagt | Warum |
| --- | --- |
| Handgriff am ESC erforderlich | `automatable` ist `assisted`, und das Profil nennt keinen Handgriff, nach dem der Lauf fragen könnte: ein Mensch liest eine LED oder steckt eine JetiBox an |
| Handgriff | ein Handgriff während des Menüs, oder einer an einem versorgten ESC mit dem Einstieg auf MID oder MAX |
| kein nutzbarer Programmierablauf | `automatable` ist `none` |
| Menü erst nach Einschalten | `scheme.entry.when` ist `after_power_on` |
| Melodie-Menü, Ja/Nein-Menü, Stickpositions-Menü, Menü eigener Art | `scheme.type` |
| Pieptöne nach Tonhöhe getrennt | `scheme.announce.encoding` ist `melody` oder `yes_no` |
| Punkt und Wert nutzen 1 Bewegung | `item_then_value` ohne `value_select`: welche Gruppe die Bewegung beantwortet, steht nicht fest |
| 2 Bewegungen ohne Wert-Pieptöne: ändere das Profil | `value_select` ohne `item_then_value` |
| mehrere Änderungen in einem einstufigen Menü | einstufig mit `"changes_per_entry": "many"` |
| gezählte Punkte in einem einstufigen Menü | einstufig, `item` angesagt, mehrere Punkte |
| Werte wiederholen sich bei mehreren Menüpunkten | einstufig, eine Wertnummer in zwei Punkten |
| Auswahlstellung entspricht der Ruhestellung | die Auswahlbewegung ist die Ruhestellung: keine Bewegung zu machen |
| Wert und Auswahl nutzen dieselbe Bewegung | zweistufig, `value_select` gleich `select` |
| Ruhebewegung festgelegt, aber keine Einstiegszeit | `scheme.listen` weicht von der Einschaltstellung ab und keine Zeit ist genannt: `hold_ms` ist null, der Wert hat kein `entry_hold_ms` und kein Schritt `at_power_up` hat ein `hold_ms`: die Profile für YGE-ESCs. Ein Profil, dessen Werte ein eigenes `entry_hold_ms` nennen, wird je Änderung beurteilt: eine ohne Zeit wird abgelehnt, die anderen laufen |
| Speicherbewegung bei zweistufigem Menü | zweistufig mit `scheme.store` |
| Speichern und Auswahl nutzen dieselbe Bewegung | einstufig, `scheme.store` gleich `select` |
| Menü startet außerhalb der Ruhestellung | ein Schritt mit `starts_menu`, und das Menü ruht abseits der Einschaltstellung: `scheme.listen` abseits des Einstiegs, oder ein Wert, der abseits davon eingeschaltet wird |
| benötigt 22.8V; Grenze 21.0V | die Spannung (SPANNUNG, oder die Zellenzahl des Profils) liegt über der Grenze von SUPPLY |

Ein auf der SD-Karte korrigiertes Profil steht mit seiner Korrektur in der
Liste.

## Wie ein Lauf endet

| Ergebnis | Ursache | Rote Leuchte |
| --- | --- | --- |
| FERTIG | jede Auswahl getroffen | aus |
| STOP | STOP gedrückt, im Band oder auf einer Seite, während des Laufs | aus |
| PRÜFSTAND GESTOPPT | ein Stopp, den der Prüfstand während des Laufs selbst auslöste: Touch 500ms ohne Antwort, Touch-Ereignisse verloren unter einem STOP-Druck oder unter dem Einschalten, oder die Ablehnung oder der Failsafe des IOmcu; das Band nennt, welcher | an |
| MOTOR AUSGESCHALTET | der Motor wurde ausgeschaltet | an |
| VERBINDUNG VERLOREN | der IOmcu antwortete irgendwann während des Laufs und hörte auf | an |
| NETZTEIL AUS | der Ausgang ging aus: eine Abschaltung, oder ein ON, das das Netzteil fallen ließ | an |
| NETZTEIL ANTWORTET NICHT | das Netzteil hört auf zu antworten | an |
| KEINE MESSWERTE | der Messwertzähler des Netzteils 1000ms unverändert | an |
| MESSRATE | 3 späte INA3221-Fenster hintereinander | an |
| INA3221 VERLOREN | 1000ms kein neues Fenster des INA3221-Kanals, während der ESC versorgt ist oder gleich versorgt wird | an |
| PIEPTON VERLOREN | der Phasenabgriff hat einen Piepton verloren, oder ein Piepton kam nicht beim Lauf an | an |
| ABGRIFF ANGEHALTEN | die Erfassung des Phasenabgriffs hat angehalten, oder kein Statuslesen sagt, dass sie läuft | an |
| MOTOR GING NICHT AN | nicht MOTOR EIN innerhalb von 3000ms, oder die Einschaltkarte des Servo Moduls aufgegeben oder abgelehnt | an |
| EINSCHALTEN NICHT BESTÄTIGT | der Ausgang nicht innerhalb von 3000ms als an gemeldet | an |
| NETZTEIL BLEIBT EIN | das Netzteil meldet den Ausgang nicht innerhalb von 3000ms nach der Anforderung des Laufs aus, mit dem Strom unten (beim Start, vor einem Einschalten oder am Ende), oder ein Messwert mit Ausgang an oder Strom oben, während nach einem Schritt an einem stromlosen ESC gefragt wird | an |
| TOUCH-SIGNAL VERLOREN | Touch-Ereignisse verloren, solange das Einschalten des Laufs noch nicht genommen oder MOTOR noch nicht EIN war | an |
| KEINE PIEPTÖNE | STILLE lang kein Piepton | an |
| STROM BLEIBT HOCH | ein Puls länger als zweimal LANG MAX | an |
| ZEITLIMIT | innerhalb von ZEITLIMIT auf keine gewünschte Gruppe reagiert | an |
| NICHT BESTÄTIGT | kein ERLEDIGT für einen Handgriff innerhalb von 60s | an |
| ABGEBROCHEN | ABBRECHEN, oder das Home-Feld während des Laufs | aus |
| SEITE VERLASSEN | der Bildschirm wurde verlassen | aus |

Die Spalte zur roten Leuchte entspricht `esc_stick_reason_is_fault()` in
`shared/esc/esc_stick_read.c`, ein Fall je Grund. `tools/check_docs.py` liest
diese Funktion und schlägt fehl, wenn diese Tabelle oder ihr englisches
Gegenstück etwas anderes sagt. TOUCH-SIGNAL VERLOREN ist an: Ereignisse gingen
verloren, sie wurden nicht gewählt.

STOP und PRÜFSTAND GESTOPPT kommen aus zwei Zählern, die das Panel führt:
jeder Stopp, und davon die gedrückten (`arming_stop_pressed()`, im selben
Aufruf wie der Stopp gezählt). Ein Lauf, der seit seinem Beginn mehr Stopps
als Drücke sieht, endet mit PRÜFSTAND GESTOPPT, damit ein Stopp des
Prüfstands nicht hinter einem Druck verschwindet, der mit ihm kam.

Jedes Ende setzt das Gas auf MIN, schaltet das Netzteil und den Motor aus. Ein
Abbruch führt alle drei Aktionen in einem Schritt aus. Ist STOP gesetzt, löse
ihn vor dem nächsten Lauf. Jeder neue Lauf erfordert seine eigene Warnung und
Bestätigung durch Halten, bevor er einschaltet.

## Die Leserate

Ein Messwert gilt als neu, wenn der Messwertzähler des Netzteils steigt.
Beim PD mini ist dies SAMPLES auf der Protokollseite SUPPLY: Der IOmcu
zählt dort die vom Modul beantworteten Ausgangsmessungen. Als Zeitpunkt
gilt das Lesen der Seite, bei dem der neue Zählerstand erstmals erscheint.
Der PD mini misst seinen Ausgang alle 100ms (`PDMINI_DISPLAY_MS`). Das
Panel liest die Seite alle 100ms (`SUPPLY_LINK_READ_MS`) innerhalb seines
Poll-Takts von 50ms. Neue Messwerte kommen daher mit Abständen von 100 bis
150ms an; zwischen zwei Seitenabfragen kann der Zähler um 2 steigen.

Bleibt der Zähler stehen, fehlen
neue Messwerte: Nach 1000ms folgt KEINE MESSWERTE, unabhängig davon, wie
aktuell die gelesene Protokollseite ist. Diese Messwerte entscheiden nur die
Netzteilregeln. Ein Piepton oder eine Lücke kürzer als etwa 200ms kann
zwischen zwei davon fallen; deshalb wird aus ihnen kein Piepton gezählt. Ob der
Strom des Moduls ein Augenblickswert oder ein Mittel über sein Intervall
ist, ist nicht bekannt.

Ein INA3221-Fenster ist neu, wenn seine Nummer steigt. Das Panel liest
SENSE_WIN_A oder SENSE_WIN_B in jedem Poll von 50ms, höchstens alle 40ms,
und reiht jedes Fenster des Kanals einmal ein; eine Nummer, die um mehr als
1 steigt, ist ein Fenster, das das Panel nie gesehen hat, und zählt als spät.
Wie oft das Panel auf dem Prüfstand ein Fenster verpasst, ist nicht gemessen.

## Simulation

Ist der PD mini in den OPTIONEN von SUPPLY ausgeschaltet, verwendet
SUPPLY die Netzteilsimulation des Panels. START wird in diesem Zustand wie
oben beschrieben abgelehnt. Der Modellcode enthält außerdem die folgende
ESC-Simulation. Während eines Stick-Laufs ist der Strom
dieses Modells ein simulierter ESC (`shared/esc/esc_sim.c`), der dem Profil
folgt: Einschalten in der Einstiegsstellung betritt das Menü nach dem
`hold_ms` des Profils (3000ms ohne), Gruppen laufen mit 250ms Pieptönen,
250ms Lücken, 800ms langen Pieptönen und 1500ms zwischen Gruppen, bei
150mA Ruhestrom und 600mA mehr je Piepton. Diese Werte sind Annahmen für die Simulation, keine Messwerte. Ein Profil mit `loop_marker` spielt vor jedem Durchlauf seiner Punkteschleife einen Ton von 808ms, auch vor dem ersten. Wo das Profil eine Speicherbewegung nennt, wird eine Auswahl
erst behalten, wenn der Knüppel sie macht. Ein Punkt mit dem Schlüssel
`exit` verlässt das Menü, wenn er gewählt wird, und einer mit `reset` löscht,
was gespeichert war. Die Messwerte des Modells kommen alle 50ms. Das Modell
des Panels bildet keinen Jumper und keinen Taster nach: es betritt sein
Menü nach `hold_ms`. Das der Host-Suite tut es (`wait_hand`): das Menü
wartet auf die Handlung, beantwortet sie mit drei Pieptönen und beginnt die
Folge 1500ms später.

Die Host-Suiten `test_esc_stick`, `test_esc_stick_entry` und
`test_esc_stick_hand` lassen den Ablauf von Ende zu Ende gegen die
Simulation laufen, mit dem INA3221 als Quelle: zwei- und einstufige Menüs, wiederholte Gruppen, eine
Ruhestellung, Ein- und Ausschalten zwischen Änderungen, Messwerte 100 bis
190ms auseinander, 30mA Rauschen, ein verlorener Piepton in einer Gruppe,
ein Menü mit einem Punkt mehr als das Profil, ein ESC, der nie piept, und
jeder Weg, auf dem ein Lauf endet. Ein Durchlauf mit einem verlorenen
Piepton in jeder der ersten zehn Gruppen gegen ESC-Einstiege 2000ms vor
und nach dem des Ablaufs speichert keinen anderen Wert als den verlangten.
`test_esc_stick_tap` lässt das Profil des FlyDragon mit den Längen des
Abgriffs laufen, 127,9ms und 383,7ms, am Abgriff und in INA3221-Fenstern,
mit Netzteil-Messwerten alle 152ms, und beendet Läufe bei einem verlorenen
Piepton, einer angehaltenen Erfassung und einem verstummten INA3221. Er
lässt kurze Pieptöne von 250ms mit 500ms Abstand laufen, mit dem nächsten
Piepton länger als GRUPPENPAUSE, vom Abgriff 60ms verspätet übergeben, und
hält eine Gruppe offen, solange ein Status nach GRUPPENPAUSE einen Piepton
im Gang oder einen noch nicht übernommenen zeigt.
`test_esc_stick_panel_source` prüft die Wahl der Quelle durch das Panel und
die Ablehnung ohne beide. `test_esc_stick_profile_timing` prüft die Werte,
die die Längen eines Profils ergeben (64, 256 und 768ms und PAUSE MIN 64ms für den
FlyDragon), lässt den FlyDragon am Abgriff mit allen Einstellungen auf
ihren Vorgaben und Pausen von 128ms bis FERTIG laufen, lässt denselben ESC
unter einem Profil ohne Längen laufen, das die Einstellungen (PAUSE MIN 200ms) behält und
nichts speichert, und lehnt genannte Längen ab, die die Zeitregeln
verletzen.
`test_esc_stick_marker` lässt den FlyDragon so laufen, wie ihn der Abgriff
am 2026-11-11 gehört hat: Pieptöne von 128ms und 384ms mit 148ms Abstand,
3230ms zwischen den Gruppen und die Marke von 808ms. Ein Lauf, dessen
Regel die Marke nicht kennt, endet bei Punkt 1 mit ZEITLIMIT. Mit ihr
werden die Punkte 1 und 2 im zweiten Durchlauf gewählt, am Abgriff und in
INA3221-Fenstern. Eine fremde Gruppe nach dem höchsten Punkt wird
übergangen, eine zweite bricht die Folge. Ein Profil ohne das Feld und
eine Werteschleife übergehen keine. Das Profil des FlyDragon Lite speichert
am 40A, dessen Punkt 8 4 Werte hat, Punkt 8 Wert 4 und Punkt 1 Wert 2.

## Aktuelle Einschränkungen

- Der Abgriff hat an einem ESC gezählt, einem Flycolor FlyDragon Lite 40A an
  7,6V über 4,7kΩ und eine 3,0-V-Zenerdiode an GPIO 22, ohne verlorenen
  Piepton: am 2026-11-11 speicherten Läufe Punkt 5 zweimal und Punkt 3, mit
  dem Profil FlyDragon Lite Plus; Punkt 1, 2 und 8 endeten vor der
  Schleifenmarke und dem Profil FlyDragon Lite mit ZEITLIMIT. Kein Lauf hat
  an einem INA3221-Kanal gezählt.
- Die beiden FlyDragon-Profile nennen keine Pause. Eine Aufnahme eines FlyDragon
  Lite 40A vom 2026-11-11 zeigt 146 bis 150ms zwischen den Pieptönen einer
  Gruppe und 3,23s zwischen den Gruppen; Läufe mit der Vorgabe GRUPPENPAUSE 700ms zählen sie. Ein
  Lauf auf einem der beiden nimmt PAUSE MIN 64ms aus dem kurzen Piepton von 128ms (die Hälfte) und behält
  GRUPPENPAUSE 700ms aus den Einstellungen: eine Pause zwischen zwei
  Gruppen von höchstens 700ms verbindet sie zu einer, und eine Pause in
  einer Gruppe über 700ms teilt sie. So oder so verletzen die Gruppen die
  Reihenfolge, und der Lauf endet mit ZEITLIMIT. Die Pieptonlängen stammen
  von einem FlyDragon Lite 40A; kein FlyDragon Lite Plus ist gemessen.
- Wie oft das Panel auf dem Prüfstand ein INA3221-Fenster verpasst, oder
  wie lange der Status des Abgriffs nach einer Gruppe braucht, bis er die
  Stille zeigt, ist nicht gemessen.
- Ein Piepton kürzer als etwa 100ms, oder eine Pause zwischen zwei
  Pieptönen kürzer als etwa 100ms, kann mit seinem Nachbarn in ein
  50-ms-Fenster des INA3221 fallen und wird nicht getrennt von ihm gesehen.
- Ein ESC, der eine Auswahl ignoriert, gibt weiter seine Punkte aus, die der
  Lauf dann als Werte zählt: er kann FERTIG melden, ohne dass etwas
  gespeichert ist.
- Bei einem Menü, das länger oder kürzer als sein Profil ist, wird auf die
  niedrigste Nummer nie reagiert, weil die höchste der Schleife nicht die
  davor gehörte ist; der Lauf endet mit ZEITLIMIT. Ebenso bei einem ESC,
  der zwischen zwei Durchläufen seiner Punkteschleife eine Marke spielt,
  wenn sein Profil `loop_marker` nicht setzt. Die Marke ist an einem
  FlyDragon Lite 40A gemessen; ob andere ESCs eine spielen, ist nicht
  bekannt.
- Eine Auswahl braucht drei Gruppen hintereinander in Reihenfolge und
  kostet also mindestens einen Durchgang der Schleife: bis zu etwa zwei
  Schleifen, wenn die gewünschte Nummer die niedrigste ist. Ein
  zweistufiges Menü, dessen Wertschleife beim gespeicherten Wert beginnt,
  wie das YGE-Handbuch es für sein RC-Setup beschreibt, kostet mehr.
- Die Reihenfolgeregel nimmt an, dass das Menü des ESCs das des Profils
  ist. Punkte, die es nur an manchen Modellen gibt, verschieben an den
  anderen die Nummern: in `hobbywing-flyfun-v5` gibt es Punkt 6
  (BEC-Spannung) an den Modellen mit 60, 80 und 120A, in `ztw-gecko`
  Punkt 6 an den SBEC-Modellen. An einem Modell ohne den Punkt geben die
  Punkte danach womöglich eine Nummer weniger aus, als das Profil sagt.
  Einen davon zu wählen kann dann den Punkt danach wählen, eine Nummer
  höher im Profil; die
  Reihenfolgeregel merkt das nicht, weil das Menü in Reihenfolge ist, nur
  kürzer. Ein Profil je Modellsatz wäre die Abhilfe und ist nicht angelegt.
- `sunrise-pro`: das Handbuch schaltet die Bremse mit "the first quad group"
  um, die auch der Wert für automatisches Timing ist; Timing 4 zu speichern
  schaltet womöglich auch die Bremse um. Nicht gemessen.
- Die Gasstellungen sind 0, 50 und 100% des Wegs des Ausgangs. Ein ESC, der
  auf andere Endpunkte kalibriert ist, liest sie womöglich anders.
- Als Netzteil wird nur der PD mini mit höchstens 20V unterstützt. ESCs, die mehr brauchen,
  brauchen eine externe Versorgung, die der Prüfstand nicht schaltet.
- Die Handgriffe sind die der Handbücher und am Prüfstand nicht gemessen. Ob ein Kontronik-ESC
  ohne Grenze auf seinen Einstiegs-Jumper oder -Taster wartet und was er
  tut, wenn das Abziehen spät kommt, steht nicht fest, außer bei HELI JIVE
  und JIVE Pro (10s), die nicht laufen. Die späteren Fenster von OPTO,
  BEC, OPTOMAX, 3P (ca. 5s) und CYBER-Line (ca. 30s) gehören zu
  Profilen, die nicht laufen.
- Ein KOBY, JIVE Pro, KOLIBRI, KONTROL-X / KOLIBRI-X oder KOSMIK, dessen
  Netzteil vor dem Ende seiner Modusbestätigung ausschaltet, sperrt sich
  (8- bis 10-fach Blinken, je nach Familie). Der Lauf schaltet das Netzteil
  vor ERLEDIGT aus bei NICHT BESTÄTIGT (kein ERLEDIGT innerhalb von 60s),
  STOP, ABBRECHEN, einem Ausschalten, einem verlorenen Link und jeder
  Netzteilregel, und sagt dann, dass der ESC gesperrt sein kann. Der
  Prüfstand sieht weder die Bestätigung noch die Sperre; mit ERLEDIGT bestätigst du,
  dass die Bestätigung des ESC abgeschlossen ist.
- Welche Werte ein Kontronik-ESC aus der Mitte programmiert, ist den
  Handbüchern entnommen. Für JAZZ-Modi 6 und 8, KONTROL-X-Modus 3 und
  SUN-PLUS-Modus 6 nennt das Handbuch die Stellung nicht, und die Werte
  werden bei MID eingeschaltet, als wäre es die Mitte. SUN-PLUS-Modi 2, 3,
  5 und 9 beginnen in der Neutralstellung des Handbuchs, die sein
  englischer Text für Modus 4 hinten verortet ("neutral position (back
  position)", Kontronik_Sun_Plus.pdf S. 12) und die Modus 5 an einem
  Zwei-Stellungs-Schalter einstellt (S. 13); sie werden nach dieser Lesart
  bei MIN eingeschaltet. Die Zusatzmodi (7, 9)
  werden von hinten programmiert; ob sie an einem ESC im Car-Modus den
  Knüppelweg neu speichern, steht nicht fest.
- Bei einer Modusliste mit Lücke wird auf die Nummern nach der Lücke und
  auf die niedrigste nie reagiert, weil die Reihenfolgeregel eine
  übersprungene Nummer als verpasste Gruppe liest: PIX-Modi 7, 9 und 1 (die
  Liste ist 1, 2, 3, 7, 9), Smile-Modi 9 und 1, SUN-PLUS-Modi 9 und 1. Der
  Lauf endet mit ZEITLIMIT. Ob diese ESCs die nicht genutzten Zahlen
  ausgeben, steht nicht fest.
- Die Bewegungen eines Werts nach seiner Auswahl (`after_select`: PIX
  Modus 2, die Kontronik-Car-Modi, KONTROL-X Modus 3) folgen jeweils
  SPEICHERN nach der vorigen. Die Handbücher takten sie mit den
  Antworttönen des ESC, die der Lauf nicht dekodiert; SPEICHERN (vorgegeben
  2000ms) steht für sie, nicht gemessen. Die optionale separate
  Motor-Aus-Stellung der Segelflugmodi wird nicht angefahren.
- Ein Schalter am ESC in der Einschaltfolge (SeaKing V3 mit Schalter,
  Trackstar 60A V2, der BEC-Schalter der Hacker-X- und Master-Reihe, der
  Empfängerschalter des Jeti Spin) bleibt eingeschaltet, und das Netzteil
  steht für ihn. Die Handbücher schalten ihn nach dem Anstecken des Akkus;
  ob das Einschalten des Netzteils das Menü betritt wie der Schalter, ist
  nicht gemessen.
- Ob mit einem Motor am ESC anstelle des Lastwiderstands ein Motor während des Menüs anläuft und wie seine Wicklungen die Pieptöne im
  Strom formen, ist nicht gemessen.
