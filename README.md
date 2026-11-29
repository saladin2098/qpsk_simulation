# Sign Language Glove + Rock-Paper-Scissors Robot

A glove with 5 flex sensors that turns hand signs into letters on an LCD. As a bonus mode, it plays rock-paper-scissors against a servo-driven platform that reacts when your hand comes close.

Built on an **Arduino Uno** for a physical-computing course.

| Mode | What happens |
|---|---|
| **1 · SIGN** | Make a letter with the glove and hold it for about 0.7 s. It's typed on the LCD with a beep. Relax to an open hand between letters. |
| **2 · RPS** | The platform shuffles between ✊ ✋ ✌. Move your hand (rock, paper or scissors) close to the distance sensor: 3 beeps, then **SHOOT**, then win, lose or draw, shown on the LCD, LEDs and buzzer. |

---

## Parts

| Part | Qty | Notes |
|---|---|---|
| Arduino Uno (or CH340 clone) | 1 | |
| SparkFun Flex Sensor 2.2" | 5 | one per finger, on the back of a glove |
| Resistor 47 kΩ (10 kΩ also works) | 4 | voltage dividers for index to pinky |
| Capacitor 0.1 µF (electrolytic or ceramic "104") | 1 | thumb RC timer |
| Resistor 330 Ω (150 Ω to 1 kΩ is fine) | 1 | thumb RC timer, protects D2 |
| LCD 1602 with I2C backpack | 1 | |
| SG90 servo | 1 | turns the RPS platform |
| HC-SR04 ultrasonic sensor | 1 | detects the hand in RPS mode |
| Passive buzzer | 1 | |
| LEDs green / yellow / red + 220 Ω resistors | 3 + 3 | |
| Push button | 1 | |
| Capacitor 33 µF | 1 | across the servo power, smooths current spikes |
| Breadboard, jumper wires (some female-to-male) | | |

---

## Folder layout

```
sign-glove-rps/
├── SignGlove/                 ← the main program (upload this)
│   ├── SignGlove.ino
│   └── config.h               ← all pins, thresholds, servo angles
├── tests/
│   ├── HardwareTest/          ← test each part alone, then all together
│   └── I2C_Scanner/           ← finds the LCD address
└── docs/
    ├── WIRING.md              ← full wiring guide
    ├── TESTING.md             ← what each test should show
    ├── ALPHABET.md            ← the sign alphabet + how to train letters
    ├── HOW_IT_WORKS.md        ← code explanation
    └── TROUBLESHOOTING.md     ← common problems (wiring, servo, uploading)
```

---

## Quick start

1. **Install the library.** In the Arduino IDE, open Library Manager and install **"LiquidCrystal I2C"** by Frank de Brabander. Servo, Wire and EEPROM come with the IDE.
2. **Wire everything** following [docs/WIRING.md](docs/WIRING.md).
3. **Test the hardware.** Upload `tests/HardwareTest`, open the Serial Monitor at **9600 baud**, and work through [docs/TESTING.md](docs/TESTING.md). Don't continue until every part passes.
4. **Upload `SignGlove`.** Board: **Arduino Uno**.
5. **Calibrate.** On first start the LCD asks for an **open hand**, then a **fist** (thumb bent fully across the fingers). The result is saved in EEPROM, so it survives power-off.
6. **Train your letters** (recommended). Every hand is different, so see [docs/ALPHABET.md](docs/ALPHABET.md).

---

## Controls

| Action | SIGN mode | RPS mode |
|---|---|---|
| Button short press | switch to RPS | switch to SIGN |
| Button long press (1.5 s) | clear text | reset score |
| Hold the button while powering on | recalibrate the glove | |

**LEDs in SIGN mode:** yellow = holding a letter · green = typed · red = shape not recognized.
**LEDs in RPS mode:** green = you win · red = you lose · yellow = draw.

### Serial Monitor commands (9600 baud, line ending "Newline")

| Type | Does |
|---|---|
| `?` | help |
| `m` | switch mode |
| `c` | recalibrate |
| `tA` | train letter **A** on your hand (any letter; `t-` = open hand) |
| `l` | list all letter templates |
| `d` | restore the default alphabet |
| `p` | live finger values on/off (also works in Serial Plotter) |
| `x` | clear the text |

---

## Design choices

- **The thumb is read on a digital pin.** The LCD uses A4/A5, which leaves only 4 analog pins for 5 sensors. The thumb uses an RC timer instead (see [HOW_IT_WORKS](docs/HOW_IT_WORKS.md#2-the-thumb-rc-timer)).
- **Not every letter is real ASL.** ASL tells many letters apart by hand rotation or motion, which flex sensors can't see. 15 letters use their real ASL shape and 11 use custom finger patterns. Any letter can be retrained.
- **The platform is 3 sides of a box, not a triangle.** An SG90 turns only 180°. The faces of a triangle are 120° apart, so the servo could reach only 2 of them.
- **The robot can't cheat.** Its move is picked at random at the same instant your hand is read.
