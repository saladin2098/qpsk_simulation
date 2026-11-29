# Wiring

All pins are defined in [`SignGlove/config.h`](../SignGlove/config.h). If you change a pin there, also change it at the top of `tests/HardwareTest/HardwareTest.ino`.

## Pin map

| Arduino pin | Connected to |
|---|---|
| A0 / A1 / A2 / A3 | index / middle / ring / pinky flex sensor |
| A4 (SDA) / A5 (SCL) | LCD I2C |
| D2 | thumb flex (RC timer) |
| D4 | push button |
| D5 | passive buzzer |
| D7 / D8 | HC-SR04 TRIG / ECHO |
| D9 | servo signal |
| D10 / D11 / D12 | green / yellow / red LED |
| D0 / D1 | **leave free** (used for USB upload and Serial) |

---

## Power: read this first

The Uno has **only one 5V pin**, and two things need their own 5V connection:

| What | Power from |
|---|---|
| **Servo** (red / brown) | the Uno's **5V and GND pins directly**, not the breadboard |
| **Breadboard + / − rails** (everything else) | **ICSP pin 2** (5V) and any Uno **GND** pin |

```
ICSP header (6 pins next to the ATmega chip, pin 1 marked with a dot):

   1 MISO    2 5V    ← breadboard + rail (female-to-male jumper)
   3 SCK     4 MOSI
   5 RESET   6 GND
```

The Uno has three GND pins: two in the power header and one next to D13.

> **Check the breadboard rails.** On many long breadboards, the red and blue rails are **split in the middle** (look for a gap in the printed line). Parts on the other half then get no power. Bridge the gap with short jumpers on both + and −. In our build, the servo did **not** work through the breadboard but worked when plugged straight into the Uno.

Put the **33 µF capacitor** across the servo's power: **+ leg to 5V, − leg (stripe side) to GND**. It absorbs the servo's current spikes, which otherwise make the flex readings jump.

---

## Flex sensors: index, middle, ring, pinky

Each finger is a voltage divider. Bending raises the sensor's resistance, so the voltage on the pin **drops**.

```
5V rail ──[flex sensor]──┬── A0 (index) / A1 (middle) / A2 (ring) / A3 (pinky)
                         │
                       [47kΩ]      (10kΩ works too, with a smaller range)
                         │
GND rail ────────────────┘
```

Mount each sensor on the **back** of the finger, printed side out. Flex sensors only measure bending in one direction.

## Thumb flex: RC timer on D2

The LCD needs A4/A5, so no analog pin is left for the thumb. The Arduino empties the capacitor, then times how long the thumb sensor takes to charge it again. More bend means more resistance and a longer charge time.

```
5V rail ──[thumb flex]──┬──[330Ω]── D2
                        │
                      (+) 0.1µF   ← electrolytic: long leg (+) here
                      (−)         ← stripe side
                        │
GND rail ───────────────┘
```

- **Capacitor:** use **0.1 µF**. 0.22 µF also works but is slower. 0.47 µF is too close to the timeout, and 22 or 33 µF are far too slow.
- **Resistor:** anything from 150 Ω to 1 kΩ works. It only limits the current into D2 when the capacitor is emptied.
- **Expected readings:** about **700 straight** and **1800–2800 bent** (see [TESTING.md](TESTING.md)).

## LCD 1602 (I2C)

| LCD pin | Arduino |
|---|---|
| GND | GND rail |
| VCC | 5V rail |
| SDA | A4 |
| SCL | A5 |

If the backlight is on but no text appears, turn the **blue contrast screw** on the back. The address is usually `0x27`; some modules use `0x3F` (run `tests/I2C_Scanner`).

## Servo SG90

| Servo wire | Arduino |
|---|---|
| Brown (or black) | **Uno GND pin** |
| Red | **Uno 5V pin** |
| Orange (or yellow/white) | D9 |

## HC-SR04

| Sensor pin | Arduino |
|---|---|
| VCC | 5V rail |
| TRIG | D7 |
| ECHO | D8 |
| GND | GND rail |

Point it at where the player's hand will be, slightly upward so it doesn't see the table.

## Buzzer, LEDs, button

```
D5  ── buzzer (+) ── buzzer (−) ── GND

D10 ──[220Ω]── green LED long leg ── short leg ── GND
D11 ──[220Ω]── yellow LED  ...
D12 ──[220Ω]── red LED     ...
```

**Button:** no resistor needed, because the code uses the internal pull-up. A 4-leg button has two pairs of legs that are always connected. **Use two diagonally opposite legs**, which works whichever way the button is turned.

```
  D4 ── leg 1 ┌───────┐ leg 2
              │ BUTTON│
        leg 3 └───────┘ leg 4 ── GND (Uno GND pin next to D13)
```
Push the button in so it straddles the breadboard's center gap.

---

## RPS platform

Build **3 sides of a small box** (a "U" shape, faces 90° apart) and glue it onto the servo horn. Draw ✊ ✋ ✌ on the three walls:

```
          PAPER (90°)
        ┌───────────┐
 ROCK   │           │  SCISSORS
 (5°)   │   servo   │  (175°)
        │   horn    │
        └───────────┘
          open side
```

If a face doesn't point straight at the player, adjust `ANGLE_ROCK`, `ANGLE_PAPER` and `ANGLE_SCISSORS` in `config.h`. If the servo buzzes at 5° or 175°, it's hitting its end stop, so use 10° and 170°.
