# L298N Motor Driver & H-Bridge Documentation

## Overview
The **L298N** is a dual H-Bridge motor driver module used to control the speed and direction of two DC motors independently via PWM and digital logic signals from the **ESP32**.

## Power & Safety Guidelines
- **Common Ground:** Always connect the battery negative (`-`), L298N `GND`, and ESP32 `GND` together to establish a shared electrical reference.
- **Logic Voltage Limit:** Do not apply any voltage higher than **3.3V** to the ESP32 GPIO pins.
- **5V Jumper:** Keep the onboard 5V regulator jumper **ON** when supplying 12V or less (for example, two 18650 Li-ion cells in series = 7.4V–8.4V). Remove the jumper if the motor supply exceeds 12V.

## Pinout & Wiring Configuration

| L298N Pin | Connected To | Signal / Power Type | Function |
| :--- | :--- | :--- | :--- |
| **12V / VMS** | Battery Positive (7.4V–12V) | Power Input | Supplies main operating power to the DC motors |
| **GND** | Battery Negative (-) + ESP32 GND | Common Ground | Establishes a shared ground reference across battery, L298N, and ESP32 |
| **5V** | ESP32 `VIN` (or Unconnected if USB powered) | 5V Regulator Output | Internal logic supply (remove jumper if battery voltage exceeds 12V) |
| **ENA** | ESP32 PWM Pin (e.g., `GPIO 14`) | PWM Signal | Controls speed of Motor A (Left Motor) |
| **IN1** | ESP32 Digital Pin (e.g., `GPIO 27`) | Digital Logic (HIGH/LOW) | Direction control input 1 for Motor A |
| **IN2** | ESP32 Digital Pin (e.g., `GPIO 26`) | Digital Logic (HIGH/LOW) | Direction control input 2 for Motor A |
| **IN3** | ESP32 Digital Pin (e.g., `GPIO 25`) | Digital Logic (HIGH/LOW) | Direction control input 1 for Motor B |
| **IN4** | ESP32 Digital Pin (e.g., `GPIO 33`) | Digital Logic (HIGH/LOW) | Direction control input 2 for Motor B |
| **ENB** | ESP32 PWM Pin (e.g., `GPIO 32`) | PWM Signal | Controls speed of Motor B (Right Motor) |
| **OUT1 & OUT2** | Motor A Leads | Motor Power Output | Bidirectional power output for Motor A |
| **OUT3 & OUT4** | Motor B Leads | Motor Power Output | Bidirectional power output for Motor B |

## Direction Control Logic (Truth Table)

| IN1 / IN3 | IN2 / IN4 | Motor Behavior |
| :---: | :---: | :--- |
| `LOW` | `LOW` | Stop (Coast) |
| `HIGH` | `LOW` | Forward |
| `LOW` | `HIGH` | Backward |
| `HIGH` | `HIGH` | Brake (Fast Stop) |
