# The C6-Zero node's status LED

<sub>**English** · [Deutsch](Nodes-led-de.md)</sub>

The small nodes without a screen have a light. It tells you whether the node is
connected to the panel:

| Light | Meaning | What you do |
| --- | --- | --- |
| blinks blue, every 2s | waits for the panel | switch the panel on; the first time [connect it](Nodes.md#connect-a-node-to-the-panel) |
| green for 1s | connected this moment | nothing |
| off | connected, asleep or switched off | if the panel shows no values, press RESET on the node |
| blinks white, twice a second | new software waits | hold BOOT on the node for 1s to accept it |

## Details

The power node and the balance node on the Waveshare ESP32-C6-Zero show
the link on the board's WS2812 RGB LED (GPIO8). The node cannot tell a
bound panel from none: the panel keeps the bind, and the node advertises
until a central connects. So the LED shows the link, not the bind. A
bound node whose panel is off blinks blue like a new one.

| Priority | Condition | LED |
| --- | --- | --- |
| 1 | an update waits for the BOOT key (step 3 of [Update over Bluetooth LE](Nodes.md#update-over-bluetooth-le)) | white, 100ms on every 500ms, for up to 30s |
| 2 | a central connected, the first 1,000ms | green, steady |
| 3 | a central connected, after 1,000ms | off |
| 4 | no central, advertising | blue, 100ms on every 2,000ms |
| 5 | no central, not advertising | off |
| 6 | asleep or off | off |

- A blink starts lit: the first blue flash comes at once after the start
  or the link's end.
- The green shows once a link. A key window inside its 1,000ms leaves
  the rest of it; a later one leaves the LED off.
- Each lit channel runs at 8 of 255, a PWM (pulse-width modulation)
  duty of 3.1%.
- There is no red. STOP does not exist on a measurement node, and STATUS
  carries the low cell (under 3.5V) to the panel while linked. A red
  blink in place of the blue would hide the search; a second blink
  beside it would be two patterns to read on one LED.

The share of the time lit: blue 5.0% (100ms of 2,000ms), white 20% (100ms
of 500ms). With the 3.1% duty, the blue blink takes 0.16% of one
channel's full current on average. The full current of a channel on this
board is not measured, so the LED's current in mA is not measured either.

The `led` task (`firmware/node/main/board/node_led.c`) steps the rules
(`shared/ncore/ncore_led.c`, under the host suite) every 25ms at priority
1 and sends a frame only when the colour changes. A frame is 24 bits,
30µs on the wire, sent by the RMT (Remote Control Transceiver) from one
memory block of 48 symbols; the step does not wait for it. The task's
stack is 2,560 bytes, from the heap at start. The LED and the RMT driver
add 12,000 bytes to the C6-Zero's images (713,024 to 725,024 bytes, built
with ESP-IDF v6.1) and 2,128 bytes of static RAM.

Before a sleep, an off or a restart, the node sends an all-off frame,
deletes the RMT channel and holds GPIO8 low with no pull through deep
sleep. The data input then sees a steady low. The node uses no light
sleep (`CONFIG_PM_ENABLE` is off). A panic, a watchdog reset or a
brownout runs no handler: the LED keeps its last colour until the next
start's first frame.

The board feeds the WS2812 with no switch a GPIO controls. Its own
current with all channels at 0 flows whether the node is awake, asleep
or off, and is not measured.

The firmware sends the bytes green, red, blue, the WS2812's order
(`NC_LED_GRB` 1 in `nc_board_c6zero.h`). An LED that takes red, green,
blue shows red where the table says green; `NC_LED_GRB` 0 sends that
order. Blue and white are the same in both orders.

The other node boards drive no status LED. The pin tables of the
ES3C28P (display node, servo node) and the Waveshare 1.85 and 1.69 name none.
