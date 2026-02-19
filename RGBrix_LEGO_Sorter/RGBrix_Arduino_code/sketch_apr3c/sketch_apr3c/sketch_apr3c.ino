#include <Wire.h>
#include <Adafruit_TCS34725.h>

// Create an instance of the sensor
Adafruit_TCS34725 sensor;

void setup() {
  // Start serial communication
  Serial.begin(9600);

  // Start I2C communication
  Wire.begin();

  // Initialize the sensor
  if (sensor.begin()) {
    Serial.println("TCS34725 sensor found!");
  } else {
    Serial.println("No TCS34725 sensor detected.");
    while (1); // Halt further execution if sensor is not found
  }
}

void loop() {
  // Sensor is connected, print the color data (you can expand this)
  uint16_t r, g, b, c;
  sensor.getRawData(&r, &g, &b, &c);
  Serial.print("Red: "); Serial.print(r);
  Serial.print(" Green: "); Serial.print(g);
  Serial.print(" Blue: "); Serial.print(b);
  Serial.print(" Clear: "); Serial.println(c);

  delay(1000); // Wait 1 second between readings
}