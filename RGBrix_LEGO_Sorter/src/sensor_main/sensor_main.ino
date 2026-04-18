/**
 * sensor_main.ino — LEGO colour detection and sorting
 * Author: Arthur Chen
 *
 * Responsibilities:
 *   - Read RGB and clear channel data from a TCS34725 colour sensor
 *   - Normalize raw readings against the clear channel for ambient-light independence
 *   - Classify the detected colour (Red, Green, Blue, White, or Unknown)
 *   - Drive a continuous-rotation servo to rotate a sorting plate to the
 *     correct position based on the detected colour and the previous position
 */

#include <Wire.h>
#include <Servo.h>
#include "Adafruit_TCS34725.h"

// TCS34725 colour sensor instantiation
// Integration time of 600 ms and 1× gain gives a stable, high-resolution reading
// in typical indoor lighting.
Adafruit_TCS34725 tcs = Adafruit_TCS34725(TCS34725_INTEGRATIONTIME_600MS, TCS34725_GAIN_1X);

// Sorting plate servo instance
// Continuous-rotation servo: ~1300 µs = CCW, 1500 µs = stop, ~1700 µs = CW
Servo plateServo;

// Sensor reading globals
uint16_t Red, Green, Blue, Clear;      // Raw 16-bit channel values from the sensor
float    normRed, normGreen, normBlue; // Channels normalized to [0.0, 1.0] against Clear

// State for colour
// Tracks the last confirmed colour so MovePlateTo() can calculate the shortest
// rotation path from the current position to the new target slot.
String lastColor = "Unknown";

// Setup ran once
void setup() {
  Serial.begin(9600);
  Wire.begin();

  plateServo.attach(3);
  plateServo.writeMicroseconds(1500);  // Hold servo stationary at startup

  if (tcs.begin()) {
    Serial.println("TCS34725 sensor found!");
  } else {
    Serial.println("No TCS34725 sensor found, check wiring!");
    while (1);  // Halt; sensor is required for operation
  }
}

// Continuous main loop
void loop() {
  Serial.println("Place LEGO in front of the sensor...");
  delay(2000);  // Give the user time to position the brick

  GetColors();
  String detectedColor = DetectColour();

  // Only rotate the plate when the colour has actually changed, to avoid
  // re-triggering the servo on consecutive identical readings.
  if (detectedColor != lastColor) {
    MovePlateTo(detectedColor);
    lastColor = detectedColor;
  }

  Serial.println("----------------------");
  delay(1000);
}

// Get colour function
// Reads raw RGBC data from the TCS34725 and normalizes each colour channel
// against the clear (broadband) channel. Normalization removes the influence
// of ambient light intensity so DetectColour() only needs to compare ratios.
void GetColors() {
  tcs.getRawData(&Red, &Green, &Blue, &Clear);

  // Guard against division by zero when the sensor is in complete darkness
  float clearF = (Clear == 0) ? 1 : Clear;

  normRed   = (float)Red   / clearF;
  normGreen = (float)Green / clearF;
  normBlue  = (float)Blue  / clearF;

  // Print raw values for calibration and debugging
  Serial.print("Raw -> R: ");   Serial.print(Red);
  Serial.print(" | G: ");       Serial.print(Green);
  Serial.print(" | B: ");       Serial.print(Blue);
  Serial.print(" | C: ");       Serial.println(Clear);

  // Print normalized values (3 decimal places)
  Serial.print("Normalized -> R: "); Serial.print(normRed,   3);
  Serial.print(" | G: ");            Serial.print(normGreen, 3);
  Serial.print(" | B: ");            Serial.println(normBlue, 3);
}

