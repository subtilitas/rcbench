# Der Inlay-Creator

<sub>[English](Inlay.md) · **Deutsch**</sub>

Der Inlay-Creator ist eine Webseite, die die Einlage einer Transportbox für
den Bench und seine Nodes entwirft. Die Einlage ist eine Platte aus
Schaumstoff oder TPU (thermoplastisches Polyurethan) so hoch wie die Box,
mit einer Tasche für jedes Gerät. Die Seite schreibt eine STEP-Datei
(Standard for the Exchange of Product data) und eine STL-Datei
(Stereolithografie) für einen 3D-Drucker oder eine Fräse. Sie läuft im
Browser und sendet nichts an einen Server. Sie liegt unter
[subtilitas.github.io/rcbench/inlay/](https://subtilitas.github.io/rcbench/inlay/),
auf Englisch und Deutsch. Die eigene Dokumentation der Seite, mit den
Dateiformaten und den Quellen jedes Umrisses, ist
[inlay/README.md](https://github.com/subtilitas/rcbench/blob/main/inlay/README.md).

Waveshare, LCDWIKI und M5Stack sind Namen ihrer Inhaber. rcbench ist
unabhängig: Es ist weder mit ihnen verbunden noch von ihnen empfohlen oder
gesponsert. Die Namen sagen, auf welchen Platinen ein Gerät aufbaut.

## Die Schritte

| Schritt | Was die Seite fragt |
| --- | --- |
| 1. Innenmaß der Box | Breite, Länge und Höhe in mm, je 50 bis 1.000mm; den kleinsten Boden unter einer Tasche (3,0mm) und den kleinsten Steg (3,0mm) |
| 2. Elemente | wie viele von jedem Gerät die Einlage aufnimmt: den Bench mit seinem Panel, die Nodes, den rsn9-Servo-Node mit seinem Display, das M5Stack Dial in seiner Halterung, den Drehknopf, und freie Rechtecke und Kreise |
| 3. Anordnen | die Box von oben, maßstäblich, mit den gewählten Elementen in einer Ablage daneben; jedes in die Box ziehen, auf dem Smartphone seinen Chip antippen |
| 4. Export | die Schaltflächen STEP und STL, an, wenn keine Prüfung fehlschlägt |

## Anordnen

Ein Tippen oder Klicken auf ein Element zeigt sein X und Y in mm von der
linken unteren Innenecke der Box, seine Drehung in Grad und die Tiefe seiner
Tasche in mm. X und Y nennen die Mitte der Grundfläche des Elements. Eingegebene
Werte bewegen das Element sofort.

- Die Pfeiltasten bewegen das gewählte Element um 1mm, Umschalt mit einer
  Pfeiltaste um 10mm.
- `R` dreht es um 90 Grad, `Umschalt+R` um -90 Grad.
- Eine Tasche ist so tief, wie das Gerät hoch ist, lässt aber den Boden
  stehen. Die Tiefe ändert sich je Element, bis zur Höhe der Box abzüglich
  des Bodens.
- Ein Rechteck oder Kreis nimmt seine Größe und Höhe im Feld an.

Eine Tasche folgt dem Umriss des vollständigen Geräts, wie es verpackt wird,
von oben, mit jedem Teil, das übersteht (der Not-Aus-Taster des Bench, die
Klemmen der Nodes 1,85in und C6-1.47, das Dial auf seiner Halterung), und ist
an jeder Seite 0,5mm weiter. Die Seite markiert und benennt ein Element, das aus der Box
ragt, zwei Taschen, die sich überlappen, und einen Steg zwischen zwei
Taschen oder zwischen einer Tasche und dem Boxrand, der dünner als der
kleinste Steg ist. Der Export ist gesperrt, bis keines mehr übrig ist.
Elemente in der Ablage werden nicht exportiert.

## Griffmulden

Jede Tasche hat 2 runde Griffmulden von 20mm Durchmesser, damit sich das
Gerät herausnehmen lässt. Eine Mulde ist so tief wie ihre Tasche, ihre Mitte
liegt auf dem Umriss des Geräts, sodass die Hälfte die Tasche erweitert. Das
Feld des Elements hat die Anzahl (0 bis 2), den Durchmesser (10 bis 40mm)
und für jede Mulde ihren Winkel in Grad in einem Textfeld. Der Winkel läuft
gegen den Uhrzeigersinn von der rechten Seite des Elements, im eigenen Bezug
des Elements, sodass sich die Mulden mit ihm drehen. Standardmäßig liegen
die Mulden in der Mitte der beiden langen Seiten. Die Prüfungen nutzen den
Umriss mit seinen Mulden: Eine Mulde, die einer anderen Tasche oder der Wand
der Box zu nahe kommt, wird benannt. Der Plan zeigt jede Mulde als
gestrichelten Kreis. Ein Link aus der Zeit vor den Griffmulden zeigt seine
Taschen mit den Standard-Mulden.

## Auf dem Smartphone

Ein Fenster von höchstens 900px Breite und ein quer gehaltenes Smartphone
zeigen das Smartphone-Layout. Der Plan füllt den Bildschirm. Die Leiste
oben enthält ZURÜCK, den Stand der Prüfungen, STEP und STL. Der Stand zeigt
OK, Leer oder die Zahl der Probleme; ein Tippen darauf zeigt die Liste.

- Ein Tippen auf einen Chip im Streifen über dem Plan legt das Element an
  einem freien Platz in die Box und wählt es.
- Ein Tippen auf ein Element wählt es. Eine Berührung auf einem Element,
  das nicht gewählt ist, wählt es nur: Ein Wischen, das dort beginnt,
  verschiebt den Plan, nicht das Element. Ein Zug mit einem Finger, der auf
  dem gewählten Element beginnt, verschiebt es. Ein Tippen bis 22px neben
  einem Element wählt es.
- Ein Finger auf leerem Plan verschiebt den Plan; zwei Finger verschieben
  ihn, Spreizen zoomt. Die Tasten + und - zoomen, die vierte Taste zeigt die
  ganze Box.
- Das Blatt unten (rechts, wenn das Smartphone quer liegt) zeigt X, Y,
  Drehung, Tiefe und die Tasten. Die Tasten - und + neben X und Y gehen in
  Schritten von 1mm und wiederholen, solange sie gedrückt sind. Die Drehung
  wird im Feld getippt oder um -90 und +90 gedreht. Der Plan verschiebt
  sich so, dass das gewählte Element über dem Blatt bleibt.

## Dateien und Link

Die Dateien heißen `inlay-<B>x<L>x<H>.step` und `.stl`, zum Beispiel
`inlay-300x200x60.step`. Beide enthalten denselben Körper: die Platte, mit
jeder Tasche als Sackloch mit geraden Wänden, oben offen. Der Entwurf steht
im Link und im lokalen Speicher des Browsers, sodass eine Kopie des Links
dieselbe Box, dieselben Elemente und Plätze zeigt.

## Grenzen

- Der Umriss des rsn9-Servo-Nodes stammt aus dem Modell des rsn9-Gehäuses,
  das nicht in diesem Repository liegt: 105,4 x 61,2mm mit dem Spiel, 30,0mm
  hoch. Die Tasche ist die des Gehäuses mit der Platine darin.
- Eine Tasche hat senkrechte Wände. Ein abgerundetes oder abgeschrägtes Teil
  erhält eine Tasche mit seinem weitesten Umriss.
- Der Platz des Panels im Gehäuse des Bench wird nicht gelesen; die Tasche ist
  der Umriss des Gehäuses mit dem Not-Aus-Taster in seiner ausgefahrenen
  Stellung, dessen Kopf 23,4mm aus der Stirnwand steht.
- Nicht gemessen: wie eine gedruckte TPU-Einlage oder eine gefräste
  Schaumstoff-Einlage die Geräte hält. Das Spiel von 0,5mm ist ein Startwert.
