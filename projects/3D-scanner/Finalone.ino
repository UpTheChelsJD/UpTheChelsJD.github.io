
/*
  DIY Arduino 3D Scanner
  Arduino Uno + CNC Shield V3
  Sharp GP2Y0A21YK0F

  Y-axis: Rotating platform
  X/Z axes: Vertical Sharp IR sensor movement

  NEW SCANNING SETTINGS:
    - 15 scanning layers
    - 400 sensor readings per layer
    - 14 vertical lifts
    - 5 motor steps per lift
    - Slower Y-axis rotation
    - Automatic return to starting height

  Serial Commands (115200 baud):
    t = Toggle live sensor readings
    r = Rotate platform once
    u = Move sensor upward by 5 steps
    s = Start complete scan
    q = Stop current motion

  IMPORTANT:
  202 motor steps = one calibrated revolution.
  400 readings may share angular positions
  until Y-axis microstepping is increased.

  No limit switches or homing.
*/

#include <Arduino.h>
#include <math.h>

// =====================================
// PIN CONNECTIONS
// =====================================

const byte SENSOR_PIN = A4;

const byte STEP_X = 2;
const byte DIR_X  = 5;

const byte STEP_Y = 3;
const byte DIR_Y  = 6;

const byte STEP_Z = 4;
const byte DIR_Z  = 7;

const byte ENABLE_PIN = 8;

// =====================================
// SCANNING SETTINGS
// =====================================

// Calibrated full revolution
const long Y_STEPS_PER_REV = 202;

// FOUR TIMES MORE SENSOR READINGS
const int POINTS_PER_REV = 400;

// 15 total scanning layers
const int NUM_LAYERS = 15;

// Move upward by 5 steps after each
// layer, except the final layer
const long LIFT_STEPS_PER_LAYER = 5;

// Motor directions
const byte X_UP = HIGH;
const byte Z_UP = HIGH;
const byte Y_FORWARD = HIGH;

// NEW: Slower rotating platform
// Original: 10000 microseconds
// New: 30000 microseconds
const unsigned int Y_STEP_INTERVAL_US = 30000;

// Keep vertical lifting speed unchanged
const unsigned int LIFT_STEP_INTERVAL_US = 10000;

// Wait for a fresh sensor measurement
const unsigned int SENSOR_SETTLE_MS = 60;

// Sensor voltage
const float ADC_REFERENCE_VOLTS = 5.0;

bool liveReadings = true;
bool stopped = false;

// =====================================
// STOP CONTROL
// =====================================

bool stopRequested() {

  while (Serial.available()) {

    char c = Serial.read();

    if (c == 'q' || c == 'Q') {
      stopped = true;
    }
  }

  return stopped;
}

bool waitWithStop(unsigned long durationMs) {

  unsigned long start = millis();

  while (millis() - start < durationMs) {

    if (stopRequested()) {
      return false;
    }

    delay(1);
  }

  return true;
}

// =====================================
// VERTICAL MOTOR DIRECTION
// =====================================

void setLiftDirection(bool upward) {

  digitalWrite(
    DIR_X,
    upward ? X_UP : !X_UP
  );

  digitalWrite(
    DIR_Z,
    upward ? Z_UP : !Z_UP
  );

  delayMicroseconds(10);
}

// =====================================
// MOTOR MOVEMENT
// =====================================

bool moveSteps(bool lift, long count) {

  unsigned int interval = lift
    ? LIFT_STEP_INTERVAL_US
    : Y_STEP_INTERVAL_US;

  for (long i = 0; i < count; i++) {

    if (stopRequested()) {
      return false;
    }

    if (lift) {

      // Move X and Z together
      digitalWrite(STEP_X, HIGH);
      digitalWrite(STEP_Z, HIGH);

    } else {

      // Rotate platform using Y
      digitalWrite(STEP_Y, HIGH);
    }

    delayMicroseconds(5);

    digitalWrite(STEP_X, LOW);
    digitalWrite(STEP_Y, LOW);
    digitalWrite(STEP_Z, LOW);

    delayMicroseconds(interval - 5);
  }

  return true;
}

// =====================================
// SHARP IR SENSOR
// =====================================

bool printReading(
  int layer,
  float angle,
  long liftSteps
) {

  // Wait for sensor to settle
  if (!waitWithStop(SENSOR_SETTLE_MS)) {
    return false;
  }

  unsigned long total = 0;

  // Average 5 ADC measurements
  for (byte i = 0; i < 5; i++) {

    if (stopRequested()) {
      return false;
    }

    total += analogRead(SENSOR_PIN);

    delay(1);
  }

  float raw = total / 5.0;

  float volts =
    raw * ADC_REFERENCE_VOLTS / 1023.0;

  // Approximate distance conversion
  float cm = volts > 0.1
    ? 27.86 * pow(volts, -1.15)
    : -1;

  if (cm < 10 || cm > 80) {
    cm = -1;
  }

  // Output CSV data
  Serial.print(layer);
  Serial.print(',');

  Serial.print(angle, 2);
  Serial.print(',');

  Serial.print(liftSteps);
  Serial.print(',');

  Serial.print(raw, 1);
  Serial.print(',');

  Serial.print(volts, 3);
  Serial.print(',');

  Serial.println(cm, 2);

  return true;
}

