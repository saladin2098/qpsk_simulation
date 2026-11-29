# The sign alphabet

Flex sensors measure only **how bent each finger is**. They can't see hand rotation, position or motion. ASL tells many letters apart exactly that way (for example U vs V vs H vs R, or M / N / S / T), so a pure ASL alphabet can't work on this glove.

Our alphabet is therefore a mix:
- **★ 15 letters** use their real **ASL** shape, because the glove can tell them apart.
- **11 letters** use **simple custom finger patterns** that are unique on the glove.

## Notation
Fingers in the order **T I M R P** (thumb, index, middle, ring, pinky).
`0` = straight · `½` = half bent · `1` = fully bent

| Letter | T I M R P | Shape |
|---|---|---|
| **A** ★ | 0 1 1 1 1 | fist, thumb up along the side |
| **B** ★ | 1 0 0 0 0 | flat hand, thumb folded on the palm |
| **C** ★ | ½ ½ ½ ½ ½ | curved "C" |
| **D** ★ | 1 0 1 1 1 | index up, others curled onto the thumb |
| **E** ★ | 1 ½ ½ ½ ½ | fingers clawed, thumb tucked |
| **F** ★ | 1 1 0 0 0 | "OK" sign |
| G | 1 0 1 0 0 | middle finger + thumb folded |
| H | 0 0 1 1 0 | "I love you" (thumb, index, pinky out) |
| **I** ★ | 1 1 1 1 0 | pinky up |
| J | 0 0 0 1 0 | only the ring finger folded *(hard)* |
| **K** ★ | 0 0 0 1 1 | thumb, index, middle out |
| **L** ★ | 0 0 1 1 1 | "L" shape |
| M | 0 0 1 0 0 | only the middle finger folded |
| N | 1 0 1 1 0 | "horns" with the thumb folded |
| O | 0 1 1 0 0 | index + middle folded |
| P | 1 0 0 1 0 | ring + thumb folded |
| Q | 0 1 0 0 1 | index + pinky folded *(hard)* |
| R | 1 1 1 0 0 | index + middle + thumb folded |
| **S** ★ | 1 1 1 1 1 | fist, thumb across the fingers |
| T | 0 1 0 0 0 | only the index folded |
| U | 0 0 0 0 1 | only the pinky folded |
| **V** ★ | 1 0 0 1 1 | peace sign |
| **W** ★ | 1 0 0 0 1 | three fingers up |
| **X** ★ | 1 ½ 1 1 1 | hooked index |
| **Y** ★ | 0 1 1 1 0 | thumb + pinky out |
| Z | 1 1 0 0 1 | middle + ring up *(hard)* |
| *rest* | 0 0 0 0 0 | open hand: between letters, or a space if held 2.5 s |

## Typing
- **Hold a letter for about 0.7 s.** The `####` bar on the LCD fills, then the letter is typed with a beep and the green LED.
- **Relax to an open hand between letters.** That's also how you type double letters (L → open → L).
- **Hold an open hand for 2.5 s** to type a space.
- **Long-press the button** to clear the text.

## Training letters on your own hand (recommended)
The default table assumes an "ideal" hand. Real fingers don't bend fully, and ring and middle move together. Training records **your** shape for a letter and saves it in EEPROM.

In the Serial Monitor (9600 baud, line ending "Newline"):

1. Type `tA` and press Enter (for letter A; works for any letter).
2. The LCD counts down 3, 2, 1. Form the letter and **hold it still** until the beep.
3. If the new shape is too close to another letter, the Serial Monitor prints `warning: very close to X`. Make one of them more distinct and train it again.

Other commands: `t-` trains the open-hand pose, `l` lists all templates (0–100 per finger), and `d` restores the defaults.

**Tips**
- Train the open hand first (`t-`), then the letters you use most (E T A O I N S H R).
- You can replace the hard letters (J, Q, Z) with **any** comfortable shape. Just train it.
- After recalibrating (`c`), consider training the letters again.

## Tuning (in `config.h`)
| Setting | Effect |
|---|---|
| `HOLD_MS` (700) | how long to hold a letter. Higher = fewer accidental letters |
| `MATCH_MAX_DIST` (130) | how close a shape must be. Lower = stricter, more "?" |
| `MATCH_MARGIN` (25) | how clearly the best letter must win. Higher = fewer mix-ups |
| `SMOOTHING` (30) | lower = steadier but slower readings |
