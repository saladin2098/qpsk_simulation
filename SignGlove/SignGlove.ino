// =====================================================================
//  Sign Language Glove  +  Rock-Paper-Scissors robot
//  ---------------------------------------------------------------------
//  Hardware : Arduino Uno, 5x SparkFun Flex Sensor 2.2", LCD1602 (I2C),
//             SG90 servo, HC-SR04 ultrasonic sensor, passive buzzer,
//             green / yellow / red LEDs, one push button.
//  Library  : "LiquidCrystal I2C" by Frank de Brabander (Library Manager).
//             Servo, Wire and EEPROM come with the Arduino IDE.
//
//  MODE 1 - SIGN : make a letter with the glove and hold it ~0.7 s -> it is
//                  typed on the LCD. Relax to an open hand between letters.
//                  Open hand held for 2.5 s = space.
//  MODE 2 - RPS  : the platform shuffles; hold your hand (rock / paper /
//                  scissors) near the distance sensor -> 3 beeps -> SHOOT ->
//                  win / lose / draw.
//
//  Button : short press = switch mode
//           long press (1.5 s) = clear text (SIGN) / reset score (RPS)
//           hold while powering on = recalibrate the glove
//  Serial Monitor (9600 baud, "Newline") : type ? for the command list.
//
//  How the code works, step by step: docs/HOW_IT_WORKS.md
//
//  FILE MAP
//    1. Fingers and the alphabet ........ what each letter looks like
//    2. Saved settings (EEPROM) ......... calibration + letter templates
//    3. Helpers ......................... LCD, LEDs, buzzer
//    4. Reading the glove ............... raw values -> 0..100 bend
//    5. Calibration ..................... open hand + fist
//    6. Matching ........................ which letter is closest?
//    7. MODE 1: sign -> text
//    8. MODE 2: rock paper scissors
//    9. Button, serial commands, training
//   10. setup() / loop()
// =====================================================================
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>
#include <EEPROM.h>
#include "config.h"

LiquidCrystal_I2C lcd(LCD_ADDR, 16, 2);
Servo platform;

// =====================================================================
//  1. Fingers and the alphabet
// =====================================================================
enum { THUMB, INDEX, MIDDLE, RING, PINKY, NFINGERS };
const char FINGER_NAME[NFINGERS] = { 'T', 'I', 'M', 'R', 'P' };
const uint8_t ANALOG_PIN[NFINGERS] = { 0, PIN_INDEX, PIN_MIDDLE, PIN_RING, PIN_PINKY };

// Current hand shape: smoothed bend of each finger, 0 = straight .. 100 = fully bent.
int16_t bendNow[NFINGERS];

// Default alphabet. One string per letter, fingers in the order T I M R P.
//   '0' = straight    'h' = half bent    '1' = fully bent
// "ASL" letters look like the real American Sign Language letter. The rest are
// custom shapes, because ASL tells them apart by hand rotation or motion, which
// flex sensors cannot see. Any letter can be retrained on your own hand (tA).
// Stored in flash (PROGMEM) to save RAM.
const char DEFAULT_ALPHABET[26][6] PROGMEM = {
  "01111", // A  ASL  fist, thumb up along the side
  "10000", // B  ASL  flat hand, thumb folded on palm
  "hhhhh", // C  ASL  curved "C" shape
  "10111", // D  ASL  index up, others curled onto thumb
  "1hhhh", // E  ASL  fingers clawed down, thumb tucked
  "11000", // F  ASL  "OK" sign
  "10100", // G       middle finger folded, thumb folded
  "00110", // H       "I love you" (thumb, index, pinky out)
  "11110", // I  ASL  pinky up
  "00010", // J       only ring finger folded   (hard - retrain if you like)
  "00011", // K  ASL~ thumb, index, middle out
  "00111", // L  ASL  "L" shape
  "00100", // M       only middle finger folded
  "10110", // N       "horns" (index + pinky up, thumb folded)
  "01100", // O       index + middle folded, thumb/ring/pinky out
  "10010", // P       ring folded, thumb folded
  "01001", // Q       thumb out, index + pinky folded (hard)
  "11100", // R       index + middle folded, ring + pinky up
  "11111", // S  ASL  fist, thumb across the fingers
  "01000", // T       only index folded
  "00001", // U       only pinky folded
  "10011", // V  ASL  peace sign
  "10001", // W  ASL  three fingers up
  "1h111", // X  ASL  hooked index finger
  "01110", // Y  ASL  thumb + pinky out
  "11001", // Z       middle + ring up only (hard)
};
// Template #26 is the open hand (all straight): the "neutral" pose between letters.
const int8_t REST_LETTER = 26;

