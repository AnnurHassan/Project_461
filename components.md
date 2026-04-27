# 🛒 Components List

Below is the comprehensive list of every component required to build the **FPV Autonomous First-Response Fire-Fighting Rover**. This list is designed to include everything you need, from the main processors down to the wires.

---

## 🔌 Microcontrollers (Dual-Brain Architecture)
- **1 × Arduino UNO R3** (with USB cable) - *Hardware controller for driving motors and reading analog sensors.*
- **1 × ESP32-CAM Module** (with OV2640 camera) - *Vision processor for FPV streaming and Telegram alerts.*
- **1 × FTDI Programmer (FT232RL or CP2102)** - *Required to upload code to the ESP32-CAM since it lacks a built-in USB port.*

---

## 📡 Sensors
- **3 × IR Flame Sensor Modules** - *To detect fire and determine its direction (Left, Right, Center).*
- **1 × HC-SR04 Ultrasonic Sensor** - *For obstacle avoidance during patrol.*
- **1 × MQ-2 Smoke/Gas Sensor Module** - *To detect smoke or combustible gas anomalies early.*

---

## ⚙️ Actuators & Suppression System
- **4 × DC Gear Motors (BO Motors)** - *Drive motors for the 4 wheels.*
- **1 × L298N Motor Driver Module** - *Controls speed and direction of the 4 drive motors based on UNO signals.*
- **1 × Mini Submersible Water Pump (5V/12V)** - *Pumps the water to suppress the fire.*
- **1 × 5V Relay Module (1-Channel)** - *Acts as an electronic switch to safely turn the water pump on and off.*
- **1 × SG90 Micro Servo Motor** - *Sweeps the water nozzle left and right to cover a wider fire area.*
- **1 × Small Plastic Water Tank** - *To hold the extinguishing liquid.*
- **1 × Flexible Silicone Tubing** - *To route water from the pump to the servo-mounted nozzle.*

---

## 🚨 Audio-Visual Alarms
- **1 × Piezo Buzzer (Active 5V)** - *Acts as the siren for high-alert mode.*
- **1 × Red LED (5mm/10mm)** - *Police-style flashing light.*
- **1 × Blue LED (5mm/10mm)** - *Police-style flashing light.*
- **2 × Resistors (220Ω or 330Ω)** - *For safely powering the LEDs.*

---

## 🚗 Chassis & Hardware
- **1 × 4-Wheel Smart Robot Car Chassis Kit** - *Usually includes acrylic/metal base plates, 4 wheels, and motor mounting brackets.*
- **Nuts, Bolts, and M3 Standoffs (Spacers)** - *For securely mounting the UNO, L298N, and sensors.*
- **Zip ties / Double-sided Foam Tape / Hot Glue** - *Quick and secure mounting solutions for wires and modules.*

---

## 🔋 Power System
- **2 × 18650 Li-ion Batteries (3.7V each, 7.4V total)** - *High-current capacity main power source to effectively run all motors.*
- **1 × 18650 Battery Holder (2-cell)** - *Houses the batteries.*
- **1 × ON/OFF Toggle Switch** - *Main power switch to easily turn the rover on/off without pulling batteries out.*

---

## 🔌 Wiring & Miscellaneous
- **1 × Half-Size or Full-Size Breadboard** - *For prototyping connections.*
- **Jumper Wires (Assorted Pack)**:
  - *Male-to-Male (M-to-M)*
  - *Male-to-Female (M-to-F)*
  - *Female-to-Female (F-to-F)*

---

## ✨ Optional Upgrades
*(Add these for the advanced features listed in the project description)*
- **1 × DHT11 Temperature & Humidity Sensor** - *For ambient heat monitoring (heat anomaly).*
- **1 × LDR (Photoresistor) Module** - *Detects total darkness (e.g., power outage).*
- **1 × Bright White LED (or small 5V LED lamp)** - *Headlight triggered automatically by the LDR.*
