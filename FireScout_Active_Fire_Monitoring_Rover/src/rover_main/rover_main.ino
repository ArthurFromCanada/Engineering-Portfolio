/**
 * rover_main.ino — Rover firmware
 * Author: Arthur Chen
 *
 * Responsibilities:
 *   - Receive motion/pump commands over nRF24L01 RF link
 *   - Drive two L298N motor drivers (differential steering)
 *   - Control a water pump via relay
 *   - Read environmental data from a BME680 sensor (temp, humidity, gas)
 *   - Measure wind speed with a hall-effect anemometer
 *   - Transmit a packed status packet back to the controller at 2 Hz
 */

#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include "Adafruit_BME680.h"
#include <stdint.h>

// Motor Driver Pin Assignments
// L298N module A drives the left-side motors
#define A_IN1 22
#define A_IN2 23
#define A_IN3 24
#define A_IN4 25

// L298N module B drives the right-side motors
#define B_IN1 26
#define B_IN2 27
#define B_IN3 28
#define B_IN4 29

// Relay Module pin for pump control
const int relayPin = 9;   // HIGH = pump on, LOW = pump off

// Cup Anemometer globals (hall-effect sensor pulse counting) 
volatile uint16_t pulseCount = 0;   // Incremented in ISR on each magnet pass
const uint8_t hallPin = 2;          // Must be an interrupt-capable pin
const uint8_t numMagnets = 2;       // Number of magnets on the anemometer rotor

// Calibration factor: one full rotation per second equals 2.5 m/s wind speed
const float WIND_MPS_PER_RPS = 2.5f;

// RF24 Radio for rover-controller communication
// CE = pin 7, CSN = pin 8
RF24 radio(7, 8);

// Pipe addresses must match those used by the controller
const byte COMMAND_ADDR[6] = "CMD01";  // Rover listens here for commands
const byte STATUS_ADDR[6]  = "STS01";  // Rover writes status packets here

// BME680 environmental sensor instatiation
Adafruit_BME680 bme;

// Motion command setup to fit wavepacket size
enum MotionCommand : uint8_t {
  CMD_STOP     = 0,
  CMD_FORWARD  = 1,
  CMD_BACKWARD = 2,
  CMD_LEFT     = 3,
  CMD_RIGHT    = 4
};

// RF wavepacket structure
// Packed to eliminate any alignment padding so both ends agree on byte layout.

// Command packet sent by the controller to the rover
struct __attribute__((packed)) CommandPacket {
  uint8_t marker;    // Magic byte 0x18 (24) — validates the packet
  uint8_t command;   // MotionCommand value
  uint8_t pumpOn;    // 1 = pump on, 0 = pump off
};

// Status packet sent by the rover back to the controller
struct __attribute__((packed)) StatusPacket {
  uint8_t  marker;               // Magic byte 0x2A (42)
  uint8_t  motorOn;              // 1 if any motion command is active
  uint8_t  pumpOn;               // 1 if pump is running
  int16_t  temperature_cX100;    // Temperature in °C × 100 
  uint16_t humidity_pctX100;     // Relative humidity % × 100 
  uint32_t gasResistance_ohms;   // BME680 gas resistance in ohms
  uint16_t pulsesPerSec;         // Raw hall-sensor pulse count over the last second
  uint16_t rpmX10;               // Anemometer RPM × 10 
  uint16_t windSpeed_mpsX100;    // Wind speed in m/s × 100 
};

// Runtime state globals
uint8_t currentCommand = CMD_STOP;
bool    pumpOn         = false;

// Timing variables to calibrate frequency
unsigned long lastStatusSend      = 0;
unsigned long lastSensorRead      = 0;
unsigned long lastAnemometerTime  = 0;

// How often each subsystem runs (milliseconds)
const unsigned long statusIntervalMs     = 500;   // Status TX: 2 Hz
const unsigned long sensorIntervalMs     = 2000;  // BME680 read: 0.5 Hz
const unsigned long anemometerIntervalMs = 1000;  // Wind speed: 1 Hz

// Updated sensor values
float    latestTemperature = 0.0f;
float    latestHumidity    = 0.0f;
float    latestGas         = 0.0f;

uint16_t latestPulsesPerSec = 0;
float    latestRPM          = 0.0f;
float    latestWindSpeed    = 0.0f;

// Readable commands
const char* commandToText(uint8_t cmd) {
  switch (cmd) {
    case CMD_FORWARD:  return "FORWARD";
    case CMD_BACKWARD: return "BACKWARD";
    case CMD_LEFT:     return "LEFT";
    case CMD_RIGHT:    return "RIGHT";
    default:           return "STOP";
  }
}

