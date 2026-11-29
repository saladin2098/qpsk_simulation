# Troubleshooting

## Uploading

### `protocol expects OK byte 0x10 but got 0xfc` / `programmer is out of sync`
We hit this on a **CH340 Uno clone** (`/dev/ttyUSB0`) on Ubuntu. What we found:
- The board identifies itself correctly (ATmega328P, Uno bootloader), so **"Arduino Uno" is the right board** and the chip is fine.
- Sketches already on the board run perfectly at **9600 baud**. Only uploading, which runs at **115200 baud**, gets corrupted bytes at random, even with nothing attached to the board.
- **Not the cause:** the Linux kernel update (the CH340 driver code was identical in both kernels), the upload speed (6 nearby speeds tested, all failed), or another program holding the port.

**What to try:**
1. Close the Serial Monitor and Serial Plotter before uploading.
2. Put the board on a **non-conductive surface**: not a metal laptop case, and not black or pink anti-static foam (it conducts).
3. Use a **different, short USB data cable**, plugged straight into the computer (no hub). Try another USB port.
4. Make sure **nothing is connected to D0/D1**.
5. Try **another computer**. If it uploads there, the problem is the cable or the computer's USB. If it fails everywhere, the board's USB-serial section has probably degraded: use another Uno.

### Permission denied on `/dev/ttyUSB0` (Linux)
```bash
sudo usermod -aG dialout $USER      # then log out and back in
```

### `LiquidCrystal_I2C.h: No such file`
Install **"LiquidCrystal I2C"** by Frank de Brabander from Library Manager.

---

## Hardware

| Problem | Fix |
|---|---|
| LCD lit but blank | turn the blue contrast screw; check `LCD_ADDR` (`0x27` or `0x3F`) |
| LCD shows nothing at all | SDA→A4, SCL→A5, VCC, GND; run `tests/I2C_Scanner` |
| Servo doesn't move from the breadboard | breadboard rail split or loose: power the servo from the **Uno's 5V/GND pins** directly |
| Servo moves, board resets | current spikes: add the 33 µF capacitor across servo power |
| Finger always 0 / always 100 | wiring or resistor on that pin, then recalibrate |
| Thumb TIMEOUT (10000) | the thumb flex isn't reaching 5V, or a wire is open |
| Thumb below 30 | the capacitor is missing or in the wrong row |
| Button always "PRESSED" | wired to two always-connected legs: use **diagonal** legs |
| LED stays dark | reversed: the long leg goes towards the pin |
| RPS starts by itself | the sensor sees the table or the platform. Aim it higher or lower `NEAR_CM` |

## Recognition

| Problem | Fix |
|---|---|
| Wrong letters / flickering | **train your own letters** (`tA`…); raise `HOLD_MS`; lower `SMOOTHING` |
| Lots of `?` | train the letters; raise `MATCH_MAX_DIST` a little |
| Two letters get confused | make one shape more distinct and retrain; raise `MATCH_MARGIN` |
| Thumb letters (A/S, K/V) confused | recalibrate with the thumb **fully** bent in the fist |
| Readings jump when the servo moves | servo power: 33 µF capacitor, servo on the Uno's own 5V pin |
| Unclear hand in RPS | open the hand fully for paper and close it tightly for rock. Scissors = only index + middle out |