// =====================================================================
//  2. Saved settings (EEPROM - survives power-off)
// =====================================================================
const uint16_t STORE_MAGIC = 0x5C1A;   // marks the EEPROM as "already set up"
struct Store {
  uint16_t magic;
  int16_t  straightRaw[NFINGERS];      // raw reading with the finger straight
  int16_t  bentRaw[NFINGERS];          // raw reading with the finger bent
  uint8_t  tpl[27][NFINGERS];          // 26 letters + rest pose, each finger 0..100
} store;

void saveStore() { store.magic = STORE_MAGIC; EEPROM.put(0, store); }

// Turn the '0' / 'h' / '1' strings above into numbers 0 / 50 / 100.
void loadDefaultTemplates() {
  for (uint8_t l = 0; l < 26; l++)
    for (uint8_t f = 0; f < NFINGERS; f++) {
      char c = pgm_read_byte(&DEFAULT_ALPHABET[l][f]);
      store.tpl[l][f] = (c == '1') ? 100 : (c == 'h') ? 50 : 0;
    }
  for (uint8_t f = 0; f < NFINGERS; f++) store.tpl[REST_LETTER][f] = 0;
}

// =====================================================================
//  3. Helpers
// =====================================================================
enum Mode { MODE_SIGN, MODE_RPS } mode = MODE_SIGN;
bool livePrint = false;   // 'p' command: stream finger values to Serial

// Print a full 16-character LCD row (pads with spaces so old text disappears).
void lcdLine(uint8_t row, const char *s) {
  char buf[17];
  uint8_t i = 0;
  for (; i < 16 && s[i]; i++) buf[i] = s[i];
  for (; i < 16; i++) buf[i] = ' ';
  buf[16] = 0;
  lcd.setCursor(0, row);
  lcd.print(buf);
}

void leds(bool g, bool y, bool r) {
  digitalWrite(PIN_LED_GREEN, g);
  digitalWrite(PIN_LED_YELLOW, y);
  digitalWrite(PIN_LED_RED, r);
}

// tone() plays in the background (Timer2), so beep() returns immediately.
void beep(int freq, int ms) { tone(PIN_BUZZER, freq, ms); }

// =====================================================================
//  4. Reading the glove
// =====================================================================
// Raw value of one finger.
//   Index..pinky: analogRead 0..1023. Goes DOWN when the finger bends.
//   Thumb: charge time of the capacitor (microseconds / 4). Goes UP when bent.
int readRaw(uint8_t f) {
  if (f == THUMB) {
    // RC timer: empty the capacitor, then measure how long the flex sensor
    // takes to charge it back to a logic HIGH (~2.6 V).
    // More bend -> more resistance -> slower charging -> bigger number.
    pinMode(PIN_THUMB, OUTPUT);
    digitalWrite(PIN_THUMB, LOW);
    delayMicroseconds(THUMB_DISCHARGE_US);
    unsigned long t0 = micros();
    pinMode(PIN_THUMB, INPUT);
    while (digitalRead(PIN_THUMB) == LOW && micros() - t0 < THUMB_TIMEOUT_US) {}
    unsigned long dt = micros() - t0;
    return (int)min(dt / 4UL, 32000UL);      // /4 keeps it inside int16 range
  }
  // The flex divider has a high resistance, so the ADC needs a dummy read
  // to settle after switching channels. Then average two readings.
  analogRead(ANALOG_PIN[f]);
  return (analogRead(ANALOG_PIN[f]) + analogRead(ANALOG_PIN[f])) / 2;
}

// Raw -> 0..100 using the calibration. Works whether the raw value
// goes up or down when bending, because it uses both calibration points.
int16_t rawToBend(uint8_t f, int raw) {
  long s = store.straightRaw[f], b = store.bentRaw[f];
  if (s == b) return 0;
  long v = (long)(raw - s) * 100 / (b - s);
  return (int16_t)constrain(v, 0, 100);
}

