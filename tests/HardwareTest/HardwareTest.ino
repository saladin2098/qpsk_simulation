// =====================================================================
//  HardwareTest  -  test every part on its own, then the glove and the
//  whole system together. Same wiring as SignGlove/config.h.
//  What the readings should look like: docs/TESTING.md
//
//  Serial Monitor: 9600 baud, line ending "Newline".
//  Type a menu key and press Enter.
//  To STOP a running test: type any letter (e.g. s) and press Enter.
//  (Pressing Enter on an empty box may send nothing at all.)
// =====================================================================
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>

// ---- pins (keep in sync with SignGlove/config.h) ----
const uint8_t PIN_FLEX[5] = { 2, A0, A1, A2, A3 };   // [0] = thumb, a DIGITAL pin (RC timer)
const char   *NAME[5]     = { "THUMB", "INDEX", "MIDDLE", "RING", "PINKY" };
const uint8_t PIN_BUTTON = 4, PIN_BUZZER = 5, PIN_TRIG = 7, PIN_ECHO = 8, PIN_SERVO = 9;
const uint8_t PIN_G = 10, PIN_Y = 11, PIN_R = 12;

LiquidCrystal_I2C *lcd = nullptr;   // created only once an LCD is found
Servo servo;

// ---------------------------------------------------------------------
//  Shared helpers
// ---------------------------------------------------------------------
// Thumb: capacitor charge time in us / 4 (10000 = timeout). Others: analogRead.
int readFinger(uint8_t f) {
  if (f == 0) {
    pinMode(PIN_FLEX[0], OUTPUT); digitalWrite(PIN_FLEX[0], LOW);
    delayMicroseconds(1000);
    unsigned long t0 = micros();
    pinMode(PIN_FLEX[0], INPUT);
    while (digitalRead(PIN_FLEX[0]) == LOW && micros() - t0 < 40000UL) {}
    return (int)((micros() - t0) / 4);
  }
  analogRead(PIN_FLEX[f]);                    // dummy read, lets the ADC settle
  return analogRead(PIN_FLEX[f]);
}

int readCm() {
  digitalWrite(PIN_TRIG, LOW);  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH); delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);
  unsigned long us = pulseIn(PIN_ECHO, HIGH, 25000UL);
  return us ? (int)(us * 0.034 / 2) : 0;     // 0 = no echo
}

// True (and empties the input) when the user sent something = stop the test.
bool keyPressed() {
  if (!Serial.available()) return false;
  delay(20);
  while (Serial.available()) Serial.read();
  return true;
}

void stopHint() { Serial.println(F("   >>> to stop and see the result: type s + Enter <<<")); }

void bar(int value, int lo, int hi, uint8_t width) {
  int n = (long)(constrain(value, lo, hi) - lo) * width / max(hi - lo, 1);
  Serial.print('|');
  for (uint8_t i = 0; i < width; i++) Serial.print(i < n ? '#' : '.');
  Serial.print('|');
}

bool lcdStart() {
  if (lcd) return true;
  Wire.begin();
  Wire.setWireTimeout(25000, true);          // never hang if the LCD is missing
  const uint8_t addrs[2] = { 0x27, 0x3F };
  for (uint8_t a : addrs) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) {
      Serial.print(F("LCD found at 0x")); Serial.println(a, HEX);
      lcd = new LiquidCrystal_I2C(a, 16, 2);
      lcd->init(); lcd->backlight();
      return true;
    }
  }
  Serial.println(F("FAIL: no LCD at 0x27 or 0x3F. Check SDA->A4, SCL->A5, VCC->5V, GND."));
  return false;
}

