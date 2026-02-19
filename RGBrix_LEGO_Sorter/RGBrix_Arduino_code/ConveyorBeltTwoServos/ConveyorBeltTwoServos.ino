#include <Servo.h>

Servo servo1;
Servo servo2;

void setup() {
    servo1.attach(12);  // Connect servo signal wire to pin 9
    servo2.attach(7);
}

void loop() {

    servo1.write(100);  // Move forward at a slower speed (adjust this value)
    servo2.write(100);

}