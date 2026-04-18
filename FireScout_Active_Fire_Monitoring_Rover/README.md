# FireScout: Active Fire Monitoring Rover

## Overview

FireScout is a mobile robotic system designed to detect and respond to fire-related conditions in real time. The rover integrates environmental sensing, wireless communication, and active response mechanisms to monitor conditions and deploy mitigation (e.g., water delivery).

This project was developed as part of a team-based engineering design course, with a strong focus on embedded systems integration and real-world robotics constraints.

---

## Key Features

* Autonomous environmental monitoring (temperature, airflow, etc.)
* Remote control interface for manual override
* Wireless communication between rover and controller
* Integrated water deployment system
* Modular mechanical and electrical architecture

---

## System Architecture

[System Architecture](system/system_architecture.png)

The system is divided into two primary subsystems:

* **Rover (onboard system):** Sensor acquisition, control logic, actuation
* **Controller (remote system):** User input and command transmission

Communication between subsystems is handled wirelessly, enabling real-time control and monitoring.

---

## Electronics & Control

[Circuit Diagram](electronics/circuit_diagram.png)

The rover integrates:

* Microcontroller-based control (Arduino platform)
* Environmental sensors (e.g., airflow via anemometer, temperature)
* Motor drivers for mobility
* Pump/actuator control for water deployment

Control logic includes:

* Sensor polling and filtering
* State-based decision making
* Actuator control (motors, pump)

---

## Software

The system software is split across two Arduino programs:

* `src/rover_main.ino`
  Handles onboard rover functionality:

  * Sensor integration and calibration
  * Control logic and decision-making
  * Motor and actuator control

* `src/controller_main.ino`
  Handles remote controller functionality:

  * User input processing
  * Command transmission to rover

---

## Demonstration

Demo footage available in `/media`:

* Assembled rover operation
* Indoor mobility testing
* Internal wiring overview

---

## Mechanical Design

The rover was designed with modular components to support rapid iteration and integration.

Custom-designed components include:

* Chassis and motor mounts
* Water reservoir system
* Cup anemometer assembly

CAD renders and manufacturing files are available in `/cad`.

---

## Engineering Challenges

* **Sensor reliability:** Calibrating airflow measurements using a custom anemometer
* **Signal stability:** Ensuring consistent communication between controller and rover
* **Power management:** Supporting motors and pump without voltage instability
* **System integration:** Coordinating sensing, control, and actuation in real time

---

## Results

* Functional wireless control of rover platform at 2 Hz
* Successful integration of environmental sensing and actuation
* Reliable mobility and system response within 60 m outdoors

---

## My Contributions

I was the **primary contributor for embedded systems and electronics design**, with responsibilities including:

* **Software & Control Systems (50–100%)**

  * Developed rover-side Arduino firmware (`rover_main.ino`)
  * Implemented sensor integration and calibration logic
  * Designed control architecture for actuation and system behavior

* **Electrical Design (50–100%)**

  * Designed and implemented circuit architecture
  * Integrated sensors, motor drivers, and power systems
  * Debugged hardware-software interaction issues

* **Mechanical (CAD) (~10%)**

  * Designed key functional components:

    * Cup anemometer base
    * Structural connectors

This project was completed as part of a team. Other members contributed primarily to mechanical design, fabrication, and controller-side implementation.

---

## Team

Developed as part of a collaborative engineering design team.

* Embedded systems and electronics: primary responsibility (my role)
* Mechanical design and fabrication: team contribution
* System integration and testing: shared

---

## How to Run

1. Upload `rover_main.ino` to the rover microcontroller
2. Upload `controller_main.ino` to the controller unit
3. Power both systems
4. Establish wireless connection
5. Operate via controller interface

---

## Repository Structure

```
/src            → Arduino code (rover + controller)
/electronics    → circuit diagrams
/system         → system architecture diagrams
/cad            → CAD renders and manufacturing files
/media          → demo videos and images
/docs           → supporting documentation
```

---

## License

This project is shared for educational and portfolio purposes.
