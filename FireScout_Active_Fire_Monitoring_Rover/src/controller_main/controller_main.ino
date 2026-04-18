/**
 * controller_main.ino — Rover controller firmware
 * Author: Ben Lian
 *
 * Responsibilities:
 *   - Read five debounce-free push-buttons (forward/backward/left/right + pump toggle)
 *   - Send motion and pump commands to the rover over an nRF24L01 RF link
 *   - Receive and decode status packets from the rover
 *   - Host a Wi-Fi access point (via WiFiNINA) and serve a live dashboard page
 *   - Stream sensor readings to the Serial Plotter for live graphing
 */

#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>
#include <WiFiNINA.h>
#include <stdint.h>

// RF Radio
// CE = pin 7, CSN = pin 8
RF24 radio(7, 8);

// Pipe addresses must match those used by the rover
const byte COMMAND_ADDR[6] = "CMD01";  // Controller writes commands here
const byte STATUS_ADDR[6]  = "STS01";  // Controller listens for status here

// Wifi access point credentials
char ssid[] = "RP2040_RoverCtrl";
char pass[] = "12345678";

// HTTP server on port 80
WiFiServer server(80);

// Button pin assignments
// All buttons use INPUT_PULLUP — pressed = LOW, released = HIGH
const int BTN_FORWARD  = 2;
const int BTN_BACKWARD = 3;
const int BTN_LEFT     = 4;
const int BTN_RIGHT    = 5;
const int BTN_PUMP     = 6;

// motion command setup
enum MotionCommand : uint8_t {
  CMD_STOP     = 0,
  CMD_FORWARD  = 1,
  CMD_BACKWARD = 2,
  CMD_LEFT     = 3,
  CMD_RIGHT    = 4
};

// RF packet structure
// Packed to eliminate any alignment padding so both ends agree on byte layout.

// Command packet sent by the controller to the rover
struct __attribute__((packed)) CommandPacket {
  uint8_t marker;    // Magic byte 0x18 (24) — validates the packet on the rover
  uint8_t command;   // MotionCommand value
  uint8_t pumpOn;    // 1 = pump on, 0 = pump off
};

// Status packet received from the rover (includes sendTime_ms not present on rover side)
struct __attribute__((packed)) StatusPacket {
  uint8_t  marker;               // Magic byte 0x2A (42) — validates the packet
  uint8_t  motorOn;              // 1 if the rover's motors are active
  uint8_t  pumpOn;               // 1 if the rover's pump is running
  int16_t  temperature_cX100;    // Temperature in °C × 100
  uint16_t humidity_pctX100;     // Relative humidity % × 100
  uint32_t gasResistance_ohms;   // BME680 gas resistance in ohms
  uint16_t pulsesPerSec;         // Raw anemometer pulse count over the last second
  uint16_t rpmX10;               // Anemometer RPM × 10
  uint16_t windSpeed_mpsX100;    // Wind speed in m/s × 100
  uint32_t sendTime_ms;          // (reserved / unused by rover — kept for struct alignment)
};

// Runtime state to be displayed
uint8_t currentCommand = CMD_STOP;   // Last motion command sent to the rover
bool    pumpEnabled    = false;      // Current pump state tracked by the controller

// Latest decoded status received from the rover
StatusPacket latestStatus  = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
bool         statusValid   = false;  // True once at least one valid packet has arrived
unsigned long lastStatusTime = 0;    // millis() timestamp of the last valid packet
float         latestRateHz  = 0.0f; // Estimated status packet receive rate

// Button detection (edges)
// Tracks the previous reading for each button so we can detect transitions.
bool lastForwardState  = HIGH;
bool lastBackwardState = HIGH;
bool lastLeftState     = HIGH;
bool lastRightState    = HIGH;
bool lastPumpState     = HIGH;

// Command names for better readability
const char* commandToText(uint8_t cmd) {
  switch (cmd) {
    case CMD_FORWARD:  return "FORWARD";
    case CMD_BACKWARD: return "BACKWARD";
    case CMD_LEFT:     return "LEFT";
    case CMD_RIGHT:    return "RIGHT";
    default:           return "STOP";
  }
}

// Decoder functions for sensor values
// Convert the fixed-point integers in StatusPacket back to human-readable floats.