// Read all fingers and update bendNow[] with an exponential moving average:
// new = old * 70% + reading * 30%  (with SMOOTHING = 30). Removes jitter.
void sampleHand() {
  for (uint8_t f = 0; f < NFINGERS; f++) {
    if (f == THUMB && !THUMB_ENABLED) { bendNow[f] = 0; continue; }
    int16_t b = rawToBend(f, readRaw(f));
    bendNow[f] = (bendNow[f] * (100 - SMOOTHING) + b * SMOOTHING) / 100;
  }
  if (livePrint) {   // "T:12,I:3,..." format also works in Tools > Serial Plotter
    for (uint8_t f = 0; f < NFINGERS; f++) {
      Serial.print(FINGER_NAME[f]); Serial.print(':'); Serial.print(bendNow[f]);
      Serial.print(f < NFINGERS - 1 ? ',' : '\n');
    }
  }
}

unsigned long lastSample = 0;
void sampleIfDue() {
  if (millis() - lastSample >= SAMPLE_MS) { lastSample = millis(); sampleHand(); }
}

// Like delay(), but keeps reading the glove. The servo and tone keep running
// on their own hardware timers.
void waitMs(unsigned long ms) {
  unsigned long t0 = millis();
  while (millis() - t0 < ms) sampleIfDue();
}

// Average raw values over `ms` milliseconds (used by calibration).
void averageRaw(int16_t out[NFINGERS], unsigned long ms) {
  long sum[NFINGERS] = { 0 };
  int n = 0;
  unsigned long t0 = millis();
  while (millis() - t0 < ms) {
    for (uint8_t f = 0; f < NFINGERS; f++) sum[f] += readRaw(f);
    n++;
    delay(10);
  }
  for (uint8_t f = 0; f < NFINGERS; f++) out[f] = sum[f] / n;
}

// =====================================================================
//  5. Calibration: record each finger straight (open hand) and bent (fist)
// =====================================================================
void countdown(const char *msg, uint8_t seconds) {
  char buf[17];
  for (int s = seconds; s > 0; s--) {
    lcdLine(0, msg);
    snprintf(buf, sizeof buf, "in %d...", s);
    lcdLine(1, buf);
    beep(1000, 60);
    delay(1000);
  }
  lcdLine(1, "HOLD STILL");
  beep(1500, 150);
}

void calibrate() {
  Serial.println(F("\n== Calibration =="));
  leds(false, true, false);
  countdown("OPEN hand, flat", 3);
  averageRaw(store.straightRaw, 1500);
  countdown("FIST, thumb over", 3);       // bend the thumb FULLY across the fingers
  averageRaw(store.bentRaw, 1500);

  // Check every finger actually changed; a tiny change means a wiring problem.
  bool ok = true;
  for (uint8_t f = 0; f < NFINGERS; f++) {
    if (f == THUMB && !THUMB_ENABLED) continue;
    int diff = abs(store.bentRaw[f] - store.straightRaw[f]);
    Serial.print(FINGER_NAME[f]);
    Serial.print(F("  straight=")); Serial.print(store.straightRaw[f]);
    Serial.print(F("  bent="));     Serial.print(store.bentRaw[f]);
    Serial.print(F("  diff="));     Serial.println(diff);
    int minDiff = (f == THUMB) ? 40 : 25;
    if (diff < minDiff) {
      ok = false;
      Serial.print(F("  !! finger ")); Serial.print(FINGER_NAME[f]);
      Serial.println(F(" barely changes - check its wiring/resistor"));
    }
  }
  saveStore();
  for (uint8_t f = 0; f < NFINGERS; f++) bendNow[f] = 0;
  lcdLine(0, ok ? "Calibration OK" : "Check fingers!");
  lcdLine(1, ok ? "" : "see Serial Mon.");
  leds(ok, false, !ok);
  beep(ok ? 2000 : 300, 300);
  delay(1500);
  leds(false, false, false);
}