// Helper function to count hall-sensor pulses 
// Called on every CHANGE of the hall pin. Counts the HIGH→LOW edge only so
// each magnet pass is counted exactly once.
void countPulse() {
  static bool lastState = HIGH;
  bool currentState = digitalRead(hallPin);

  if (lastState == HIGH && currentState == LOW) {
    pulseCount++;
  }

  lastState = currentState;
}

// L298N driver A helpers 
// Driver A is used for the left-side motors.

void driverA_CW() {
  digitalWrite(A_IN1, HIGH); digitalWrite(A_IN2, LOW);
  digitalWrite(A_IN3, HIGH); digitalWrite(A_IN4, LOW);
}

void driverA_CCW() {
  digitalWrite(A_IN1, LOW); digitalWrite(A_IN2, HIGH);
  digitalWrite(A_IN3, LOW); digitalWrite(A_IN4, HIGH);
}

void driverA_Stop() {
  digitalWrite(A_IN1, LOW); digitalWrite(A_IN2, LOW);
  digitalWrite(A_IN3, LOW); digitalWrite(A_IN4, LOW);
}

// L298N driver B helpers 
// Driver B is used for the right-side motors.

void driverB_CW() {
  digitalWrite(B_IN1, HIGH); digitalWrite(B_IN2, LOW);
  digitalWrite(B_IN3, HIGH); digitalWrite(B_IN4, LOW);
}

void driverB_CCW() {
  digitalWrite(B_IN1, LOW); digitalWrite(B_IN2, HIGH);
  digitalWrite(B_IN3, LOW); digitalWrite(B_IN4, HIGH);
}

void driverB_Stop() {
  digitalWrite(B_IN1, LOW); digitalWrite(B_IN2, LOW);
  digitalWrite(B_IN3, LOW); digitalWrite(B_IN4, LOW);
}

// Motion + Directional commands
// Differential drive: both drivers CW/CCW for straight motion;
// opposing directions for point turns (aka tank-turning)

void setMotorStop()     { driverA_Stop(); driverB_Stop(); }
void setMotorForward()  { driverA_CW();   driverB_CW();   }
void setMotorBackward() { driverA_CCW();  driverB_CCW();  }
void setMotorLeft()     { driverA_CW();   driverB_CCW();  }  // Left turn: A fwd, B rev
void setMotorRight()    { driverA_CCW();  driverB_CW();   }  // Right turn: A rev, B fwd

// Dispatch a MotionCommand to the appropriate motor function
void applyMotorCommand(uint8_t cmd) {
  switch (cmd) {
    case CMD_FORWARD:  setMotorForward();  break;
    case CMD_BACKWARD: setMotorBackward(); break;
    case CMD_LEFT:     setMotorLeft();     break;
    case CMD_RIGHT:    setMotorRight();    break;
    default:           setMotorStop();     break;
  }
}

// Write the current pump state to the relay pin
void applyPumpState() {
  digitalWrite(relayPin, pumpOn ? HIGH : LOW);
}

// Sensor functions to update values

// Trigger a BME680 reading and store the latest values
void updateSensorData() {
  if (!bme.performReading()) {
    Serial.println("BME680 read failed");
    return;
  }
  latestTemperature = bme.temperature;       // °C
  latestHumidity    = bme.humidity;          // %RH
  latestGas         = bme.gas_resistance;    // ohms
}

// Sample the pulse counter once per second and derive RPM and wind speed
void updateAnemometer() {
  if (millis() - lastAnemometerTime >= anemometerIntervalMs) {
    // Atomically snapshot and reset the ISR pulse counter
    noInterrupts();
    uint16_t count = pulseCount;
    pulseCount = 0;
    interrupts();

    latestPulsesPerSec = count;

    // Each full rotation produces numMagnets pulses
    float rotationsPerSecond = (float)count / numMagnets;
    latestRPM       = rotationsPerSecond * 60.0f;
    latestWindSpeed = rotationsPerSecond * WIND_MPS_PER_RPS;

    Serial.println("------ ANEMOMETER ------");
    Serial.print("Pulses/sec: ");    Serial.println(latestPulsesPerSec);
    Serial.print("Rotations/sec: "); Serial.println(rotationsPerSecond, 2);
    Serial.print("RPM: ");           Serial.println(latestRPM, 1);
    Serial.print("Wind speed (m/s): "); Serial.println(latestWindSpeed, 2);
    Serial.println("------------------------");

    lastAnemometerTime = millis();
  }
}

