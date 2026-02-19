#include <Wire.h>
#include <Servo.h>
#include "Adafruit_TCS34725.h"


// Initialize TCS34725 sensor
Adafruit_TCS34725 tcs = Adafruit_TCS34725(TCS34725_INTEGRATIONTIME_600MS, TCS34725_GAIN_1X);
// Servo for rotating plate
Servo plateServo;

// Raw color values
uint16_t Red, Green, Blue, Clear;
// Normalized color values
float normRed, normGreen, normBlue;
String lastColor = "Unknown";  // Track last confirmed stable color


void setup() {
  Serial.begin(9600);
  Wire.begin();
  plateServo.attach(3);
  plateServo.writeMicroseconds(1500);  // Stop the servo at startup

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
  String detectedColor = DetectColour();  // Get color name

  if (detectedColor != lastColor) {
    MovePlateTo(detectedColor);  // Move the plate if a new color is detected
    lastColor = detectedColor;   // Update last color to avoid repeated movements
  }

  Serial.println("----------------------");
  delay(1000);
}


void GetColors() {
  tcs.getRawData(&Red, &Green, &Blue, &Clear);

  float clearF = (Clear == 0) ? 1 : Clear;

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


String DetectColour() {
  if (normRed > 0.40 && normRed > normGreen && normRed > normBlue) {
    Serial.println("Detected Color: Red");
    return "Red";
  }

  if (normGreen > 0.40 && normGreen > normRed && normGreen > normBlue) {
    Serial.println("Detected Color: Green");
    return "Green";
  }

  if (normBlue > 0.44 && normBlue > normGreen && normBlue > normRed) {
    Serial.println("Detected Color: Blue");
    return "Blue";
  }

  if (normRed > 0.22 && normRed < 0.285 && normGreen > 0.35 && normGreen < 0.375 && normBlue > 0.37 && normBlue < 0.39) {
    Serial.println("Detected Color: White");
    return "White";
  }

  Serial.println("Detected Color: Unknown");
  return "Unknown";
}


void MovePlateTo(String color) {
  if (color == "White") {
    Serial.println("Color is White – no movement needed.");
    return;
  }

  Serial.print("Moving plate for color: ");
  Serial.println(color);

  if (color == "Red" && lastColor == "Unknown") {
    plateServo.writeMicroseconds(1300);  // ccw
    delay(850);
  } else if (color == "Red" && lastColor == "Green") {
    plateServo.writeMicroseconds(1700);  // cw
    delay(950);
  } else if (color == "Red" && lastColor == "Blue") {
    plateServo.writeMicroseconds(1300);  // cw
    delay(1450);
  } else if (color == "Green" && lastColor == "Unknown") {
    plateServo.writeMicroseconds(1300);  // ccw
    delay(1450);
  } else if (color == "Green" && lastColor == "Red") {
    plateServo.writeMicroseconds(1300);  // ccw
    delay(850);
  } else if (color == "Green" && lastColor == "Blue") {
    plateServo.writeMicroseconds(1700);  // cw
    delay(950);
  } else if (color == "Blue" && lastColor == "Unknown") {
    plateServo.writeMicroseconds(1700);  // cw
    delay(950);
  } else if (color == "Blue" && lastColor == "Red") {
    plateServo.writeMicroseconds(1300);  // cw
    delay(1450);
  } else if (color == "Blue" && lastColor == "Green") {
    plateServo.writeMicroseconds(1300);  // ccw
    delay(850);
  } else if (color == "Unknown" && lastColor == "Red") {
    plateServo.writeMicroseconds(1700);  // cw
    delay(950);
  } else if (color == "Unknown" && lastColor == "Green") {
    plateServo.writeMicroseconds(1300);  // cw
    delay(1450);
  } else if (color == "Unknown" && lastColor == "Blue") {
    plateServo.writeMicroseconds(1300);  // ccw
    delay(850);
  }

  plateServo.writeMicroseconds(1500);  // Stop movement
}