// =====================================================================
//  config.h  -  every pin, threshold and timing value in one place.
//  Change values here instead of searching through SignGlove.ino.
//  Full wiring guide: docs/WIRING.md
// =====================================================================
#pragma once

// ---------------------------------------------------------------------
//  Pins
// ---------------------------------------------------------------------
// Flex sensors on index..pinky. Each one is a voltage divider:
//   5V -> flex sensor -> analog pin -> 47k (or 10k) resistor -> GND
#define PIN_INDEX   A0
#define PIN_MIDDLE  A1
#define PIN_RING    A2
#define PIN_PINKY   A3

// A4 (SDA) and A5 (SCL) belong to the I2C LCD, so there is no analog pin
// left for the thumb. The thumb is read on a DIGITAL pin with an RC timer:
//   5V -> thumb flex -> NODE -> 0.1uF capacitor (+ leg) ; (- leg) -> GND
//                       NODE -> 330 ohm (150..1k is fine) -> D2
#define PIN_THUMB   2
#define THUMB_ENABLED true   // false = ignore the thumb (if the RC circuit isn't built)

#define PIN_BUTTON  4        // push button between D4 and GND (internal pull-up, no resistor)
#define PIN_BUZZER  5        // passive buzzer (+) ; (-) to GND
#define PIN_TRIG    7        // HC-SR04 TRIG
#define PIN_ECHO    8        // HC-SR04 ECHO
#define PIN_SERVO   9        // SG90 signal (orange). Power it from the Uno's own 5V/GND pins.
#define PIN_LED_GREEN  10    // each LED: pin -> 220 ohm -> LED long leg; short leg -> GND
#define PIN_LED_YELLOW 11
#define PIN_LED_RED    12

// ---------------------------------------------------------------------
//  LCD
// ---------------------------------------------------------------------
#define LCD_ADDR 0x27        // 0x3F on some modules. tests/I2C_Scanner prints yours.

// ---------------------------------------------------------------------
//  Thumb RC timing
// ---------------------------------------------------------------------
#define THUMB_DISCHARGE_US 1000   // time to empty the capacitor before each reading
#define THUMB_TIMEOUT_US   40000  // give up after 40 ms (= raw 10000, sensor disconnected)

// ---------------------------------------------------------------------
//  Sign recognition  (see docs/HOW_IT_WORKS.md)
// ---------------------------------------------------------------------
#define SAMPLE_MS        20    // read the glove every 20 ms (50 times per second)
#define SMOOTHING        30    // % of each new reading mixed in. Lower = smoother but slower
#define HOLD_MS          700   // hold a sign this long to type the letter
#define SPACE_MS         2500  // hold an open hand this long to type a space
#define MATCH_MAX_DIST   130   // max total difference (5 fingers x 0..100) to accept a sign
#define MATCH_MARGIN     25    // best letter must beat the 2nd best by at least this much

// ---------------------------------------------------------------------
//  Rock Paper Scissors
// ---------------------------------------------------------------------
// Servo angle at which each face of the platform points at the player.
// An SG90 turns only 180 degrees, so the 3 faces are 3 sides of a box (90 degrees apart).
#define ANGLE_ROCK      5
#define ANGLE_PAPER     90
#define ANGLE_SCISSORS  175
#define ANGLE_REST      90

#define NEAR_CM          15    // hand closer than this = "hand is out", round starts
#define FAR_CM           25    // hand must move farther than this before the next round
#define SHUFFLE_MS       350   // how often the platform jumps while waiting
#define RESULT_MIN_MS    2500  // keep the result on screen at least this long
#define RPS_MAX_DIST     160   // max difference (4 fingers x 0..100) to accept rock/paper/scissors
