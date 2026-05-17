/*
=====================================================================
 Split-Flap Diagnostic -- Measure 28BYJ-48 steps-per-revolution
=====================================================================

 Part of github.com/brandock/split-flap, a fork of
 github.com/JonnyBooker/split-flap.

PURPOSE
  Drives the motor at low RPM and counts motor steps between two
  consecutive rising edges of the Hall sensor. Reports the measured
  steps-per-revolution to Serial.

  Useful for characterizing 28BYJ-48 motors that ship with inconsistent
  internal gear ratios:
    ~516       -- 1/16 gearbox variant
    ~2038-2052 -- 1/64 (often 63.68:1)
  Use the nearest integer as STEPS in the slave firmware.

HOW TO USE
  1) Flash this sketch onto a slave Nano with the motor connected.
  2) Open Serial Monitor at 115200 baud after reset.
  3) Press any key to measure one full revolution. The count prints.
  4) Repeat to confirm consistency. Average several runs for accuracy.

ASSUMPTIONS
  HALL is KY-003 ACTIVE-LOW. For active-high sensors, set
  HALL_ACTIVE_LOW to 0.

  Pin assignments match the standard Kingsman/Bezek slave wiring
  (ULN2003 driver on pins 8-11, Hall on pin 7).
=====================================================================
*/

#include <Arduino.h>
#include <Stepper.h>

// === Wiring (Kingsman/ULN2003 + 28BYJ-48) ===
#define STEPPERPIN1 11
#define STEPPERPIN2 10
#define STEPPERPIN3 9
#define STEPPERPIN4 8
#define HALLPIN     7

// Direction: -1 reverses if needed
#define ROTATIONDIRECTION  -1

// Hall polarity: KY-003 is typically ACTIVE LOW (0 when magnet present)
#define HALL_ACTIVE_LOW    1

// Stepper: use the odd pin order that matches many ULN2003 boards.
// (If motion is ugly, try (P1,P2,P3,P4) instead.)
#define GUESS_STEPS_PER_REV  2048   // not used for math, just to init the class
Stepper stepper(GUESS_STEPS_PER_REV, STEPPERPIN1, STEPPERPIN3, STEPPERPIN2, STEPPERPIN4);

static inline bool hallActive() {
  int v = digitalRead(HALLPIN);
  return HALL_ACTIVE_LOW ? (v == LOW) : (v == HIGH);
}

void setup() {
  Serial.begin(115200);
  pinMode(HALLPIN, INPUT_PULLUP);  // safe with KY-003

  // slow & steady so the Hall transition is reliable
  stepper.setSpeed(6);  // RPM; raise later if needed

  Serial.println(F("\n--- 28BYJ steps-per-rev measurer ---"));
  Serial.println(F("Press any key to measure one full revolution."));
}

void stepOne() {
  stepper.step(ROTATIONDIRECTION * 1);
}

// Step out of the magnet field, advance to the NEXT rising edge,
// then count steps until the following rising edge (one full revolution).
void loop() {
  if (Serial.available() == 0) return;
  while (Serial.available()) Serial.read();   // drain buffer

  // 1) Ensure starting position is outside the magnet field
  while (hallActive()) stepOne();

  // 2) Advance to first rising edge (inactive -> active)
  bool prev = false; // false = inactive
  while (true) {
    bool cur = hallActive();
    if (!prev && cur) break;  // rising edge seen
    prev = cur;
    stepOne();
  }

  // 3) Count steps until next rising edge -> one full rev
  long count = 0;
  prev = true; // in active zone just after a rising edge
  while (true) {
    stepOne();
    count++;
    bool cur = hallActive();
    if (!prev && cur) break;  // next rising edge
    prev = cur;
  }

  Serial.print(F("Measured steps/rev = "));
  Serial.println(count);
  Serial.println(F("Press a key to measure again.\n"));
}