// =====================================================================
//  6. Matching: compare the hand with every template, pick the closest
// =====================================================================
// Total difference between the current hand and a template
// (sum over fingers of |bend - template|). 0 = perfect match.
int distanceTo(const uint8_t *tpl, uint8_t firstFinger) {
  int d = 0;
  for (uint8_t f = firstFinger; f < NFINGERS; f++) {
    if (f == THUMB && !THUMB_ENABLED) continue;
    d += abs(bendNow[f] - (int)tpl[f]);
  }
  return d;
}

// Returns 0..25 for a letter, REST_LETTER for an open hand, -1 if unsure.
// "Unsure" = nothing is close enough, or the two best letters are too similar.
int8_t classifyLetter() {
  int best = 32767, second = 32767;
  int8_t bestIdx = -1;
  for (int8_t l = 0; l <= REST_LETTER; l++) {
    int d = distanceTo(store.tpl[l], THUMB);
    if (d < best) { second = best; best = d; bestIdx = l; }
    else if (d < second) second = d;
  }
  if (best > MATCH_MAX_DIST || second - best < MATCH_MARGIN) return -1;
  return bestIdx;
}

// =====================================================================
//  7. MODE 1: sign language -> text
// =====================================================================
char text[49] = "";               // typed text (oldest characters drop off when full)
int8_t candidate = -2;            // what the glove shows right now
unsigned long candidateSince = 0; // since when it has shown that
int8_t lastTyped = -1;            // last letter typed; must change before it can repeat
bool spaceTyped = false;
unsigned long lastSignLcd = 0;

void addChar(char c) {
  size_t n = strlen(text);
  if (n >= sizeof(text) - 1) { memmove(text, text + 1, n); n--; }  // drop oldest
  text[n] = c; text[n + 1] = 0;
  Serial.print(F("Text: ")); Serial.println(text);
}

// LCD row 0: "SIGN  see:A ####" (#### fills up while holding a letter)
// LCD row 1: last 16 typed characters
void showSignScreen() {
  char top[17];
  char seen = (candidate >= 0 && candidate < 26) ? 'A' + candidate
            : (candidate == REST_LETTER) ? '-' : '?';
  unsigned long held = (candidate >= 0) ? millis() - candidateSince : 0;
  uint8_t bar = (candidate >= 0 && candidate < 26 && candidate != lastTyped)
                ? min(held * 4 / HOLD_MS, 4UL) : 0;
  snprintf(top, sizeof top, "SIGN  see:%c ", seen);
  for (uint8_t i = 0; i < 4; i++) top[12 + i] = (i < bar) ? '#' : ' ';
  top[16] = 0;
  lcdLine(0, top);
  size_t n = strlen(text);
  lcdLine(1, n > 16 ? text + n - 16 : text);
}

void signLoop() {
  int8_t c = classifyLetter();
  if (c != candidate) { candidate = c; candidateSince = millis(); }   // shape changed: restart timer
  unsigned long held = millis() - candidateSince;

  if (candidate >= 0 && candidate < 26) {                 // a letter
    bool ready = held >= HOLD_MS && candidate != lastTyped;
    if (ready) {
      addChar('A' + candidate);
      lastTyped = candidate;
      spaceTyped = false;
      beep(1800, 80);
      leds(true, false, false);                           // green = typed
    } else if (candidate != lastTyped) {
      leds(false, true, false);                           // yellow = holding...
    }
  } else if (candidate == REST_LETTER) {                  // open hand = neutral
    lastTyped = -1;                                       // allows double letters (L, open, L)
    leds(false, false, false);
    size_t n = strlen(text);
    if (held >= SPACE_MS && !spaceTyped && n > 0 && text[n - 1] != ' ') {
      addChar(' ');
      spaceTyped = true;
      beep(900, 60);
    }
  } else {                                                // unknown shape
    if (held > 400) leds(false, false, true);             // red after 0.4 s
  }

  if (millis() - lastSignLcd > 120) { lastSignLcd = millis(); showSignScreen(); }
}

// =====================================================================
//  8. MODE 2: rock paper scissors
// =====================================================================
enum { ROCK, PAPER, SCISSORS };
const char *const RPS_NAME[3] = { "ROCK", "PAPER", "SCISS" };
const uint8_t RPS_ANGLE[3] = { ANGLE_ROCK, ANGLE_PAPER, ANGLE_SCISSORS };
// Hand templates, fingers T I M R P. The thumb is ignored (people hold it differently).
const uint8_t RPS_TPL[3][NFINGERS] = {
  { 0, 100, 100, 100, 100 },   // rock     = fist
  { 0,   0,   0,   0,   0 },   // paper    = open hand
  { 0,   0,   0, 100, 100 },   // scissors = index + middle out
};

