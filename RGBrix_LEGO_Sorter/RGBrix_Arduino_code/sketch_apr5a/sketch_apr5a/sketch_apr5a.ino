#include <Servo.h>
Servo servo1;
Servo servo2;


const int buttonPin = 7;     // Pin for the button
int buttonState = HIGH;      // Current button state
int lastButtonState = HIGH;  // Previous button state


bool isMoving = true;  // Track whether we are in "moving" mode (type 1) or "stopped" mode (type 2)


void setup() {
  servo2.attach(2);  // Attach servo2 to pin 2
  servo1.attach(3);
  pinMode(buttonPin, INPUT_PULLUP);  // Set the button pin as input with internal pull-up resistor
  Serial.begin(9600);                // Start serial communication at 9600 baud
  Serial.println("Setup complete");
}


void loop() {
  int reading = digitalRead(buttonPin);  // Read the button state


  // Check for a change in button state (no debounce, immediate response)
  if (reading != lastButtonState) {
    lastButtonState = reading;


    // If the button is pressed (LOW because of INPUT_PULLUP)
    if (reading == LOW) {
      // Toggle the movement mode
      isMoving = !isMoving;
      if (isMoving) {
        Serial.println("Movement Mode: Type 1 (Moving)");
      } else {
        Serial.println("Movement Mode: Type 2 (Stopped)");
      }
    }
  }


  // Handle movement based on the current mode
  if (isMoving) {
    // Type 1: Move servos to 1552, hold for 500ms, then to 1500 for 500ms
    Serial.println("Moving servos to 1552");
    servo2.writeMicroseconds(1552);
    servo1.writeMicroseconds(1552);
    delay(500);


    Serial.println("Moving servos to 1500");
    servo2.writeMicroseconds(1500);
    servo1.writeMicroseconds(1500);


    delay(500);
  } else {
    // Type 2: Keep servos at 1500 (stopped)
    Serial.println("Servos stopped at 1500");
    servo2.writeMicroseconds(1500);
    servo1.writeMicroseconds(1500);
  }

  Serial.print("Button State: ");
  Serial.println(reading);
}