// ---------------------------------------------------------------------
//  1-5 : one finger
// ---------------------------------------------------------------------
void testFinger(uint8_t f) {
  bool thumb = (f == 0);
  Serial.print(F("\n=== ")); Serial.print(NAME[f]); Serial.println(F(" flex sensor ==="));
  Serial.println(F("Keep the finger STRAIGHT for 2 seconds, then bend it fully, straighten, repeat."));
  stopHint();
  Serial.println();

  long straightSum = 0; int straightN = 0;
  int lo = 32767, hi = -1, straight = -1;
  unsigned long t0 = millis();
  uint16_t lines = 0;
  while (!keyPressed()) {
    int v = readFinger(f);
    if (millis() - t0 < 2000) { straightSum += v; straightN++; }
    else if (straight < 0) {
      straight = straightSum / max(straightN, 1);
      Serial.print(F(">> straight value = ")); Serial.print(straight); Serial.println(F("   now BEND it"));
    }
    lo = min(lo, v); hi = max(hi, v);

    Serial.print(NAME[f]); Serial.print(F("  raw=")); Serial.print(v);
    Serial.print(F("\tmin=")); Serial.print(lo); Serial.print(F(" max=")); Serial.print(hi);
    Serial.print('\t'); bar(v, 0, thumb ? 3000 : 1023, 30);

    // instant wiring diagnosis
    if (!thumb && v < 15)          Serial.print(F("  ~0V: flex not reaching 5V / broken wire"));
    else if (!thumb && v > 1010)   Serial.print(F("  ~5V: resistor to GND missing"));
    else if (thumb && v >= 10000)  Serial.print(F("  TIMEOUT: flex not reaching 5V, or open wire"));
    else if (thumb && v < 30)      Serial.print(F("  INSTANT: capacitor missing / wrong place"));
    Serial.println();
    if (++lines % 50 == 0) stopHint();         // reminder every ~5 s
    delay(100);
  }

  // verdict
  if (straight < 0) straight = straightSum / max(straightN, 1);
  int bent = (abs(lo - straight) > abs(hi - straight)) ? lo : hi;
  Serial.print(F("\nRESULT ")); Serial.print(NAME[f]);
  Serial.print(F(": straight=")); Serial.print(straight);
  Serial.print(F("  bent=")); Serial.println(bent);
  if (thumb) {
    float ratio = (float)max(bent, straight) / max(min(bent, straight), 1);
    Serial.print(F("  bent/straight ratio = ")); Serial.println(ratio, 2);
    if (straight >= 10000 || straight < 30) Serial.println(F("  FAIL - wiring problem (see messages above)"));
    else if (ratio >= 1.8) Serial.println(F("  PASS - good"));
    else if (ratio >= 1.3) Serial.println(F("  WEAK - works, but bend more / check the sensor is taped flat"));
    else Serial.println(F("  FAIL - barely changes: sensor may be cracked or bending the wrong way"));
  } else {
    int range = abs(bent - straight);
    Serial.print(F("  change = ")); Serial.println(range);
    if (straight < 15 || straight > 1010) Serial.println(F("  FAIL - wiring problem (see messages above)"));
    else if (range >= 150) Serial.println(F("  PASS - good"));
    else if (range >= 60)  Serial.println(F("  WEAK - works; a 47k resistor gives more range than 10k"));
    else Serial.println(F("  FAIL - barely changes: sensor cracked, loose, or bending the wrong way"));
    if (bent > straight) Serial.println(F("  note: value goes UP when bent (flex on GND side) - fine, calibration handles it"));
  }
}

// ---------------------------------------------------------------------
//  6-0, b : other parts
// ---------------------------------------------------------------------
void testDistance() {
  Serial.println(F("\n=== HC-SR04 distance ===\nMove your hand from 5 cm to 40 cm in front of it."));
  stopHint();
  while (!keyPressed()) {
    int cm = readCm();
    Serial.print(F("distance = ")); Serial.print(cm); Serial.print(F(" cm\t"));
    bar(cm, 0, 50, 25);
    if (cm == 0) Serial.print(F("  no echo (nothing within ~4 m, or TRIG/ECHO swapped)"));
    else if (cm < 15) Serial.print(F("  <- RPS would trigger here"));
    Serial.println();
    delay(100);
  }
}

void testLcd() {
  Serial.println(F("\n=== LCD ==="));
  if (!lcdStart()) return;
  lcd->clear(); lcd->setCursor(0, 0); lcd->print("Hello! LCD OK");
  Serial.println(F("Screen should show 'Hello! LCD OK' + a counter. Blank/blocks? turn the blue contrast screw."));
  stopHint();
  unsigned long n = 0;
  while (!keyPressed()) { lcd->setCursor(0, 1); lcd->print("count: "); lcd->print(n++); delay(200); }
}