// RPS_WAIT: shuffling, waiting for a hand.  RPS_SHOW: showing the result.
enum RpsState { RPS_WAIT, RPS_SHOW } rpsState = RPS_WAIT;
uint8_t scoreYou = 0, scoreMe = 0, scoreDraw = 0;
int8_t platformPos = PAPER;
unsigned long lastShuffle = 0, lastPing = 0, resultSince = 0;
uint8_t nearCount = 0, farCount = 0;

// HC-SR04: send a 10 us pulse, time the echo. Sound travels 0.034 cm/us,
// there and back, so distance = time * 0.034 / 2. Returns 999 if no echo.
int readDistanceCm() {
  digitalWrite(PIN_TRIG, LOW);  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH); delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);
  unsigned long us = pulseIn(PIN_ECHO, HIGH, 25000UL);   // ~4 m max
  if (us == 0) return 999;
  return (int)(us * 0.034 / 2);
}

// Closest of rock / paper / scissors (index..pinky only), or -1 if unclear.
int8_t classifyRps() {
  int best = 32767; int8_t idx = -1;
  for (int8_t g = 0; g < 3; g++) {
    int d = distanceTo(RPS_TPL[g], INDEX);
    if (d < best) { best = d; idx = g; }
  }
  return best <= RPS_MAX_DIST ? idx : -1;
}

void showScore() {
  char buf[17];
  snprintf(buf, sizeof buf, "You %u  Me %u", scoreYou, scoreMe);
  lcdLine(1, buf);
}

void enterRpsWait() {
  rpsState = RPS_WAIT;
  nearCount = 0;
  platform.attach(PIN_SERVO);
  lcdLine(0, "RPS: hand out ->");
  showScore();
  leds(false, false, false);
}

void playRound() {
  // 1) "Rock... Paper... Scissors..." - the platform stops shuffling, 3 beeps.
  lcdLine(0, "Rock..");     beep(700, 150); leds(false, true, false);  waitMs(450);
  lcdLine(0, "Paper..");    beep(700, 150); leds(false, false, false); waitMs(450);
  lcdLine(0, "Scissors.."); beep(700, 150); leds(false, true, false);  waitMs(450);

  // 2) SHOOT: read the player's hand and pick the robot's move at the same
  //    instant. The robot's pick is random and never looks at the hand.
  int8_t you = classifyRps();
  int8_t me = (int8_t)((random(3000) + micros()) % 3);   // player's timing adds randomness
  platformPos = me;
  platform.write(RPS_ANGLE[me]);
  beep(1400, 250);
  lcdLine(0, "SHOOT!");
  waitMs(500);                                           // let the servo arrive

  // 3) Show the result.
  char top[17];
  if (you < 0) {
    snprintf(top, sizeof top, "U:???   M:%s", RPS_NAME[me]);
    lcdLine(0, top);
    lcdLine(1, "Unclear hand!");
    leds(false, true, true);
    beep(250, 300);
    Serial.println(F("RPS: hand shape not recognised"));
  } else {
    snprintf(top, sizeof top, "U:%-5s M:%s", RPS_NAME[you], RPS_NAME[me]);
    lcdLine(0, top);
    // ROCK=0, PAPER=1, SCISSORS=2: each move beats the one just before it,
    // so (you - me) mod 3 is 0 = draw, 1 = you win, 2 = you lose.
    int r = (you - me + 3) % 3;
    char bottom[17];
    if (r == 1) {
      scoreYou++; leds(true, false, false);
      snprintf(bottom, sizeof bottom, "YOU WIN!   %u:%u", scoreYou, scoreMe);
      lcdLine(1, bottom);
      beep(1047, 120); waitMs(140); beep(1319, 120); waitMs(140); beep(1568, 300);
    } else if (r == 2) {
      scoreMe++; leds(false, false, true);
      snprintf(bottom, sizeof bottom, "YOU LOSE   %u:%u", scoreYou, scoreMe);
      lcdLine(1, bottom);
      beep(523, 200); waitMs(230); beep(392, 200); waitMs(230); beep(262, 400);
    } else {
      scoreDraw++; leds(false, true, false);
      snprintf(bottom, sizeof bottom, "DRAW       %u:%u", scoreYou, scoreMe);
      lcdLine(1, bottom);
      beep(880, 150); waitMs(200); beep(880, 150);
    }
    Serial.print(F("RPS: you=")); Serial.print(RPS_NAME[you]);
    Serial.print(F(" me="));      Serial.print(RPS_NAME[me]);
    Serial.print(F(" -> "));      Serial.print(r == 1 ? F("WIN") : r == 2 ? F("LOSE") : F("DRAW"));
    Serial.print(F("   (win/lose/draw ")); Serial.print(scoreYou); Serial.print('/');
    Serial.print(scoreMe); Serial.print('/'); Serial.print(scoreDraw); Serial.println(')');
  }
  rpsState = RPS_SHOW;
  resultSince = millis();
  farCount = 0;
}