float    decodedTemperature() { return latestStatus.temperature_cX100 / 100.0f; }
float    decodedHumidity()    { return latestStatus.humidity_pctX100 / 100.0f;  }
uint32_t decodedGas()         { return latestStatus.gasResistance_ohms;         }
float    decodedRPM()         { return latestStatus.rpmX10 / 10.0f;             }
float    decodedWindSpeed()   { return latestStatus.windSpeed_mpsX100 / 100.0f; }

const char* onOffText(bool v) { return v ? "ON" : "OFF"; }

// serial console checks
void printWiFiInfo() {
  Serial.println();
  Serial.println("======================================");
  Serial.println("WiFi AP READY");
  Serial.print("SSID: ");     Serial.println(ssid);
  Serial.print("Password: "); Serial.println(pass);
  Serial.print("Open browser at: http://");
  Serial.println(WiFi.localIP());
  Serial.println("======================================");
  Serial.println();
}

// Send command packet to rover (RF)
// Briefly switches to TX mode, writes the packet, then returns to RX mode.
void sendCommandPacket(uint8_t cmd, bool pumpOn) {
  CommandPacket packet;
  packet.marker  = 24;
  packet.command = cmd;
  packet.pumpOn  = pumpOn ? 1 : 0;

  radio.stopListening();
  radio.openWritingPipe(COMMAND_ADDR);
  bool ok = radio.write(&packet, sizeof(packet));
  radio.openReadingPipe(0, STATUS_ADDR);
  radio.startListening();

  // Keep local state in sync with what was sent
  currentCommand = cmd;
  pumpEnabled    = pumpOn;

  Serial.print("Sent command: "); Serial.print(commandToText(cmd));
  Serial.print(" | pump=");       Serial.print(onOffText(pumpOn));
  Serial.print(" | ok=");         Serial.println(ok ? "YES" : "NO");
}

// Button detection for driving the rover
// Sends the motion command on press (HIGH→LOW) and CMD_STOP on release (LOW→HIGH).
// This lets the rover move only while the button is held.
void handleDriveButtonEdge(int pin, bool &lastState, uint8_t pressCommand) {
  bool reading = digitalRead(pin);

  if (lastState == HIGH && reading == LOW) {
    // Button just pressed — start moving
    sendCommandPacket(pressCommand, pumpEnabled);
  }
  if (lastState == LOW && reading == HIGH) {
    // Button just released — stop
    sendCommandPacket(CMD_STOP, pumpEnabled);
  }

  lastState = reading;
}

// Button detection for running the pump
// Flips the pump state each time the button is pressed (momentary toggle).
void handlePumpToggleButton() {
  bool reading = digitalRead(BTN_PUMP);

  if (lastPumpState == HIGH && reading == LOW) {
    pumpEnabled = !pumpEnabled;
    sendCommandPacket(currentCommand, pumpEnabled);
  }

  lastPumpState = reading;
}

// Poll all buttons on every loop iteration
void pollButtons() {
  handleDriveButtonEdge(BTN_FORWARD,  lastForwardState,  CMD_FORWARD);
  handleDriveButtonEdge(BTN_BACKWARD, lastBackwardState, CMD_BACKWARD);
  handleDriveButtonEdge(BTN_LEFT,     lastLeftState,     CMD_LEFT);
  handleDriveButtonEdge(BTN_RIGHT,    lastRightState,    CMD_RIGHT);
  handlePumpToggleButton();
}

// Serial plotter output to visualize stabilizing values
// Prints space-separated values that Arduino Serial Plotter can graph live.
// Column order: temperature, humidity, gasResistance, windSpeed, rateHz
void printPlotterData(float rateHz) {
  Serial.print(decodedTemperature(), 2); Serial.print(" ");
  Serial.print(decodedHumidity(),    2); Serial.print(" ");
  Serial.print(decodedGas());            Serial.print(" ");
  Serial.print(decodedWindSpeed(),   2); Serial.print(" ");
  Serial.println(rateHz, 2);
}