void testServo() {
  Serial.println(F("\n=== SG90 servo === (keep fingers away)"));
  Serial.println(F("The Arduino can't feel the servo - YOU judge: did it move to each angle?"));
  servo.attach(PIN_SERVO);
  const int seq[] = { 90, 5, 90, 175, 90 };
  for (int a : seq) { Serial.print(F("angle ")); Serial.println(a); servo.write(a); delay(1000); }
  Serial.println(F("Sweeping 0..180..0 slowly"));
  for (int a = 0; a <= 180; a += 2) { servo.write(a); delay(20); }
  for (int a = 180; a >= 0; a -= 2) { servo.write(a); delay(20); }
  servo.write(90); delay(500); servo.detach();
  Serial.println(F("Moved smoothly          -> PASS"));
  Serial.println(F("Didn't move at all      -> power: plug red/brown straight into the Uno 5V/GND (not the breadboard)"));
  Serial.println(F("Holds but doesn't move  -> signal: orange wire must be on D9"));
  Serial.println(F("Menu re-printed by itself -> board reset = servo power problem (33uF cap / separate 5V)"));
}

void testBuzzer() {
  Serial.println(F("\n=== Passive buzzer === you should hear a rising scale"));
  const int notes[] = { 523, 587, 659, 698, 784, 880, 988, 1047 };
  for (int f : notes) { tone(PIN_BUZZER, f, 180); delay(220); }
  Serial.println(F("Silent? check + leg on D5. Same pitch every note? it's an ACTIVE buzzer (works, but one pitch)."));
}

void testLeds() {
  Serial.println(F("\n=== LEDs ==="));
  const uint8_t pins[3] = { PIN_G, PIN_Y, PIN_R };
  const char *names[3] = { "GREEN (D10)", "YELLOW (D11)", "RED (D12)" };
  for (uint8_t i = 0; i < 3; i++) {
    Serial.print(names[i]); Serial.println(F(" on"));
    digitalWrite(pins[i], HIGH); delay(1000); digitalWrite(pins[i], LOW);
  }
  Serial.println(F("An LED that stayed dark is probably reversed (long leg = +, towards the pin)."));
}

void testButton() {
  Serial.println(F("\n=== Button === press and release it a few times."));
  stopHint();
  bool last = digitalRead(PIN_BUTTON);
  Serial.println(last == LOW ? F("now: PRESSED") : F("now: released"));
  if (last == LOW) Serial.println(F("  (PRESSED without touching? wires are on 2 always-connected legs - use DIAGONAL legs)"));
  while (!keyPressed()) {
    bool v = digitalRead(PIN_BUTTON);
    if (v != last) { Serial.println(v == LOW ? F("PRESSED") : F("released")); last = v; delay(30); }
  }
}

// ---------------------------------------------------------------------
//  g / p / a : whole glove and whole system
// ---------------------------------------------------------------------
int gLo[5], gHi[5];
void resetRange() { for (uint8_t f = 0; f < 5; f++) { gLo[f] = 32767; gHi[f] = -1; } }

// 0 = straight .. 100 = bent, using the min/max seen so far (auto-calibration).
int percent(uint8_t f, int v, bool straightIsHigh) {
  gLo[f] = min(gLo[f], v); gHi[f] = max(gHi[f], v);
  int span = gHi[f] - gLo[f];
  if (span < 20) return 0;
  long p = (long)(v - gLo[f]) * 100 / span;
  return straightIsHigh ? 100 - p : p;       // analog fingers: straight = HIGH value
}

void testGlove() {
  Serial.println(F("\n=== Whole glove ==="));
  Serial.println(F("1) Open and close your hand fully 3 times (teaches min/max)."));
  Serial.println(F("2) Bend ONE finger at a time: only that finger's bar should move."));
  Serial.println(F("3) Try fist / open hand / peace sign."));
  stopHint();
  Serial.println();
  resetRange();
  while (!keyPressed()) {
    for (uint8_t f = 0; f < 5; f++) {
      int p = percent(f, readFinger(f), f != 0);
      Serial.print(NAME[f][0]); Serial.print(' ');
      if (p < 100) Serial.print(' ');
      if (p < 10) Serial.print(' ');
      Serial.print(p); Serial.print('%'); bar(p, 0, 100, 10); Serial.print(F("  "));
    }
    Serial.println();
    delay(150);
  }
  Serial.println(F("\nRaw min / max seen:"));
  for (uint8_t f = 0; f < 5; f++) {
    Serial.print(NAME[f]); Serial.print('\t'); Serial.print(gLo[f]); Serial.print(F(" / ")); Serial.println(gHi[f]);
  }
}

