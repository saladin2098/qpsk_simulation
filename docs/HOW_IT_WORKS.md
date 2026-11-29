# How the code works

Everything lives in [`SignGlove/SignGlove.ino`](../SignGlove/SignGlove.ino). The file is split into 10 numbered sections, and this page follows the same order. All tunable numbers are in [`config.h`](../SignGlove/config.h).

```
 flex sensors ─► raw values ─► calibration ─► 0..100 bend ─► smoothing ─► bendNow[5]
                                                                              │
                         ┌────────────────────────────────────────────────────┤
                         ▼                                                    ▼
             MODE 1: compare with 26 letter                     MODE 2: compare with
             templates + "open hand"                            rock / paper / scissors
                         │                                                    │
             held 0.7 s? ─► type letter                 hand near? ─► 3 beeps ─► SHOOT ─► result
```

---

## 1. Fingers and the alphabet
Each letter is stored as 5 characters, one per finger (T I M R P): `'0'` straight, `'h'` half, `'1'` bent. On first run they're converted to numbers 0 / 50 / 100. The table is stored in flash (`PROGMEM`), because the Uno has only 2 KB of RAM.

## 2. The thumb RC timer
The Uno has 6 analog pins, and the LCD needs A4/A5. That leaves 4 for 5 fingers. The thumb is measured with **time** instead of voltage:

1. D2 is set to OUTPUT LOW for 1 ms, which **empties** the capacitor.
2. D2 is switched to INPUT, and the capacitor starts **charging** through the thumb sensor.
3. The code counts microseconds until D2 reads HIGH (about 2.6 V).

The charge time is roughly `0.8 × R × C`. Bending raises R, so the time grows: about 2.8 ms straight and up to 11 ms bent with 0.1 µF. The value is divided by 4 to fit in a 16-bit int, which gives the ~700 to ~2800 seen in tests.

## 3. Calibration and EEPROM
Raw values mean different things for each finger (the thumb is a time, the others a voltage). Calibration records each finger **straight** (open hand) and **bent** (fist):

```
bend = (raw − straight) × 100 / (bent − straight)      → clamped to 0..100
```

The formula works whether the raw value rises or falls when bending. Calibration and letter templates are saved in EEPROM in one `Store` struct, with a "magic number" that tells the code whether the EEPROM has been set up. A brand-new board has none, so it calibrates automatically.

## 4. Smoothing
Every 20 ms all 5 fingers are read, and each value is blended into the previous one:

```
bendNow = bendNow × 70% + newReading × 30%
```

This is an *exponential moving average*. It removes jitter without storing a history.

## 5. Matching a letter
For each of the 27 templates (26 letters plus the open hand), the code computes the **total difference**:

```
distance = |T − T_tpl| + |I − I_tpl| + |M − M_tpl| + |R − R_tpl| + |P − P_tpl|
```

The template with the smallest distance wins, but only if:
- the distance is under `MATCH_MAX_DIST` (130), so the shape is close enough, and
- it beats the second-best by at least `MATCH_MARGIN` (25), so it isn't ambiguous.

Otherwise the result is "unknown" (`?` on the LCD, red LED). This is a *nearest-neighbour classifier*. Training a letter just replaces its template with your averaged hand shape.

## 6. Typing (MODE 1)
A small state machine prevents accidental letters:

```
shape changes ──► start timer
same letter for HOLD_MS (0.7 s) and ≠ last typed letter ──► type it (beep, green LED)
open hand ──► "forget" the last letter (allows LL, SS…)
open hand for SPACE_MS (2.5 s) ──► type one space
```

The LCD shows the current guess, a `####` progress bar, and the last 16 typed characters.

## 7. Rock-paper-scissors (MODE 2)
Two states:

**`RPS_WAIT`**
- Every 350 ms the platform jumps to a random *different* face.
- The HC-SR04 is pinged every 60 ms: `distance = echo time × 0.034 / 2`.
- 3 readings in a row under 15 cm means a real hand, not noise, and **playRound()** starts.

**playRound()**
1. Three beeps: "Rock… Paper… Scissors…". The glove keeps being read during them (`waitMs`).
2. **SHOOT:** the hand is classified as rock, paper or scissors, using only the 4 fingers. The robot's move is picked **at the same instant** with `random()` mixed with `micros()`, so it never knows your hand.
3. The winner is computed with one line:
   ```
   ROCK=0, PAPER=1, SCISSORS=2      (each beats the one before it)
   r = (you − me + 3) % 3   →   0 draw · 1 you win · 2 you lose
   ```
4. The result goes to the LCD, the LEDs and a tune on the buzzer.

**`RPS_SHOW`:** waits at least 2.5 s **and** until your hand moves beyond 25 cm, then goes back to `RPS_WAIT`. The 15 cm / 25 cm gap (*hysteresis*) stops one hand from starting several rounds.

## 8. Timers: why servo, buzzer and sensors don't clash
| Feature | Hardware used |
|---|---|
| `Servo` | Timer1 (disables PWM on D9/D10, but LEDs only use on/off) |
| `tone()` | Timer2 (disables PWM on D3/D11, same) |
| `millis()`, `micros()` | Timer0 |

So the servo and buzzer run in the background while the code reads sensors. In SIGN mode the servo is **detached**, because an idle servo can add electrical noise to the flex readings.

## 9. Button
`INPUT_PULLUP` means the pin reads LOW when pressed. A press shorter than 40 ms is contact bounce and is ignored. Released before 1.5 s = short press (switch mode). Held 1.5 s = long press (clear text or reset score).

## 10. Memory use
About 16.8 KB of 32 KB flash and 1.1 KB of 2 KB RAM. Fixed strings use `F("…")` so they stay in flash instead of RAM.