// Receive and decode status packets
// Reads all available packets, keeps only the latest, and estimates the
// packet receive rate by measuring the inter-arrival interval.
void readStatusIfAvailable() {
  static bool headerPrinted = false;
  static unsigned long prevTime = 0;

  while (radio.available()) {
    StatusPacket incoming;
    radio.read(&incoming, sizeof(incoming));

    // Validate magic marker before accepting the packet
    if (incoming.marker == 42) {
      unsigned long currentTime = millis();
      unsigned long interval    = currentTime - prevTime;
      prevTime = currentTime;

      // Estimate receive rate; avoid division-by-zero on the first packet
      latestRateHz = (interval > 0) ? (1000.0f / interval) : 0.0f;

      latestStatus  = incoming;
      statusValid   = true;
      lastStatusTime = currentTime;

      // Print column headers once, then stream data for the Serial Plotter
      if (!headerPrinted) {
        Serial.println("Temp Humidity Gas WindSpeed Rate");
        headerPrinted = true;
      }
      printPlotterData(latestRateHz);
    }
  }
}

// JSON data
// Responds to GET /data with a JSON object containing all current rover telemetry.
// Polled by the dashboard page every 500 ms via fetch().
void sendJson(WiFiClient& client) {
  client.println("HTTP/1.1 200 OK");
  client.println("Content-Type: application/json");
  client.println("Connection: close");
  client.println("Cache-Control: no-store");  // Prevent stale readings in browser cache
  client.println();

  client.print("{");
  client.print("\"controllerCommand\":\""); client.print(commandToText(currentCommand)); client.print("\",");
  client.print("\"motorOn\":\"");           client.print(latestStatus.motorOn ? "ON" : "OFF");      client.print("\",");
  client.print("\"pumpOn\":\"");            client.print(latestStatus.pumpOn  ? "ON" : "OFF");      client.print("\",");
  client.print("\"temperature\":");         client.print(decodedTemperature(), 2);   client.print(",");
  client.print("\"humidity\":");            client.print(decodedHumidity(),    2);   client.print(",");
  client.print("\"gasResistance\":");       client.print(decodedGas());              client.print(",");
  client.print("\"pulsesPerSec\":");        client.print(latestStatus.pulsesPerSec); client.print(",");
  client.print("\"rpm\":");                 client.print(decodedRPM(),         1);   client.print(",");
  client.print("\"windSpeed\":");           client.print(decodedWindSpeed(),   2);   client.print(",");
  client.print("\"rateHz\":");              client.print(latestRateHz,         2);   client.print(",");

  // Age of the last status packet; useful for detecting stale data in the UI
  client.print("\"statusAgeMs\":");
  client.print(statusValid ? (millis() - lastStatusTime) : 0);
  client.println("}");
}

