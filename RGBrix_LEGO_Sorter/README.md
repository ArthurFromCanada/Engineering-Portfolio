# RGBrix: Automated LEGO Color Sorting System

## Overview

RGBrix is an automated system designed to sort LEGO bricks by color using sensor-based detection and electromechanical actuation. The system integrates optical sensing, conveyor-based transport, and controlled distribution to categorize pieces efficiently.

This project was developed as part of a team-based engineering design course, with a focus on embedded systems, mechatronics, and system integration.

---

## Key Features

* Real-time color detection using optical sensors
* Automated sorting via conveyor and rotary distribution system
* Integrated actuation using servos and stepper motors
* Modular design for scalability and rapid iteration
* Closed-loop control between sensing and actuation

---

## System Architecture

![System Architecture](system/system_overview_preview.png)

The system operates as a pipeline:

1. **Input:** LEGO pieces enter via carousel
2. **Transport:** Conveyor moves pieces through system
3. **Detection:** Color sensor identifies piece color
4. **Sorting:** Actuation system directs pieces into correct bins

---

## Electronics & Control

The system integrates:

* Microcontroller-based control using the Arduino Uno platform
* Color sensing module with calibrated RGB thresholds
* Servo motors for gating and directional control
* Stepper motor for carousel-based timing and piece separation
* Coordinated timing between sensing and actuation

Control challenges included:

* Sensor calibration under varying lighting conditions
* Synchronization between conveyor motion and sorting mechanism
* Preventing misclassification due to motion blur or inconsistent positioning

---

## Software Structure

The final system code is organized as:

* `src/sensor_main.ino`
  Handles sensor and collection logic:

  * Color detection and classification
  * Sensor calibration logic
  * Actuation control of servo for the sorting plate

* `/src/conveyor_carousel_main.ino`
  Development iterations and subsystem tests:

  * Actuation control of the conveyor belt servos + stepper coordination
  * Timing and sequencing of sorting pipeline

---

## Demonstration

Demo footage available in `/media`:

* End-to-end sorting operation
* Conveyor and actuation testing
* Multi-color sorting demonstration

---

## Mechanical Design

The system consists of several modular subsystems:

* Conveyor belt transport system
* Sensor mounting and alignment structure
* Rotary sorting carousel
* Collection bins

CAD files are provided in:

* `/cad/renders` → visual models
* `/cad/manufacturing_files` → `.stl`, `.step` files

---

## Engineering Challenges

* **Sensor accuracy:** Calibrating RGB thresholds for reliable classification
* **Timing coordination:** Ensuring correct actuation timing relative to piece position
* **Mechanical alignment:** Maintaining consistent sensor readings with moving parts
* **System reliability:** Reducing jams and mis-sorts under continuous operation

---

## Results

* Successful automated sorting of LEGO pieces by color at 80% accuracy levels
* Stable integration of sensing, transport, and actuation subsystems of 3.4s/piece
* Repeatable sorting performance under controlled conditions with &lt; 5% jamming rate

---

## My Contributions

I was the **primary contributor for embedded systems and electronics design**, with responsibilities including:

* **Software & Control Systems (50–100%)**

  * Developed final system firmware (`main.ino`)
  * Implemented color detection and classification logic
  * Designed timing and control for coordinated actuation

* **Electrical Integration (50–100%)**

  * Integrated sensors, servos, and stepper motor systems
  * Designed wiring and control interfaces
  * Debugged hardware–software interaction issues

* **Mechanical (CAD) (~10%)**

  * Designed key functional components:

    * Collector plate
    * Structural connectors


This project was completed as part of a team. Other members contributed primarily to mechanical design, CAD modeling, and fabrication.

---

## Team

Developed as part of a collaborative engineering design team.

* Embedded systems and electronics: primary responsibility (my role)
* Mechanical design and CAD: team contribution
* Fabrication and assembly: shared

---

## How to Run

1. Upload `sensor_main.ino` to the sensor microcontroller
2. Upload `conveyor_carousel_main.ino` to the conveyor belt + carousel microcontroller
3. Power the system (motors + control board)
4. Calibrate the color sensor if needed
5. Feed LEGO pieces into the input hopper
6. Observe automated sorting into designated bins

---

## Repository Structure

```id="rgbrixstruct"
/src            → final code + archived development files  
/docs           → system diagrams and documentation  
/cad            → CAD renders and manufacturing files  
/media          → demo videos and images  
```

---

## License

This project is shared for educational and portfolio purposes.
