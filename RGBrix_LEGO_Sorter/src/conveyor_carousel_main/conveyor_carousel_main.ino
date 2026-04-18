/**
 * conveyor_carousel_main.ino — Carousel and servo drive
 * Author: Affie Fan
 *
 * Responsibilities:
 *   - Drive a 28BYJ-48 stepper motor to continuously rotate the carousel
 *   - Oscillate two servos at a fixed interval to agitate or position bricks
 *   - Toggle all motion on/off with a single push-button (momentary, debounce-free)
 */

#include <Servo.h>
#include <Stepper.h>

// Servos setup
// Both servos receive the same pulse width commands and move in unison.
// 1500 µs = neutral/stopped; 1552 µs = slight deflection for agitation.
Servo servo1;
Servo servo2;

// Button setup
const int buttonPin     = 7;
int       buttonState   = HIGH;   // Current debounced state (unused directly, kept for reference)
int       lastButtonState = HIGH; // Previous reading used for edge detection

bool isMoving = true;  // true = carousel running; false = all motion stopped

// Servo timing globals
// Servos are toggled between two pulse widths using millis() so the stepper
// is never blocked by a delay() call.
unsigned long lastServoMoveTime = 0;
const unsigned long servoInterval = 1000;  // Oscillation period in milliseconds
bool servoToggle = false;                  // Alternates the target position on each tick

// Stepper motor constants
// 28BYJ-48 in half-step mode: 2048 steps per full revolution.
// Pins are passed in the order required by the ULN2003 driver board: IN1,IN3,IN2,IN4
const int stepsPerRevolution = 2048;
Stepper myStepper(stepsPerRevolution, 8, 10, 9, 11);

// Setup ran once
void setup() {
  servo2.attach(2);
  servo1.attach(3);

  pinMode(buttonPin, INPUT_PULLUP);  // Button pulls pin LOW when pressed

  myStepper.setSpeed(5);  // 5 RPM — adjust for desired carousel speed

  Serial.begin(9600);
  Serial.println("Setup complete");
}

// main loop continuously run
void loop() {
  // Button detection
  // Detect a HIGH→LOW transition (button press) and toggle the movement mode.
  // No hardware debounce; the loop is fast enough that a single press is
  // typically registered as one edge before the signal settles.
  int reading = digitalRead(buttonPin);
  if (reading != lastButtonState) {
    lastButtonState = reading;
    if (reading == LOW) {  // Falling edge = button just pressed
      isMoving = !isMoving;
      Serial.println(isMoving
        ? "Movement Mode: Type 1 (Moving)"
        : "Movement Mode: Type 2 (Stopped)");
    }
  }

  // if block for motion when active
  if (isMoving) {
    // Advance the stepper by 5 half-steps per loop iteration.
    // Calling .step() with a small value keeps the loop responsive while
    // still producing continuous rotation.
    myStepper.step(5);

    // Toggle servo position on a fixed interval using millis() so that
    // stepper movement is never interrupted by a blocking delay().
    unsigned long currentTime = millis();
    if (currentTime - lastServoMoveTime >= servoInterval) {
      lastServoMoveTime = currentTime;

      if (servoToggle) {
        Serial.println("Moving servos to 1552");
        servo1.writeMicroseconds(1552);  // Slight deflection for agitation
        servo2.writeMicroseconds(1552);
      } else {
        Serial.println("Moving servos to 1500");
        servo1.writeMicroseconds(1500);  // Return to neutral
        servo2.writeMicroseconds(1500);
      }

      servoToggle = !servoToggle;
    }

  // motion when stopped
  } else {
    // Return both servos to neutral. The stepper stops automatically because
    // .step() is simply not called — no brake signal is needed.
    servo1.writeMicroseconds(1500);
    servo2.writeMicroseconds(1500);
  }

  // Debug: print the raw button pin reading every loop iteration
  Serial.print("Button State: ");
  Serial.println(reading);
}
