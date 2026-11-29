# Testing the hardware

Upload **`tests/HardwareTest`** and open the **Serial Monitor at 9600 baud**, with the line ending set to **"Newline"**.

- **Start a test:** type its key and press **Enter**.
- **Stop a test and see its verdict:** type any letter (for example `s`) and press **Enter**. Pressing Enter on an empty box may send nothing, so the test keeps running.

```
 Single parts:  1 thumb  2 index  3 middle  4 ring  5 pinky
                6 distance  7 LCD  8 servo  9 buzzer  0 LEDs  b button
 Together:      g whole glove   a whole system   p raw values for Serial Plotter
```

Exact numbers vary between sensors and resistors, and calibration in the main program adapts to them. What matters is that **each value changes clearly when you bend** and never sits at an extreme (0, 1023, or timeout).

---

## Part 1: each part on its own

### `2`–`5` Index, middle, ring, pinky (analog A0–A3)
Hold the finger **straight for 2 s**, then bend it fully, straighten it, and repeat. Stop the test to get **PASS / WEAK / FAIL**.

| | with 47 kΩ | with 10 kΩ |
|---|---|---|
| straight | ~600 – 720 | ~250 – 330 |
| fully bent | ~300 – 450 | ~90 – 160 |
| change | **150+ = PASS** | often 100–200 |

The value **goes down** when you bend.

| You see | Meaning |
|---|---|
| stuck near **0** | flex not reaching 5V, or a broken wire |
| stuck near **1023** | the resistor to GND is missing or loose |
| jumps ±50 while the finger is still | loose jumper, or the resistor isn't seated in the breadboard |
| barely changes (< 60) | sensor cracked, loose on the glove, or mounted the wrong way round |
| moves during the **wrong** finger's test | wires to A0–A3 swapped |

### `1` Thumb (digital D2, RC timer)
This value is the capacitor's charge time, so it **goes up** when you bend.

| | measured on our glove (0.1 µF electrolytic, 330 Ω) |
|---|---|
| straight | ~700 – 750 |
| bent | ~1800 – 2800 (depends on how far the thumb bends) |
| bent ÷ straight | **1.8+ = PASS** (ours: 2.5 – 4.0) · 1.3–1.8 = WEAK |

| You see | Meaning |
|---|---|
| **10000 / TIMEOUT** | the capacitor never charges: flex not reaching 5V, or an open wire |
| **below 30 / INSTANT** | the capacitor is missing or in the wrong row |
| straight much above 1500 | wrong capacitor (0.22 or 0.47 µF instead of 0.1 µF) |

How far you bend the thumb changes the reading a lot (1843 vs 2838 in two of our runs). Mount the sensor over the middle joint, and bend the thumb **fully** across the palm when calibrating.

### `6` Distance (HC-SR04)
Move your hand slowly from 5 cm to 40 cm.
- **Expected:** values that follow your hand within about ±1–2 cm.
- **0** = no echo: nothing within ~4 m, TRIG and ECHO swapped, or no 5V.
- Values jumping while the hand is still: the sensor is seeing the table, so aim it up a little.
- `<- RPS would trigger here` appears below 15 cm, the game's trigger distance.

### `7` LCD
It finds the address by itself and shows **"Hello! LCD OK"** with a counter. If the backlight is on but nothing is written, turn the contrast screw.

### `8` Servo
It moves to 90° → 5° → 90° → 175° → 90°, then sweeps. **The Arduino can't sense the servo, so you decide whether it passed.**

| You see | Meaning |
|---|---|
| moves smoothly | PASS |
| doesn't move, arm turns freely by hand | **no power**: plug red and brown straight into the Uno's 5V/GND |
| holds position but doesn't move | **no signal**: the orange wire must be on D9 |
| the menu prints again by itself | the board reset because the servo drew too much current: add the 33 µF capacitor |

### `9` Buzzer · `0` LEDs · `b` Button
- **Buzzer:** a rising 8-note scale. If every note has the same pitch, it's an active buzzer.
- **LEDs:** green → yellow → red, 1 s each. One stays dark = it's reversed (the long leg goes towards the pin).
- **Button:** prints `PRESSED` / `released`. If it shows PRESSED without being touched, the wires are on two always-connected legs, so use **diagonal** legs.

---

## Part 2: everything together

### `g` Whole glove
1. **Open and close your hand fully 3 times.** This teaches the test each finger's min and max.
2. **Bend one finger at a time.** Only that finger's bar should move a lot. Ring and middle naturally move together a bit, but should stay under about 30%.
3. Try these shapes:

| Shape | Expected (T I M R P) |
|---|---|
| open hand | all near **0%** |
| fist | all near **100%** |
| peace sign ✌ | T high, **I M low**, R P high |
| "L" | **T I low**, M R P high |
| pinky up (letter I) | T I M R high, **P low** |

```
T   5%|..........|  I   3%|..........|  M   8%|#.........|  R   4%|..........|  P   2%|..........|   ← open
T  92%|#########.|  I  97%|#########.|  M  99%|#########.|  R  95%|#########.|  P  96%|#########.|   ← fist
```

### `a` Whole system
- **LCD row 1:** `T0 I0 M0 R0 P0`, the bend of each finger (0 = straight … 9 = bent).
- **LCD row 2:** the distance in cm.
- **Index finger bend → servo angle.**
- **LEDs follow distance:** green far · yellow under 25 cm · red under 15 cm, with a beep.

**The key check:** while the servo moves, the other finger numbers should change by no more than 1–2. If they jump, the servo is disturbing the power, so add the 33 µF capacitor.

### `p` Serial Plotter
Streams the raw values of all 5 sensors. Close the Serial Monitor and open **Tools → Serial Plotter**. Reset the board to get the menu back.

---

## When everything passes
Upload **`SignGlove`**. After calibration, type `p` in the Serial Monitor: every finger should read about **0 when straight and 100 when bent**.
