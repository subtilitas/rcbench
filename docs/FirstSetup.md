# Set up the RCbench

<sub>**English** · [Deutsch](FirstSetup-de.md)</sub>

Where do I set what? In SETUP you choose how the RCbench looks and say what is plugged
into it. Most of it can stay as it is. At the start you need only PANEL for the language
and OUTPUTS for your first servo.

![SETUP with 9 numbered tiles: 1 PANEL, 2 SENSORS, 3 OUTPUTS, 4 SD CARD, 5 WI-FI, 6 WIRELESS, 7 UPDATES, 8 IOMCU, 9 LAYOUT. Below it says what each one is for](img/first-setup-tiles.png)

The tile LAYOUT is there only with the carrier, the base board of the build guide.

## Connect

You plug nothing in here. The switched-on RCbench with its USB-C charger is enough. The
top of the panel reads SAFE (at rest, no signal).

## Set up

You see a change at once. Whether it is still there after switching off depends on the
tile:

- **Tap SAVE** on PANEL, SENSORS, SD CARD and WIRELESS. On UPDATES that holds for the
  list OPTIONS. The button is at the bottom right. If it reads SAVED, all is done.
- **Saved by itself** is what you do on OUTPUTS, WI-FI and LAYOUT. The RCbench also
  remembers an add-on device that you connect on WIRELESS.

You forgot SAVE? The panel asks when you leave SETUP. Tap SAVE there. DISCARD takes your
changes back, STAY leads back to SETUP.

If you have changed something by mistake, RESET CATEGORY puts everything in the open
list back to the factory values.

## Example: change the language and the brightness

![The way in 5 steps: SETUP on the start page, PANEL, the right arrow in the row Language, the buttons minus and plus in the row Brightness, SAVE](img/first-setup-panel.png)

1. Tap SETUP on the start page. The 9 tiles appear.
2. Tap PANEL. A list opens.
3. **Language:** tap `>` until your language stands there. The whole panel changes at
   once. A new panel speaks English.
4. **Brightness:** tap `-`. 100% becomes 95%, and the picture gets a little darker. With
   `+` it gets brighter again.
5. Tap SAVE at the bottom right. It reads SAVED after that.
6. Tap SETUP at the top left twice. You are back on the start page.

Do you work outside in the sun? In the first row, Theme, change to LIGHT with `>`. Then
the background is light and the writing dark.

**Try it in the browser:** in the
[RCbench in the browser](https://subtilitas.github.io/rcbench/panel-sim/?lang=en) you
take the same steps. When you load the page again, your changes are gone there.

## Extensions

### Assign a servo or an ESC: OUTPUTS

The RCbench has to know what is in the servo port (J2). For a servo you choose SERVO PWM
at PROTOCOL and tap J2-1. With pictures:
[Connect and test a servo](FirstServo.md#set-up). Never use SERVO PWM for an ESC
(motor controller), or the motor runs at half throttle when you switch on:
[Your first motor](FirstMotor.md).

### Get new software: WI-FI and UPDATES

1. Tap WI-FI, then CHOOSE HOME NETWORK. After the search tap your Wi-Fi, enter the
   password and tap OK. The RCbench remembers it.
2. Tap WI-FI at the top left, then UPDATES.
3. Tap CHECK FOR UPDATES. The right side then says whether there is something new and
   what to press next. The output of SUPPLY has to be off for it.

More: [Updates](Screens-setup.md#updates).

### Record measurements and back up the settings: SD CARD

Put an SD memory card into the panel. Recordings are on from the factory, you change
nothing for them. If you tap Save settings at the bottom of the list, the RCbench puts a
copy of your settings on the card. More:
[SD CARD](Screens-setup.md#sd-card-the-settings-backup).

### Empty the SD card or make it readable: SD CARD

![The way in 4 steps: SETUP on the start page, SD CARD, the row Format card, the button HOLD 2s TO FORMAT](img/first-setup-format.png)

The panel does not read your card, or you want it empty? Then format it here. This
erases **everything** on it: your measurements, planes and servo backups. Your settings
stay in the RCbench.

1. Tap SETUP on the start page, then SD CARD.
2. Push the list up and tap Format card, the last row. You see what is on the card.
3. Do you need something from it? Then download it first:

   ![Tap Format card. Is everything saved that you need? No: WI-FI: DOWNLOAD FIRST and look into the ZIP file. Yes: HOLD 2s TO FORMAT. Does it say Formatted? No: read the reason and tap RESCAN. Yes: the card is empty and ready](img/first-setup-format-way.png)

   A card the panel cannot read it cannot download either. Try that one on a computer.
4. Hold HOLD 2s TO FORMAT for 2 seconds. The button turns red meanwhile. A short tap
   does nothing.
5. Leave the card in until `Formatted` shows. Then it is ready.

If the button is grey, the line above it says what you have to switch off or close.
More: [FORMAT CARD](Screens-setup.md#sd-card-format-card).

### Connect an add-on device: WIRELESS

An add-on device without a cable, for example the angle node for control surfaces, is
connected once. After that the RCbench finds it by itself:
[Connect a node to the panel](Nodes.md#connect-a-node-to-the-panel).

### Sensors with a cable: SENSORS

With the carrier the current measurement of the servos is set already. You need this
tile when you plug in the current sensor of a model:
[Measure with a sensor from a model](FirstBusSensor.md). Or when you solder a sensor on
yourself: [SENSORS](Screens-setup.md#sensors-the-split-pane).

### Which way round the plug goes: LAYOUT

LAYOUT shows the connectors of the RCbench from the front. You change something there
only with the older carrier V1: tap V1 at CARRIER. More:
[Layout](Screens-setup.md#layout).

## Something does not work?

- The settings are gone after you installed the software over USB:
  [Settings are missing](Problems.md#the-panels-settings-are-gone-after-flashing-over-usb)
- Nothing on WI-FI can be tapped:
  [Grey buttons](Problems.md#the-buttons-on-wi-fi-are-grey)
- The tile LAYOUT is missing although your carrier is built in:
  [The software for the carrier](Problems.md#on-the-rbmod-carrier-the-pins-can-be-edited-or-pd-mini-tx-and-rx-read--1)

Every detail: [Screens: SETUP](Screens-setup.md).
