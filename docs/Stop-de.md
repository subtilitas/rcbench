# STOP: anhalten und lösen

<sub>[English](Stop.md) · **Deutsch**</sub>

Eine Berührung der Taste STOP am Panel stoppt den Prüfstand und setzt STOP.
Halte STOP 2s, um das Lösen einzuleiten. STOP ist eine Taste auf dem Glas:
Sie braucht den Touch-Controller, das Panel und sein Programm. Der rote
Taster am Gehäuse
([STOP-Taster am Prüfstand](Safety-de.md#stop-taster-am-prüfstand)) braucht
nichts davon. [Sicherheit](Safety-de.md) beschreibt die weiteren
Stoppmechanismen, die Heartbeat-Leitung und die eigene Sperre des IOmcu. Der Code ist
`shared/safety/stop_latch.c`, `arming_held()` in `shared/safety/arming.c`
und `shared/ui/frame/stop_hold.c`, auf dem Host getestet in `test_stop_latch`,
`test_stop_latch_confirm` und `test_stop_hold`.

- **Berührung.** Ein Druck auf STOP auf einer beliebigen Seite schaltet SERVO
  und MOTOR aus. Er schaltet alle Ausgänge, den Ausgang des PD mini
  und die 5V der Programmierports aus und hält den Heartbeat an, wie unter
  [Sicherheit](Safety-de.md#stoppmechanismen) beschrieben. STOP bleibt
  gesetzt, wenn der Finger abhebt, die Seite wechselt oder die
  Verbindung wiederhergestellt wird.
- **Gesetzt.** STOP bleibt rot in einem hellen Rahmen von 3px (dunkel im
  hellen Thema) und zeigt
  `GESTOPPT` über `2s HALTEN ZUM LÖSEN`. Das Zustandsfeld im Band zeigt STOP
  statt SICHER, SIGNAL AUS, SERVO EIN oder MOTOR EIN. SERVO EIN, MOTOR EIN, NETZTEIL EIN, PROG 5V EIN, der Start eines Tests oder Endlagenlaufs werden
  mit der Meldung `STOP ist gesetzt: Halte STOP 2s, um ihn zu lösen.` abgelehnt. Die
  Meldung verschwindet im Frame nach dem abgeschlossenen Lösen aus dem Band. Die
  Programmierungen für KST, Hitec und die ESC-Leitung lehnen VERBINDEN mit
  ihrer Stopp-Zeile ab. SERVO EIN und MOTOR EIN lösen diesen Stopp nicht.
- **Halten zum Lösen.** Ein Druck auf ein gesetztes STOP ist ebenfalls
  ein STOP und beginnt das Halten zum Lösen: die Füllung geht in 2s von Rot
  zur Farbe des Rahmens über. Die 2s zählen ab dem zweiten Frame nach dem
  Druck: der Frame, der den Druck verteilt, und der Frame danach zählen
  nichts, sodass ein langer Frame beim Druck das Halten nicht vor 2s beendet.
  Das Halten zählt nur bei einer ununterbrochenen
  Berührung auf STOP über 2s, während der Touch-Controller durchgehend
  antwortet. Folgendes bricht das Halten ab, ohne das Lösen anzufordern: ein Loslassen
  vor 2s, das `Halte 2s, um den STOP zu lösen.` zeigt; ein Abgleiten von
  STOP; eine zweite Berührung auf dem Band; verlorene Touch-Ereignisse; ein Wechsel
  auf eine Seite ohne Band, etwa die Busfehler-Seite; ein Touch-Controller, der 100ms
  (`STOP_LATCH_FRESH_MS`) nicht antwortet, was die Control-Task als
  Kontaktabbruch zählt. Ein STOP oder ein Abbruch weniger als 1900ms
  (`STOP_LATCH_HOLD_SEEN_MS`) vor dem Ende des Haltens, oder danach, lehnt
  die Anforderung ab, und die Meldung lautet `STOP nicht gelöst: Zweite
  Berührung oder Touch-Aussetzer im Halten. Halte STOP 2s erneut.` Ein STOP
  oder ein Abbruch, der älter als 60000ms (`STOP_LATCH_EVENT_AGE_MS`) ist,
  lehnt kein Halten ab.
  Zwischen zwei Seiten mit Band geht das Halten über den Wechsel weiter.
  Solange ein Finger auf STOP liegt oder STOP gesetzt ist, öffnet keine Frage und kein
  Angebot des Panels eine Seite, wie lange auch ein Finger liegt; sonst hält
  ein Kontakt eine solche Seite höchstens 10s auf
  ([Bildschirme, die das Panel selbst öffnet](Screens-de.md#bildschirme-die-das-panel-selbst-öffnet)).
- **Lösen.** Eine Zustandsmaschine in der Control-Task führt das Lösen aus,
  ein Schritt pro Durchlauf:

  | Zustand | Verlässt ihn, wenn | Nach |
  |---|---|---|
  | LATCHED | das abgeschlossene Halten erfüllt die Zeitprüfung für den letzten STOP und Kontaktabbruch | HOLD_DONE |
  | HOLD_DONE | 100ms nach dem Halten: die erste Leseanforderung ist gesendet | ASKING |
  | ASKING | alle Rückmeldungen zeigen ausgeschaltete Ausgänge, 500ms (`STOP_LATCH_FLOOR_MS`) oder mehr nach dem STOP | CONFIRMED |
  | ASKING | keine Bestätigung binnen 2000ms (`STOP_LATCH_CONFIRM_MS`) | LATCHED |
  | CONFIRMED | der Heartbeat erzeugt wieder Flanken | RESUMED |
  | RESUMED | CLEAR einmal geschrieben, Link steht | CLEAR_WRITTEN |
  | CLEAR_WRITTEN | fertig | UNLATCHED |

  Ein STOP führt aus jedem Zustand zurück nach LATCHED. Ein Kontaktabbruch
  oder ein Fehler führt aus HOLD_DONE, ASKING oder CONFIRMED ebenfalls nach
  LATCHED. Wird STOP während einer Leseanforderung der Zustandsmaschine
  gedrückt, wird der Stopp vor dem Leseergebnis berücksichtigt. "Alles aus" wird in ASKING alle 50ms gelesen: STATUS nicht
  ARMED, der SUPPLY-Ausgang aus, wo der IOmcu diese Seite bedient, der
  PROG_SUPPLY-Ausgang aus, wo er diese bedient, und die eigene Bank ohne
  Pulse und ohne eingeschaltete Versorgung oder 5V. Nach dem Lösen bleibt alles
  aus: SERVO EIN, MOTOR EIN, NETZTEIL EIN und PROG 5V EIN brauchen jeweils ihr eigenes
  Halten. Ein Programmierport mit aktiver Sitzung bleibt auch nach dem Lösen
  belegt. LÖSEN oder VERLASSEN auf seiner Seite setzt den Ablauf fort.
- **Keine Bestätigung.** STOP bleibt gesetzt, der Heartbeat bleibt
  angehalten, und die Meldung lautet `STOP nicht gelöst: IOmcu meldete nicht binnen 2s alles aus. Halte STOP noch einmal 2s.` Das nächste Halten fragt erneut.
- **Kein Link.** Antwortet kein IOmcu, prüft das Panel beim Lösen seine
  eigene Ausgangsbank und sein eigenes Modell. Es sendet kein CLEAR. Ein
  angeschlossener IOmcu, der nicht antwortet, ist wegen der ausbleibenden
  Verbindung in den Failsafe gewechselt. Er braucht ein CLEAR, wie nach
  jedem Verbindungs-Failsafe: das vom Einschalten von SERVO oder MOTOR, das vor dem ON einer Versorgung oder
  ein erneutes Lösen von STOP bei stehendem Link.
- **FEHLER 10.** Solange STOP gesetzt ist, solange sein Lösen läuft,
  und 1000ms danach (`STOP_LATCH_GRACE_MS`), lässt das Band
  LINK_FAULT_HEARTBEAT weg:
  das Panel hält die Leitung selbst an, und FEHLER 10 sähe aus wie der
  Not-Aus oder eine offene Leitung. Der Hardware-Not-Aus an der
  Heartbeat-Leitung und eine offene Leitung zeigen FEHLER 10, oder HWSTOP
  mit SETUP > PANEL > Hardware-STOP auf EIN
  ([STOP-Taster am Prüfstand](Safety-de.md#stop-taster-am-prüfstand)).
  Die Frist lässt HWSTOP genauso weg: Beides ist dasselbe Bit.
- **Neustart.** Ein gesetzter STOP wird nicht gespeichert. Nach einem Neustart
  ist STOP gelöst, SERVO und MOTOR sind AUS; alle Ausgänge sind ausgeschaltet.
- Ein Stopp, den der Prüfstand selbst auslöst, ein bei SERVO EIN oder
  MOTOR EIN verlorener Link, ein dabei vom IOmcu abgelehntes Schreiben oder der Watchdog der
  Render-Schleife, ist nicht diese Sperre: Das Band zeigt SIGNAL AUS oder SICHER und jedes
  FEHLER-Bit, auch FEHLER 10, denn die Ursache kann der Not-Aus oder eine
  offene Leitung sein, und das nächste Einschalten von SERVO oder MOTOR löst ihn. Ein
  Druck auf STOP darüber setzt STOP wie oben.
