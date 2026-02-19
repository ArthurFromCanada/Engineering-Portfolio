#include <Wire.h>
#include "Adafruit_TCS34725.h"

// Initialize TCS34725 sensor
Adafruit_TCS34725 tcs = Adafruit_TCS34725(TCS34725_INTEGRATIONTIME_600MS, TCS34725_GAIN_1X);

// Raw color values
uint16_t Red, Green, Blue, Clear;

// Normalized color values
float normRed, normGreen, normBlue;

void setup() {
  Serial.begin(9600);
  Wire.begin();

  if (tcs.begin()) {
    Serial.println("TCS34725 sensor found!");
  } else {
    Serial.println("No TCS34725 sensor found, check wiring!");
    while (1)
      ;
  }

}

void loop() {
  Serial.println("Place LEGO in front of the sensor...");
  delay(2000);

  GetColors();
  IdentifyColor();

  Serial.println("----------------------");
  delay(1000);

}

void GetColors() {
  tcs.getRawData(&Red, &Green, &Blue, &Clear);

  float clearF = (Clear == 0) ? 1 : Clear;  // Prevent division by zero

  normRed = (float)Red / clearF;
  normGreen = (float)Green / clearF;
  normBlue = (float)Blue / clearF;

  Serial.print("Raw -> R: ");
  Serial.print(Red);
  Serial.print(" | G: ");
  Serial.print(Green);
  Serial.print(" | B: ");
  Serial.print(Blue);
  Serial.print(" | C: ");
  Serial.println(Clear);

  Serial.print("Normalized -> R: ");
  Serial.print(normRed, 3);
  Serial.print(" | G: ");
  Serial.print(normGreen, 3);
  Serial.print(" | B: ");
  Serial.println(normBlue, 3);
}

void IdentifyColor() {

  if (CheckSecondaryColors()) return;
  if (CheckPrimaryColors()) return;
  if (CheckNeutralColors()) return;

  Serial.println("Detected Color: Unknown");
}

bool CheckSecondaryColors() {

  // Orange: High red, moderate green, low blue
  if (normRed > 0.45 && normGreen > 0.25 && normBlue < 0.25 && (normRed - normGreen) < 0.25) {
    Serial.println("Detected Color: Orange");
    return true;
  }

  // Yellow: High red + green, low blue
  if (normRed > 0.4 && normGreen > 0.4 && normBlue < 0.2) {
    Serial.println("Detected Color: Yellow");
    return true;
  }

  // Purple: High red + blue, low green
  if (normRed > 0.3 && normBlue > 0.3 && normGreen < 0.2) {
    Serial.println("Detected Color: Purple");
    return true;
  }

  return false;
}

bool CheckPrimaryColors() {

  // Red: Red clearly higher than green and blue
  if (normRed > 0.44 && normGreen < 0.34 && normBlue < 0.32 && (normRed - normGreen) > 0.13 && (normRed - normBlue) > 0.16) {
    Serial.println("Detected Color: Red");
    return true;
  }

  // Green
  if (normGreen > 0.45 && normGreen > normRed + 0.20 && normGreen > normBlue + 0.10) {
    Serial.println("Detected Color: Green");
    return true;
  }

  // Blue
  if (normBlue > 0.50 && normBlue > normGreen + 0.15 && normBlue > normRed + 0.35 && normRed < 0.18) {
    Serial.println("Detected Color: Blue");
    return true;
  }

  if (normRed > 0.22 && normRed < 0.285 && normGreen > 0.35 && normGreen < 0.375 && normBlue > 0.37 && normBlue < 0.41) {
    Serial.println("Detected Color: White");
    return true;
  }

  return false;
}

bool CheckNeutralColors() {

  if (normRed < 0.15 && normGreen < 0.15 && normBlue < 0.15) {
    Serial.println("Detected Color: Black");
    return true;
  }
  if (normRed > 0.35 && normGreen > 0.25 && normBlue < 0.2 && normRed > normGreen && normGreen > normBlue) {
    Serial.println("Detected Color: Brown");
    return true;
  }
  if (normRed > 0.5 && normGreen > 0.5 && normBlue > 0.5 && normRed < 0.9 && normGreen < 0.9 && normBlue < 0.9) {
    Serial.println("Detected Color: Grey");
    return true;
  }

  return false;
}