// Simplistic HTML page dashboard
// Served on GET /. The page auto-refreshes itself via a 500 ms setInterval
// that fetches /data and updates the DOM — no page reload needed.
void sendPage(WiFiClient& client) {
  client.println("HTTP/1.1 200 OK");
  client.println("Content-Type: text/html");
  client.println("Connection: close");
  client.println();

  client.println(R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Rover Dashboard</title>
  <style>
    body { font-family: Arial, sans-serif; margin: 24px; background: #f4f4f4; color: #222; }
    .card { background: white; padding: 20px; border-radius: 12px; max-width: 760px; box-shadow: 0 4px 16px rgba(0,0,0,0.08); }
    .label { color: #666; margin-top: 12px; }
    .value { font-size: 1.2rem; font-weight: bold; margin-top: 4px; }
  </style>
</head>
<body>
  <div class="card">
    <h1>Rover Dashboard</h1>
    <div class="label">Controller command</div>
    <div class="value" id="controllerCommand">--</div>

    <div class="label">Motor</div>
    <div class="value" id="motorOn">--</div>

    <div class="label">Pump</div>
    <div class="value" id="pumpOn">--</div>

    <div class="label">Temperature</div>
    <div class="value" id="temperature">--</div>

    <div class="label">Humidity</div>
    <div class="value" id="humidity">--</div>

    <div class="label">Gas resistance</div>
    <div class="value" id="gasResistance">--</div>

    <div class="label">Pulses/sec</div>
    <div class="value" id="pulsesPerSec">--</div>

    <div class="label">RPM</div>
    <div class="value" id="rpm">--</div>

    <div class="label">Wind speed</div>
    <div class="value" id="windSpeed">--</div>

    <div class="label">Transmission rate</div>
    <div class="value" id="rateHz">--</div>

    <div class="label">Status age</div>
    <div class="value" id="statusAgeMs">--</div>
  </div>

  <script>
    // Fetch the latest telemetry from /data and update every displayed field
    async function refreshData() {
      try {
        const r = await fetch('/data');
        const d = await r.json();
        document.getElementById('controllerCommand').textContent = d.controllerCommand;
        document.getElementById('motorOn').textContent           = d.motorOn;
        document.getElementById('pumpOn').textContent            = d.pumpOn;
        document.getElementById('temperature').textContent       = d.temperature   + " °C";
        document.getElementById('humidity').textContent          = d.humidity      + " %";
        document.getElementById('gasResistance').textContent     = d.gasResistance + " ohms";
        document.getElementById('pulsesPerSec').textContent      = d.pulsesPerSec;
        document.getElementById('rpm').textContent               = d.rpm;
        document.getElementById('windSpeed').textContent         = d.windSpeed     + " m/s";
        document.getElementById('rateHz').textContent            = d.rateHz        + " Hz";
        document.getElementById('statusAgeMs').textContent       = d.statusAgeMs   + " ms";
      } catch (e) {}  // Silently ignore fetch errors (rover may be momentarily unreachable)
    }
    refreshData();
    setInterval(refreshData, 500);  // Poll at 2 Hz
  </script>
</body>
</html>
)rawliteral");
}

// Request dispatcher (HTTP)
// Reads the request line from an incoming connection and routes to the
// appropriate handler. Times out after 1 s to avoid blocking the main loop.
void handleClient() {
  WiFiClient client = server.available();
  if (!client) return;

  String requestLine  = "";
  String currentLine  = "";
  bool   gotRequestLine = false;
  unsigned long start = millis();

  while (client.connected() && millis() - start < 1000) {
    while (client.available()) {
      char c = client.read();

      // Capture only the first line of the HTTP request (e.g. "GET /data HTTP/1.1")
      if (!gotRequestLine) {
        if (c == '\n') gotRequestLine = true;
        else if (c != '\r') requestLine += c;
      }

      // A blank line signals the end of HTTP request headers
      if (c == '\n') {
        if (currentLine.length() == 0) {
          // Route: /data → JSON, anything else → HTML dashboard
          if (requestLine.startsWith("GET /data")) sendJson(client);
          else                                      sendPage(client);
          delay(1);
          client.stop();
          return;
        } else {
          currentLine = "";
        }
      } else if (c != '\r') {
        currentLine += c;
      }
    }
  }

  client.stop();
}

// Setup function ran once
void setup() {
  Serial.begin(9600);
  delay(2000);  // Wait for serial monitor before printing

  // Configure button pins with internal pull-ups
  pinMode(BTN_FORWARD,  INPUT_PULLUP);
  pinMode(BTN_BACKWARD, INPUT_PULLUP);
  pinMode(BTN_LEFT,     INPUT_PULLUP);
  pinMode(BTN_RIGHT,    INPUT_PULLUP);
  pinMode(BTN_PUMP,     INPUT_PULLUP);

  // Initialise the nRF24L01 radio
  if (!radio.begin()) {
    Serial.println("Radio not responding!");
    while (1);  // Halt; radio is required for operation
  }
  radio.setPALevel(RF24_PA_LOW);
  radio.setDataRate(RF24_250KBPS);
  radio.openReadingPipe(0, STATUS_ADDR);  // Listen for rover status on startup
  radio.startListening();

  // Initialise WiFiNINA module
  if (WiFi.status() == WL_NO_MODULE) {
    Serial.println("WiFi module not detected!");
    while (1);
  }

  // Start access point — devices connect to ssid/pass to reach the dashboard
  if (WiFi.beginAP(ssid, pass) != WL_AP_LISTENING) {
    Serial.println("Failed to create access point");
    while (1);
  }

  delay(1000);   // Give the AP time to initialise before accepting clients
  server.begin();
  printWiFiInfo();

  // Send an initial STOP command so the rover starts in a safe known state
  sendCommandPacket(CMD_STOP, false);
}

// clean main loop
void loop() {
  pollButtons();           // 1. Handle physical button presses and send RF commands
  readStatusIfAvailable(); // 2. Decode any incoming status packets from the rover
  handleClient();          // 3. Serve HTTP dashboard requests from connected browsers
}
