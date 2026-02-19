#include <Servo.h>

// Defining color sensor pins
#define S0 8
#define S1 9
#define S2 10
#define S3 11
#define sensorOut 12

// Defining Servo
Servo myServo;
Servo secondServo;

#define SERVO_PIN 6         // Servo for color sorting
#define SECOND_SERVO_PIN 7  // Second servo for rotation

// Variables for final color values
int Red = 0, Green = 0, Blue = 0;

void setup() {
  // Setting up color sensor pins
  pinMode(S0, OUTPUT);
  pinMode(S1, OUTPUT);
  pinMode(S2, OUTPUT);
  pinMode(S3, OUTPUT);
  pinMode(sensorOut, INPUT);

  // Set Pulse Width scaling to 100% for accuracy
  digitalWrite(S0, HIGH);
  digitalWrite(S1, HIGH);

  // Attach servos
  myServo.attach(SERVO_PIN);
  secondServo.attach(SECOND_SERVO_PIN);

  // Set initial positions for both servos
  myServo.write(90);     // Neutral position
  secondServo.write(0);  // Start position

  Serial.begin(9600);
}

void loop() {
  Serial.println("Place LEGO in front of the sensor...");
  delay(2000);

  GetColors();
  IdentifyColor();
  moveSecondServo();

  Serial.println("----------------------");
  delay(3000);
}

void GetColors() {
  digitalWrite(S2, LOW);
  digitalWrite(S3, LOW);
  Red = pulseIn(sensorOut, digitalRead(sensorOut) == HIGH ? LOW : HIGH);
  delay(20);

  digitalWrite(S3, HIGH);
  Blue = pulseIn(sensorOut, digitalRead(sensorOut) == HIGH ? LOW : HIGH);
  delay(20);

  digitalWrite(S2, HIGH);
  Green = pulseIn(sensorOut, digitalRead(sensorOut) == HIGH ? LOW : HIGH);
  delay(20);

  Serial.print("Red: ");
  Serial.print(Red);
  Serial.print(" | Blue: ");
  Serial.print(Blue);
  Serial.print(" | Green: ");
  Serial.println(Green);
}

void IdentifyColor() {
  if (Red <= 15 && Green <= 15 && Blue <= 15) {
    Serial.println("Detected Color: White");
    // Could add a loop here to ensure the servo can push the compartments.
    myServo.write(180);  // Move to white compartment

  } else if (Red < Blue && Red <= Green && Red < 23) {
    Serial.println("Detected Color: Red");
    // Could add a loop here to ensure the servo can push the compartments.
    myServo.write(20);

  } else if (Blue < Green && Blue < Red && Blue < 20) {
    Serial.println("Detected Color: Blue");
    // Could add a loop here to ensure the servo can push the compartments.
    myServo.write(100);

  } else if (Green < Red && Green - Blue <= 8) {
    Serial.println("Detected Color: Green");
    // Could add a loop here to ensure the servo can push the compartments. 
    myServo.write(60);

  } else {
    Serial.println("Detected Color: Unknown");
    // Could add a loop here to ensure the servo can push the compartments. 
    myServo.write(140);
  }
}

void moveSecondServo() {
  secondServo.write(180);
  delay(4000);
  secondServo.write(0);
  delay(4000);
}