void rpsLoop() {
  if (millis() - lastPing < 60) return;    // HC-SR04 needs ~60 ms between pings
  lastPing = millis();
  int cm = readDistanceCm();

  if (rpsState == RPS_WAIT) {
    // The platform jumps to a random different face every SHUFFLE_MS.
    if (millis() - lastShuffle > SHUFFLE_MS) {
      lastShuffle = millis();
      int8_t next = (platformPos + 1 + random(2)) % 3;
      platformPos = next;
      platform.write(RPS_ANGLE[next]);
    }
    // 3 "near" readings in a row (~180 ms) = the hand is really there, not noise.
    nearCount = (cm < NEAR_CM) ? nearCount + 1 : 0;
    if (nearCount >= 3) playRound();
  } else {
    // Next round only after the result was shown long enough AND the hand left.
    farCount = (cm > FAR_CM) ? farCount + 1 : 0;
    if (millis() - resultSince > RESULT_MIN_MS && farCount >= 5) enterRpsWait();
  }
}

// =====================================================================
//  9. Mode switching, button, serial commands, letter training
// =====================================================================
void enterSignMode() {
  mode = MODE_SIGN;
  platform.write(ANGLE_REST);
  delay(300);
  platform.detach();       // an idle servo can add electrical noise to the flex readings
  candidate = -2; lastTyped = -1;
  leds(false, false, false);
  lcd.clear();
  Serial.println(F("Mode: SIGN"));
}

void toggleMode() {
  if (mode == MODE_SIGN) { mode = MODE_RPS; Serial.println(F("Mode: RPS")); enterRpsWait(); }
  else enterSignMode();
  beep(1200, 80);
}

void longPress() {
  if (mode == MODE_SIGN) { text[0] = 0; Serial.println(F("Text cleared")); }
  else { scoreYou = scoreMe = scoreDraw = 0; showScore(); Serial.println(F("Score reset")); }
  beep(600, 200);
}

// Short press (released before 1.5 s) = toggleMode, long press = longPress.
// Presses shorter than 40 ms are contact bounce and are ignored.
bool btnWasDown = false, longDone = false;
unsigned long btnDownAt = 0;
void handleButton() {
  bool down = digitalRead(PIN_BUTTON) == LOW;   // INPUT_PULLUP: pressed = LOW
  if (down && !btnWasDown) { btnDownAt = millis(); longDone = false; }
  if (down && !longDone && millis() - btnDownAt > 1500) { longDone = true; longPress(); }
  if (!down && btnWasDown && !longDone && millis() - btnDownAt > 40) toggleMode();
  btnWasDown = down;
}

void printTemplates() {
  Serial.println(F("Letter  T   I   M   R   P"));
  for (uint8_t l = 0; l <= REST_LETTER; l++) {
    Serial.print(l < 26 ? (char)('A' + l) : '-'); Serial.print(F("     "));
    for (uint8_t f = 0; f < NFINGERS; f++) {
      Serial.print(' ');
      if (store.tpl[l][f] < 100) Serial.print(' ');
      if (store.tpl[l][f] < 10) Serial.print(' ');
      Serial.print(store.tpl[l][f]);
    }
    Serial.println();
  }
}