void printHeader() {

  Serial.println(
    F("layer,angle_deg,lift_steps,raw_adc,volts,distance_cm_est")
  );
}

// =====================================
// AUTOMATIC 15-LAYER SCAN
// =====================================

bool scan() {

  setLiftDirection(true);

  printHeader();

  long totalLiftSteps = 0;

  // Exactly 15 scanning layers
  for (int layer = 0; layer < NUM_LAYERS; layer++) {

    long yPosition = 0;

    // 400 sensor readings per layer
    for (int point = 0; point < POINTS_PER_REV; point++) {

      // Target motor position
      long target =
        (long)point * Y_STEPS_PER_REV
        / POINTS_PER_REV;

      // Rotate platform to target
      if (!moveSteps(false, target - yPosition)) {
        return false;
      }

      yPosition = target;

      // Record sensor measurement
      if (!printReading(
        layer,
        360.0 * yPosition / Y_STEPS_PER_REV,
        totalLiftSteps
      )) {
        return false;
      }
    }

    // Finish exact programmed revolution
    if (!moveSteps(
      false,
      Y_STEPS_PER_REV - yPosition
    )) {
      return false;
    }

    // =================================
    // LIFT ONLY BETWEEN LAYERS
    // =================================

    // 15 layers means only 14 lifts
    if (layer < NUM_LAYERS - 1) {

      // Raise sensor by 5 steps
      if (!moveSteps(
        true,
        LIFT_STEPS_PER_LAYER
      )) {
        return false;
      }

      totalLiftSteps +=
        LIFT_STEPS_PER_LAYER;
    }
  }

  if (stopRequested()) {
    return false;
  }

  Serial.println(
    F("# Scan complete.")
  );

  Serial.println(
    F("# Returning sensor to initial height.")
  );

  // =================================
  // AUTOMATIC RETURN DOWN
  // =================================

  setLiftDirection(false);

  // Return down by 70 steps
  bool returned = moveSteps(
    true,
    totalLiftSteps
  );

  // Restore upward direction
  setLiftDirection(true);

  if (returned) {

    Serial.println(
      F("# Return complete.")
    );

    Serial.println(
      F("# Ready for another scan.")
    );
  }

  return returned;
}

// =====================================
// ARDUINO SETUP
// =====================================

void setup() {

  const byte motorPins[] = {
    STEP_X, STEP_Y, STEP_Z,
    DIR_X, DIR_Y, DIR_Z
  };

  for (byte i = 0; i < 6; i++) {
    pinMode(motorPins[i], OUTPUT);
  }

  pinMode(ENABLE_PIN, OUTPUT);

  // Enable motor drivers
  digitalWrite(ENABLE_PIN, LOW);

  setLiftDirection(true);

  digitalWrite(DIR_Y, Y_FORWARD);

  pinMode(SENSOR_PIN, INPUT);

  analogReference(DEFAULT);

  Serial.begin(115200);

  delay(1000);

  Serial.println(
    F("# Arduino 3D Scanner Ready")
  );

  Serial.println(
    F("# 15 layers, 400 readings per layer")
  );

  Serial.println(
    F("# 14 vertical lifts, 5 steps each")
  );

  Serial.println(
    F("# t=live, r=rotate, u=lift, s=scan, q=stop")
  );

  printHeader();
}

// =====================================
// MAIN LOOP
// =====================================

void loop() {

  if (Serial.available()) {

    char command = Serial.read();

    if (
      command >= 'A' &&
      command <= 'Z'
    ) {
      command += 'a' - 'A';
    }

    if (
      command == '\r' ||
      command == '\n'
    ) {
      return;
    }

    if (command == 'q') {

      liveReadings = false;
      stopped = true;

      Serial.println(
        F("# Stopped; motors holding.")
      );

    } else if (command == 't') {

      stopped = false;
      liveReadings = !liveReadings;

    } else if (
      command == 'r' ||
      command == 'u' ||
      command == 's'
    ) {

      liveReadings = false;
      stopped = false;

      bool ok;

      if (command == 's') {

        ok = scan();

      } else {

        if (command == 'u') {
          setLiftDirection(true);
        }

        ok = moveSteps(
          command == 'u',
          command == 'u'
            ? LIFT_STEPS_PER_LAYER
            : Y_STEPS_PER_REV
        );
      }

      Serial.println(
        ok
          ? F("# Done; motors holding.")
          : F("# Stopped; check carriage position.")
      );
    }
  }

  // =====================================
  // LIVE SENSOR READINGS
  // =====================================

  if (
    liveReadings &&
    !Serial.available()
  ) {

    int raw = analogRead(SENSOR_PIN);

    float volts =
      raw * ADC_REFERENCE_VOLTS / 1023.0;

    float cm = volts > 0.1
      ? 27.86 * pow(volts, -1.15)
      : -1;

    if (cm < 10 || cm > 80) {
      cm = -1;
    }

    Serial.print(
      F("-1,-1,-1,")
    );

    Serial.print(raw);
    Serial.print(',');

    Serial.print(volts, 3);
    Serial.print(',');

    Serial.println(cm, 2);

    delay(200);
  }
}
