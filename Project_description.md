# 🔥 FPV Autonomous First-Response Fire-Fighting Rover

## 📌 Project Overview
An autonomous mobile robot utilizing a dual-microcontroller architecture designed for high-risk indoor environments. It features a live First-Person View (FPV) video feed, an IoT telemetry dashboard, and audio-visual alarms to detect fires at ignition and suppress them.

---

## 🎯 Purpose

### Objective
To autonomously detect fire outbreaks using thermal/flame and gas sensors and immediately suppress them before escalation.

### Scope
- Narrow aisles in garment factories  
- Chemical storage rooms  
- Dense residential warehouses  
- Hazardous environments with limited human access  

### Significance
Fires in industrial environments can escalate rapidly. This rover acts as a **mobile sprinkler system**, capable of:
- Detecting fire at ignition stage  
- Taking immediate action instead of just alerting  
- Reducing damage and risk to human life  

---

## ⚙️ Components

### 🔌 Microcontrollers (Dual-Brain Architecture)
- **Arduino UNO**: Hardware driver handling all motors, sensors, and actuators.
- **ESP32-CAM**: Vision processor streaming live video and hosting the IoT telemetry web dashboard.

### 📡 Sensors
- 3 × IR Flame Sensors  
- 1 × HC-SR04 Ultrasonic Sensor  
- 1 × MQ-2 Smoke/Gas Sensor  

### ⚙️ Actuators
- 4 × DC Gear Motors  
- 1 × Mini Submersible Water Pump  
- 1 × SG90 Micro Servo  

### 🚗 Body / Chassis
- 4-Wheel Robot Chassis Kit  
- Small Plastic Water Tank  

### 🔧 Additional Components
- L298N Motor Driver  
- 5V Relay Module  
- 18650 Battery Pack  
- Piezo Buzzer (Siren soundizer)
- Red and Blue LEDs (Police-style flashing alerts)

### ✨ Optional Upgrades
- **DHT11 Temperature & Humidity Sensor**: Monitors excessive ambient heat to warn of spreading fire.
- **LDR (Photoresistor) + White LED**: Automatically turns on a bright headlight if power goes out and the room goes pitch black.
- **Telegram Bot Integration (Software)**: The ESP32-CAM snaps a photo and sends a direct Telegram message to the user upon fire detection.

---


## 🚀 Functionality Breakdown

### 1️⃣ Obstacle-Free Patrol Mode
**Overview:**  
The rover autonomously navigates without collisions.

**Working:**
- Uses ultrasonic sensor to detect obstacles  
- Moves forward when path is clear  
- If obstacle < 20 cm:
  - Stops  
  - Reverses slightly  
  - Turns to find a clear path  
  - Continues patrol  


---

### 2️⃣ Multi-Modal Fire Detection

**Overview:**  
Detects both smoke and flame direction.

**Working:**
- MQ-2 sensor detects smoke → triggers **High Alert Mode**
- **High Alert Trigger:** Activates flashing Red/Blue LEDs and loud siren buzzer. Updates dashboard via serial transmission to ESP32-CAM.
- Rover slows down for careful scanning  
- 3 flame sensors detect fire direction:
  - Left sensor → turn left  
  - Right sensor → turn right  
  - Center sensor → align with fire  

---

### 3️⃣ Targeted Fire Suppression

**Overview:**  
Extinguishes fire once detected and aligned.

**Working:**
- Rover stops movement  
- Relay activates water pump  
- Servo sweeps nozzle ±30°  
- Water sprayed at base of fire  
- Stops when flame is no longer detected  

---

### 4️⃣ Live FPV & IoT Web Dashboard

**Overview:**  
Provides remote monitoring and situational awareness.

**Working:**
- Continually streams robust First-Person Video to a hosted website on local Wi-Fi.
- Arduino UNO continuously sends sensor telemetry (smoke levels, alert status, operation state, temp) via UART Serial to the ESP32-CAM.
- The dashboard overlays this live status, allowing an operator to see exactly what the rover sees while it autonomously fights the fire.

---

### 5️⃣ Automated Extinguisher Alerts (Telegram integrations)

**Overview:**  
Proactively notifies factory managers or owners instantly when danger is detected.

**Working:**
- When a fire is detected, the ESP32-CAM snaps a high-res photo.
- Uses local Wi-Fi to message a dedicated Telegram Bot.
- You instantly receive a smartphone notification: `"🚨 ALERT: Fire Detected! See attached image."`

---

## 🔋 Power System
- 18650 Li-ion battery pack  
- Supplies:
  - Arduino (5V regulated)  
  - Motors (via L298N)  
  - Pump (via relay)  

---

## 🧠 System Logic Flow

1. Start patrol & initialize FPV stream  
2. Scan for obstacles (Turn on headlight via LDR if pitch black)
3. Monitor smoke (MQ-2), temp (DHT11), & continually transmit telemetry  
4. Smoke/Fire detected → Activate Sirens & Red/Blue LEDs
5. Detect flame direction & align with fire  
6. Stop, report status to dashboard, send Telegram Photo Alert, and activate pump spray
7. Confirm fire extinguished (Turn off pump, sirens, and LEDs)
8. Send "Fire Extinguished" update via Telegram and resume patrol  

---

## 🏁 Future Improvements
- Upgrade serial transmission to I2C/SPI for faster telemetry syncing  
- Add thermal camera for precise detection  
- Implement SLAM for more robust indoor navigation  
- Use fire-retardant chemistry instead of water 

---

## 📷 Suggested Additions
- Block diagram  
- Circuit diagram  
- CAD model of rover  
- Flowchart of logic  
