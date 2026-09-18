# 🔴🟢 Automated Conveyor Color Sorting System

An Arduino-based conveyor system that automatically detects an item's color (red or green) with a TCS230/TCS3200-style color sensor, moves it a precise distance using PID-controlled encoder feedback, and sorts it into the correct bin using two servo actuators — red items are ejected left, green items are ejected right.

## ✨ Features

- **IR-triggered start** — the conveyor stays idle until an object is detected by an IR sensor at the loading point
- **Color detection** — reads red/green light intensity via a color sensor and classifies the object as `RED`, `GREEN`, or `NONE` (with up to 5 retry attempts before giving up)
- **Encoder-based precise positioning** — a quadrature encoder on the conveyor motor tracks exact distance traveled (in pulses) so the item stops at the same spot every time
- **PID speed control** — a proportional-derivative controller (with acceleration ramp-up and deceleration near the target) drives the DC motor smoothly instead of a fixed on/off speed
- **Servo-based sorting arm** — a two-servo mechanism (gripper + rotation) opens, rotates, and releases the item into the red or green bin depending on the detected color
- **Status LEDs** — a red and a green LED indicate the detected color
- **Serial debug output** — live telemetry (color readings, state, encoder position, velocity) streamed over Serial at 9600 baud

## ⚙️ How It Works (State Machine)

The system runs as a simple state machine (`WAIT_IR → RUN → STOP_RED/STOP_GREEN → SERVO1/SERVO2 → WAIT_IR`):

1. **`WAIT_IR`** — conveyor motor is off. Waits for the IR sensor to detect an object, debounces the signal, then attempts to read its color (up to 5 tries, 2s apart). If a color is found, waits 3s then starts the motor.
2. **`RUN`** — the motor accelerates, runs at a PID-controlled target speed, and decelerates as it approaches the target encoder count (`TARGET_PULSES`). Once reached, the motor stops.
3. **`STOP_RED` / `STOP_GREEN`** — routes to the matching servo sequence based on the color detected earlier.
4. **`SERVO1` (Green → right)** — closes the gripper, rotates the arm right (+75°), opens the gripper to release the item, then resets to the neutral position.
5. **`SERVO2` (Red → left)** — closes the gripper, rotates the arm left (−90°), opens the gripper to release the item, then resets to the neutral position.
6. Returns to `WAIT_IR` for the next item.

## 🔌 Hardware Components

| Component | Purpose |
|---|---|
| Arduino (Uno/Nano compatible) | Main controller |
| TCS230/TCS3200-style color sensor | Detects red vs. green objects |
| IR obstacle/proximity sensor | Triggers the start of a sorting cycle |
| DC gear motor (e.g., GA25-370) with quadrature encoder | Drives the conveyor belt |
| Motor driver (H-bridge) | Drives the DC motor from `PWM`/`IN1`/`IN2` |
| 2x hobby servo motors | Gripper (open/close) and rotation (left/right) for sorting |
| Red & Green LEDs | Visual indication of detected color |

## 🔧 Pin Configuration

| Function | Pin(s) |
|---|---|
| Color sensor (S0, S1, S2, S3, OUT) | 4, 5, 8, 12, 13 |
| Red / Green status LEDs | A2, A0 |
| Motor encoder (A/B channels) | 2, 3 |
| Motor driver (PWM, IN1, IN2) | 6, 7, 11 |
| IR sensor | A1 |
| Sorting servo (gripper) | 9 |
| Sorting servo (rotation) | 10 |

## 📐 Key Calibration Constants

These live at the top of `Code.ino` and may need tuning for your specific hardware:

- `TARGET_PULSES` (1470) — encoder pulse count corresponding to the distance from the color sensor to the sorting point; derived from the motor's pulses-per-revolution and the conveyor roller circumference.
- `maxSpeed`, `acceleration`, `decelDistance` — motor motion profile (ramp-up speed, acceleration rate, and distance over which it decelerates before stopping).
- `kp`, `kd`, `ki` (in `updatePID()`) — PID gains for motor speed control.
- Color thresholds in `readColor()` — the `R`/`G` pulse-width ranges used to classify an object as red or green; these depend on ambient lighting and sensor distance, and will likely need recalibration for a new setup.
- Servo pulse widths in `servoMinus90()`, `servoZero()`, `servoPlus75()` — define the rotation/gripper angles; adjust to match your physical servo mounting.

## 🚀 Getting Started

1. **Wire the hardware** according to the pin table above.
2. **Open `Code.ino`** in the Arduino IDE.
3. **Calibrate the color sensor** — place a red and a green object under the sensor, watch the `R`/`G` values on Serial Monitor (9600 baud), and adjust the thresholds in `readColor()` to match your sensor and lighting.
4. **Calibrate `TARGET_PULSES`** — measure the physical distance from the IR/color sensor to the sorting point and compute the pulse count from your encoder's pulses-per-revolution and roller diameter (a worked example is commented in the code).
5. **Upload the sketch** to your Arduino board.
6. **Power the motor driver and servos** from an appropriate external supply (sharing ground with the Arduino).
7. **Run it** — place a red or green object at the IR sensor and watch it get sorted automatically. Open the Serial Monitor to observe live state/telemetry.

## 🛠️ Tech Stack

- **Platform:** Arduino (AVR, `util/atomic.h` for interrupt-safe encoder reads)
- **Control:** Custom PID loop for motor speed, quadrature encoder feedback via interrupt
- **Actuation:** Software-driven servo PWM (bit-banged, no `Servo` library)

## 📄 License

Add your preferred license here (e.g., MIT).
