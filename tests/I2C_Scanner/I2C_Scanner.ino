// =====================================================================
//  I2C_Scanner - finds the address of the I2C LCD (usually 0x27 or 0x3F).
//  Open Serial Monitor at 9600 baud. Put the address it prints into
//  SignGlove/config.h -> LCD_ADDR.  (HardwareTest test 7 also finds it.)
// =====================================================================
#include <Wire.h>

void setup() {
  Serial.begin(9600);
  Wire.begin();
  Wire.setWireTimeout(25000, true);    // don't hang if SDA/SCL are miswired
  Serial.println(F("Scanning I2C bus..."));
  byte found = 0;
  for (byte a = 1; a < 127; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) {
      Serial.print(F("Found device at 0x")); Serial.println(a, HEX);
      found++;
    }
  }
  if (!found) Serial.println(F("Nothing found: check SDA->A4, SCL->A5, VCC->5V, GND."));
  Serial.println(F("done"));
}

void loop() {}