// Transmit rover status to controller
// Pack the latest state into a StatusPacket and transmit to the controller.
// Float values are scaled to integers to keep the packet compact and avoid
// floating-point representation issues over the RF link.
void sendStatus() {
  StatusPacket status;
  status.marker   = 42;
  status.motorOn  = (currentCommand != CMD_STOP) ? 1 : 0;
  status.pumpOn   = pumpOn ? 1 : 0;

  // Scale temperature; int16 handles negative values down to −327.68 °C
  status.temperature_cX100 = (int16_t)(latestTemperature * 100.0f);

  // Clamp humidity to [0, 100] before scaling to avoid uint16 overflow
  float hum = latestHumidity;
  if (hum < 0.0f)   hum = 0.0f;
  if (hum > 100.0f) hum = 100.0f;
  status.humidity_pctX100 = (uint16_t)(hum * 100.0f);

  // Clamp gas resistance (always positive; uint32 gives ~4 MΩ headroom)
  float gas = latestGas;
  if (gas < 0.0f) gas = 0.0f;
  status.gasResistance_ohms = (uint32_t)(gas);

  status.pulsesPerSec = latestPulsesPerSec;

  if (latestRPM < 0.0f) latestRPM = 0.0f;
  status.rpmX10 = (uint16_t)(latestRPM * 10.0f);

  if (latestWindSpeed < 0.0f) latestWindSpeed = 0.0f;
  status.windSpeed_mpsX100 = (uint16_t)(latestWindSpeed * 100.0f);

  // Briefly switch to TX mode, send, then return to listening for commands
  radio.stopListening();
  radio.openWritingPipe(STATUS_ADDR);
  radio.write(&status, sizeof(status));
  radio.openReadingPipe(0, COMMAND_ADDR);
  radio.startListening();
}

// Setup 
void setup() {
  Serial.begin(9600);
  delay(1000);  // Allow serial monitor to connect before printing

  // Configure motor driver output pins
  pinMode(A_IN1, OUTPUT); pinMode(A_IN2, OUTPUT);
  pinMode(A_IN3, OUTPUT); pinMode(A_IN4, OUTPUT);
  pinMode(B_IN1, OUTPUT); pinMode(B_IN2, OUTPUT);
  pinMode(B_IN3, OUTPUT); pinMode(B_IN4, OUTPUT);
  setMotorStop();  // Ensure motors are off at startup

  // Configure relay (pump off by default)
  pinMode(relayPin, OUTPUT);
  digitalWrite(relayPin, LOW);

  // Attach rising/falling ISR for the hall-effect sensor on digital pin 2
  pinMode(hallPin, INPUT);
  attachInterrupt(digitalPinToInterrupt(hallPin), countPulse, CHANGE);

  // Initialise I²C and BME680
  Wire.begin();
  if (!bme.begin(0x76)) {
    Serial.println("BME680 NOT FOUND");
    while (1);  // Halt; sensor is required for operation
  }
  bme.setTemperatureOversampling(BME680_OS_8X);
  bme.setHumidityOversampling(BME680_OS_2X);
  bme.setPressureOversampling(BME680_OS_4X);
  bme.setGasHeater(320, 150);  // 320 °C heater for 150 ms

  // Initialise the nRF24L01 radio
  if (!radio.begin()) {
    Serial.println("Radio not responding!");
    while (1);  // Halt; radio is required for operation
  }
  radio.setPALevel(RF24_PA_LOW);      // Low power — rover and controller are close
  radio.setDataRate(RF24_250KBPS);    // Slowest rate for maximum range/reliability
  radio.openReadingPipe(0, COMMAND_ADDR);
  radio.startListening();

  lastAnemometerTime = millis();
  Serial.println("Rover ready");
}

// Loop to keep running
void loop() {
  // 1. Process any incoming command packets
  while (radio.available()) {
    CommandPacket cmd;
    radio.read(&cmd, sizeof(cmd));

    // Validate magic marker before acting on the packet
    if (cmd.marker == 24) {
      currentCommand = cmd.command;
      pumpOn         = (cmd.pumpOn != 0);

      applyMotorCommand(currentCommand);
      applyPumpState();

      Serial.print("Command received: ");
      Serial.print(commandToText(currentCommand));
      Serial.print(" | pump=");
      Serial.println(pumpOn ? "ON" : "OFF");
    }
  }

  // 2. Update anemometer reading (every 1 s)
  updateAnemometer();

  // 3. Update BME680 reading (every 2 s)
  if (millis() - lastSensorRead >= sensorIntervalMs) {
    lastSensorRead = millis();
    updateSensorData();
  }

  // 4. Transmit status to controller (every 500 ms)
  if (millis() - lastStatusSend >= statusIntervalMs) {
    lastStatusSend = millis();
    sendStatus();
  }
}