void testPlotter() {
  Serial.println(F("Close Serial Monitor, open Tools > Serial Plotter (9600). Reset the board to get the menu back."));
  delay(1500);
  while (true) {
    for (uint8_t f = 0; f < 5; f++) {
      Serial.print(NAME[f]); Serial.print(':'); Serial.print(readFinger(f));
      Serial.print(f < 4 ? ',' : '\n');
    }
    delay(50);
  }
}

void testAll() {
  Serial.println(F("\n=== Whole system ==="));
  Serial.println(F("LCD row 1: bend of T I M R P (0 = straight, 9 = bent). Row 2: distance."));
  Serial.println(F("Index finger bend moves the servo. LEDs: green far / yellow < 25 cm / red < 15 cm + beep."));
  Serial.println(F("Open/close your hand 3 times first. Watch: do the finger numbers jump when the servo moves?"));
  stopHint();
  bool haveLcd = lcdStart();
  servo.attach(PIN_SERVO);
  resetRange();
  unsigned long lastBeep = 0;
  while (!keyPressed()) {
    int p[5];
    for (uint8_t f = 0; f < 5; f++) p[f] = percent(f, readFinger(f), f != 0);
    int cm = readCm();
    servo.write(map(p[1], 0, 100, 0, 180));
    digitalWrite(PIN_G, cm == 0 || cm >= 25);
    digitalWrite(PIN_Y, cm > 0 && cm < 25 && cm >= 15);
    digitalWrite(PIN_R, cm > 0 && cm < 15);
    if (cm > 0 && cm < 15 && millis() - lastBeep > 500) { tone(PIN_BUZZER, 1500, 80); lastBeep = millis(); }

    char row0[17], row1[17];
    snprintf(row0, sizeof row0, "T%d I%d M%d R%d P%d ", min(p[0] / 10, 9), min(p[1] / 10, 9),
             min(p[2] / 10, 9), min(p[3] / 10, 9), min(p[4] / 10, 9));
    snprintf(row1, sizeof row1, "dist:%3d cm     ", cm);
    if (haveLcd) { lcd->setCursor(0, 0); lcd->print(row0); lcd->setCursor(0, 1); lcd->print(row1); }
    Serial.print(row0); Serial.print(F("  ")); Serial.println(row1);
    delay(100);
  }
  servo.detach();
  digitalWrite(PIN_G, LOW); digitalWrite(PIN_Y, LOW); digitalWrite(PIN_R, LOW);
}

// ---------------------------------------------------------------------
void menu() {
  Serial.println(F("\n========= HARDWARE TEST ========="));
  Serial.println(F(" Single parts:  1 thumb  2 index  3 middle  4 ring  5 pinky"));
  Serial.println(F("                6 distance  7 LCD  8 servo  9 buzzer  0 LEDs  b button"));
  Serial.println(F(" Together:      g whole glove   a whole system   p raw values for Serial Plotter"));
  Serial.println(F("Type a key + Enter:"));
}

void setup() {
  Serial.begin(9600);
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  pinMode(PIN_TRIG, OUTPUT); pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_G, OUTPUT); pinMode(PIN_Y, OUTPUT); pinMode(PIN_R, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  menu();
}

void loop() {
  if (!Serial.available()) return;
  char c = Serial.read();
  delay(20);
  while (Serial.available()) Serial.read();   // drop the Enter
  switch (c) {
    case '1': testFinger(0); break;
    case '2': testFinger(1); break;
    case '3': testFinger(2); break;
    case '4': testFinger(3); break;
    case '5': testFinger(4); break;
    case '6': testDistance(); break;
    case '7': testLcd(); break;
    case '8': testServo(); break;
    case '9': testBuzzer(); break;
    case '0': testLeds(); break;
    case 'b': testButton(); break;
    case 'g': testGlove(); break;
    case 'a': testAll(); break;
    case 'p': testPlotter(); break;
    default: return;
  }
  menu();
}