// Colour detector
// Classifies the current normalized reading using empirically tuned thresholds.
//
// Colour rules (checked in priority order):
//   1. Red   — normRed dominant and above 0.39
//   2. Green — normGreen dominant and above 0.40
//   3. Blue  — normBlue dominant and above 0.40
//   4. White — all three channels fall within narrow mid-range bands
//           (white scatters roughly equally across all wavelengths)
//
// Returns the colour name as a String, or "Unknown" if no rule matches.
String DetectColour() {
  if (normRed > 0.39 && normRed > normGreen && normRed > normBlue) {
    Serial.println("Detected Color: Red");
    return "Red";
  }

  if (normGreen > 0.40 && normGreen > normRed && normGreen > normBlue) {
    Serial.println("Detected Color: Green");
    return "Green";
  }

  if (normBlue > 0.40 && normBlue > normGreen && normBlue > normRed) {
    Serial.println("Detected Color: Blue");
    return "Blue";
  }

  // White: no single channel dominates; all sit in a characteristic mid-range band
  if (normRed   > 0.22  && normRed   < 0.285 &&
      normGreen > 0.35  && normGreen < 0.375 &&
      normBlue  > 0.37  && normBlue  < 0.39) {
    Serial.println("Detected Color: White");
    return "White";
  }

  Serial.println("Detected Color: Unknown");
  return "Unknown";
}

// Calibrate plate movement
// Rotates the sorting plate from its current slot (lastColor) to the slot
// corresponding to the new colour.
//
// The plate has three physical slots arranged around its circumference:
//    - Red → Green → Blue (and back)
// Each adjacent move takes approximately 850–900 ms; skipping a slot takes ~1300 ms.
// Direction (CW/CCW) is chosen to reach the target in the fewest steps.
//
// Servo pulse widths:
//   ~1300 µs — counter-clockwise (CCW)
//   ~1700 µs — clockwise (CW)
//    1500 µs — stopped
//
// Note: the direction comments in each branch refer to the physical rotation
// of the plate, not the servo output polarity.
void MovePlateTo(String color) {
  // White bricks go to a shared default slot — no rotation needed
  if (color == "White") {
    Serial.println("Color is White – no movement needed.");
    return;
  }

  Serial.print("Moving plate for color: ");
  Serial.println(color);

  // Moves to green compartment
  if (color == "Red" && lastColor == "Unknown") {
    plateServo.writeMicroseconds(1300);  // CCW — adjacent slot
    delay(850);
  } else if (color == "Red" && lastColor == "Green") {
    plateServo.writeMicroseconds(1700);  // CW — adjacent slot
    delay(900);
  } else if (color == "Red" && lastColor == "Blue") {
    plateServo.writeMicroseconds(1300);  // CCW — skip one slot
    delay(1300);

  // Moves to red compartment
  } else if (color == "Green" && lastColor == "Unknown") {
    plateServo.writeMicroseconds(1300);  // CCW — skip one slot
    delay(1300);
  } else if (color == "Green" && lastColor == "Red") {
    plateServo.writeMicroseconds(1300);  // CCW — adjacent slot
    delay(850);
  } else if (color == "Green" && lastColor == "Blue") {
    plateServo.writeMicroseconds(1700);  // CW — adjacent slot
    delay(900);

  // Moves to blue compartment
  } else if (color == "Blue" && lastColor == "Unknown") {
    plateServo.writeMicroseconds(1700);  // CW — adjacent slot
    delay(900);
  } else if (color == "Blue" && lastColor == "Red") {
    plateServo.writeMicroseconds(1300);  // CCW — skip one slot
    delay(1300);
  } else if (color == "Blue" && lastColor == "Green") {
    plateServo.writeMicroseconds(1300);  // CCW — adjacent slot
    delay(850);

  // Moves to unknown/home compartment
  } else if (color == "Unknown" && lastColor == "Red") {
    plateServo.writeMicroseconds(1700);  // CW — adjacent slot
    delay(900);
  } else if (color == "Unknown" && lastColor == "Green") {
    plateServo.writeMicroseconds(1300);  // CCW — skip one slot
    delay(1300);
  } else if (color == "Unknown" && lastColor == "Blue") {
    plateServo.writeMicroseconds(1300);  // CCW — adjacent slot
    delay(850);
  }

  plateServo.writeMicroseconds(1500);  // Stop the servo once the plate has reached its target
}
