# 🔴🟢 Automated Conveyor Color Sorting System

An Arduino-based conveyor system that automatically detects an item's color (red or green) with a TCS230/TCS3200-style color sensor, moves it a precise distance using PID-controlled encoder feedback, and sorts it into the correct bin using two servo actuators. Red items are ejected left, green items are ejected right.

## 🎬 Demo

### System in action



https://github.com/user-attachments/assets/2399bda9-b54c-475a-88b7-2e148b3ac0fe



### Mechanical design (SolidWorks)

<img width="1097" height="751" alt="WhatsApp Image 2026-05-21 at 4 22 18 AM (2)" src="https://github.com/user-attachments/assets/34c0584b-4b05-4e50-a328-14b392802fd6" />


### The build

<img width="1519" height="1093" alt="WhatsApp Image 2026-05-21 at 4 22 18 AM (1)" src="https://github.com/user-attachments/assets/b3c67b03-3903-47e5-978c-1cfb816cc617" />


## ✨ Features

- **IR-triggered start**: the conveyor stays idle until an object is detected by an IR sensor at the loading point
- **Color detection**: reads red/green light intensity via a color sensor and classifies the object as `RED`, `GREEN`, or `NONE` (with up to 5 retry attempts before giving up)
- **Encoder-based precise positioning**: a quadrature encoder on the conveyor motor tracks exact distance traveled (in pulses) so the item stops at the same spot every time
- **PID speed control**: a PID-based controller (with acceleration ramp-up and deceleration near the target) drives the DC motor smoothly instead of a fixed on/off speed
- **Servo-based sorting arm**: a two-servo mechanism (gripper + rotation) opens, rotates, and releases the item into the red or green bin depending on the detected color
- **Status LEDs**: a red and a green LED indicate the detected color
- **Serial debug output**: live telemetry (color readings, state, encoder position, velocity) streamed over Serial at 9600 baud

## ⚙️ How It Works (State Machine)

The system runs as a simple state machine (`WAIT_IR → RUN → STOP_RED/STOP_GREEN → SERVO1/SERVO2 → WAIT_IR`):

1. **`WAIT_IR`**: conveyor motor is off. Waits for the IR sensor to detect an object, debounces the signal, then attempts to read its color (up to 5 tries, 2s apart). If a color is found, waits 3s then starts the motor.
2. **`RUN`**: the motor accelerates, runs at a PID-controlled target speed, and decelerates as it approaches the target encoder count (`TARGET_PULSES`). Once reached, the motor stops.
3. **`STOP_RED` / `STOP_GREEN`**: routes to the matching servo sequence based on the color detected earlier.
4. **`SERVO1` (Green → right)**: closes the gripper, rotates the arm right (+75°), opens the gripper to release the item, then resets to the neutral position.
5. **`SERVO2` (Red → left)**: closes the gripper, rotates the arm left (−90°), opens the gripper to release the item, then resets to the neutral position.
6. Returns to `WAIT_IR` for the next item.

## 📐 Mechanical Design

The conveyor and sorting mechanism were designed in **SolidWorks** (see the Demo section above).

## 🔌 Hardware Components

| Component | Purpose |
|---|---|
| Arduino (Uno/Nano