// Record the current hand shape as the template for one letter.
void trainLetter(int8_t l) {
  char msg[17];
  if (l < 26) snprintf(msg, sizeof msg, "Show letter %c", 'A' + l);
  else snprintf(msg, sizeof msg, "Show OPEN hand");
  countdown(msg, 3);
  for (uint8_t i = 0; i < 15; i++) { sampleHand(); delay(SAMPLE_MS); }   // let smoothing settle
  long sum[NFINGERS] = { 0 }; int n = 0;
  unsigned long t0 = millis();
  while (millis() - t0 < 1000) {                                        // average over 1 s
    sampleHand();
    for (uint8_t f = 0; f < NFINGERS; f++) sum[f] += bendNow[f];
    n++; delay(SAMPLE_MS);
  }
  for (uint8_t f = 0; f < NFINGERS; f++) store.tpl[l][f] = sum[f] / n;
  saveStore();
  Serial.print(F("Saved ")); Serial.println(l < 26 ? (char)('A' + l) : '-');

  // Warn if the new shape is so close to another letter that they'd get confused.
  for (int8_t o = 0; o <= REST_LETTER; o++) {
    if (o == l) continue;
    int d = 0;
    for (uint8_t f = 0; f < NFINGERS; f++) {
      if (f == THUMB && !THUMB_ENABLED) continue;
      d += abs((int)store.tpl[l][f] - (int)store.tpl[o][f]);
    }
    if (d < MATCH_MARGIN * 2) {
      Serial.print(F("  warning: very close to "));
      Serial.println(o < 26 ? (char)('A' + o) : '-');
    }
  }
  beep(2000, 150);
  lcd.clear();
}

void printHelp() {
  Serial.println(F("\nCommands:  m = switch mode   c = calibrate   p = live sensor print on/off"));
  Serial.println(F("           tA = train letter A with your hand (any letter, t- = open hand)"));
  Serial.println(F("           l = list letter templates   d = default alphabet   x = clear text"));
}

void handleSerial() {
  if (!Serial.available()) return;
  char c = Serial.read();
  switch (c) {
    case 'm': toggleMode(); break;
    case 'c': calibrate(); lcd.clear(); break;
    case 'p': livePrint = !livePrint; break;
    case 'l': printTemplates(); break;
    case 'd': loadDefaultTemplates(); saveStore(); Serial.println(F("Default alphabet restored")); break;
    case 'x': text[0] = 0; break;
    case '?': printHelp(); break;
    case 't': {                                   // "tA" = train letter A
      unsigned long t0 = millis();
      while (!Serial.available() && millis() - t0 < 3000) {}
      char L = toupper(Serial.read());
      if (L >= 'A' && L <= 'Z') trainLetter(L - 'A');
      else if (L == '-') trainLetter(REST_LETTER);
      else Serial.println(F("usage: tA  (t + letter)"));
      break;
    }
    default: break;                               // newline etc. are ignored
  }
}

// =====================================================================
//  10. setup() / loop()
// =====================================================================
void setup() {
  Serial.begin(9600);
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  pinMode(PIN_LED_GREEN, OUTPUT);
  pinMode(PIN_LED_YELLOW, OUTPUT);
  pinMode(PIN_LED_RED, OUTPUT);
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_BUZZER, OUTPUT);

  Wire.begin();
  Wire.setWireTimeout(25000, true);   // a loose LCD wire must not freeze the program
  lcd.init();
  lcd.backlight();
  lcdLine(0, "Sign Glove + RPS");
  lcdLine(1, "starting...");
  leds(true, true, true); delay(300); leds(false, false, false);   // LED check

  // Load calibration + letters. First run (or button held) -> calibrate.
  EEPROM.get(0, store);
  bool forceCal = digitalRead(PIN_BUTTON) == LOW;
  if (store.magic != STORE_MAGIC) {
    loadDefaultTemplates();
    forceCal = true;
  }
  if (forceCal) calibrate();

  randomSeed(micros() ^ ((unsigned long)readRaw(INDEX) << 8) ^ readRaw(THUMB));
  printHelp();
  enterSignMode();
}

void loop() {
  handleButton();
  handleSerial();
  sampleIfDue();
  if (mode == MODE_SIGN) signLoop();
  else rpsLoop();
}
