# Autonomous RC Cart (TM4C123 + DWM3000 UWB + ESP8266 SoftAP + Ultrasonic + PWM Motors)

## 📌 Overview
This project is an **assistive/autonomous RC cart platform** built around a **TM4C123 (ARM Cortex-M4)** microcontroller. The system supports two operating modes:

- **Remote Mode:** User drives the cart from a phone browser UI hosted on an **ESP8266 SoftAP**.
- **Autonomous Mode:** The cart drives forward automatically using **UWB distance estimates (DWM3000 SS-TWR)** and an **HC-SR04 ultrasonic sensor** for obstacle avoidance / safety stopping.

Communication between the ESP8266 and TM4C is handled over **UART**, while motor actuation is performed with **PWM**.

---

## ✨ Key Features
- **Two Modes (Selectable from Web UI)**
  - Remote/manual driving via browser buttons
  - Autonomous driving with safety constraints
- **UWB Single-Sided Two-Way Ranging (SS-TWR)**
  - Tag (Initiator) ↔ Anchor (Responder)
  - Distance estimation in centimeters
- **Obstacle Avoidance (Ultrasonic HC-SR04)**
  - Stops motion when object is within ~20 cm
  - Resumes when path clears (hysteresis > 25 cm)
- **PWM Motor Control**
  - Forward / backward / left / right / stop commands
- **UART Debug Logging**
  - Prints mode changes, command reception, sensor readings, and distance estimates

---

## 🧩 System Architecture

### Hardware Components
- **TM4C123GH6PM** (main controller)
- **DWM3000 UWB modules (2x)**
  - Tag/Initiator (ROLE_INITIATOR = 1)
  - Anchor/Responder (ROLE_INITIATOR = 0)
- **ESP8266 NodeMCU**
  - SoftAP Wi-Fi access point + HTTP server + browser UI
- **HC-SR04 Ultrasonic sensor**
  - Close-range obstacle detection
- **PWM motor driver + motors**
  - Controlled by TM4C PWM outputs (PF1–PF3 in your code)
- **UART links**
  - ESP8266 ↔ TM4C via UART1
  - TM4C ↔ PC debug via UART0

### Data/Control Flow
1. Phone connects to **ESP8266 Wi-Fi SoftAP** and loads webpage at `192.168.4.1`
2. Browser sends:
   - `/mode?m=0` (Remote) or `/mode?m=1` (Autonomous)
   - `/cmd?c=F/L/R/B/S` (direction commands)
3. ESP8266 forwards single-character commands over UART to TM4C
4. TM4C:
   - In Remote Mode: executes motion commands (with ultrasonic safety blocking)
   - In Autonomous Mode: performs UWB ranging + ultrasonic checks and decides motion

---

## 🔄 Program Flow (TM4C)

### Initialization
- Set system clock (16 MHz)
- Initialize:
  - **UART0** (PC debug)
  - **UART1** (ESP8266 command input)
  - **SPI + DWM3000 driver**
  - **HC-SR04**
  - **Motor PWM**
  - Status LEDs (PF1/PF3 style)

### Main Loop (High Level)
1. **Read ESP8266 command** over UART1 (non-blocking)
2. **Mode Handling**
   - `m='0'` → Remote Mode
   - `m='1'` → Autonomous Mode
3. **Remote Mode**
   - Apply motion commands: `F, B, L, R, S`
   - Block motion if ultrasonic distance ≤ threshold
4. **Autonomous Mode**
   - Run **UWB SS-TWR**:
     - Tag sends POLL → waits for response → computes TOF → computes distance
   - Read ultrasonic distance for obstacle safety
   - Decision logic:
     - If obstacle too close → stop
     - Else if UWB distance constraint met → move (forward)
     - Else stop
5. Print diagnostics:
   - UWB distance (cm)
   - Ultrasonic distance (cm)
   - State transitions and safety stops

---

## 📡 UWB Ranging (DWM3000 SS-TWR)

This repo includes two firmware roles:

### ✅ Tag / Initiator (ROLE_INITIATOR = 1)
- Sends **POLL**
- Waits for **RESP**
- Extracts timestamps (poll TX, resp RX, poll RX, resp TX)
- Compensates with clock offset ratio
- Computes **TOF** and converts to **distance** using speed of light

### ✅ Anchor / Responder (ROLE_INITIATOR = 0)
- Listens for incoming **POLL**
- Captures poll RX timestamp
- Schedules delayed TX for response
- Embeds timestamps into response frame and transmits RESP

> You can compile the same base project with different `ROLE_INITIATOR` values to build Tag vs Anchor.

---

## 🌐 Web Control (ESP8266 SoftAP)

The ESP8266 runs as a **SoftAP** and hosts a simple browser UI with:
- Mode buttons:
  - **Remote Mode** (`/mode?m=0`)
  - **Autonomous Mode** (`/mode?m=1`)
- Direction buttons:
  - Forward / Back / Left / Right / Stop (`/cmd?c=<char>`)

### Access
1. Connect your phone/laptop to Wi-Fi:
   - SSID: `RC_CART`
   - Password: `12345678`
2. Open browser:
   - `http://192.168.4.1`

---

## 🕹️ Commands

### Mode Commands (ESP8266 → TM4C)
| Command | Meaning |
|--------:|---------|
| `0` | Remote mode |
| `1` | Autonomous mode |

### Motion Commands (Remote Mode)
| Command | Action |
|--------:|--------|
| `F` | Forward |
| `B` | Backward |
| `L` | Turn Left |
| `R` | Turn Right |
| `S` | Stop |

> Motion commands are safety-blocked when the ultrasonic sensor reports a close obstacle.

---

## 🧪 Safety Logic
- Ultrasonic distance check runs continuously:
  - Stop if `US_dist <= ~20 cm`
  - Resume when `US_dist > ~25 cm` (hysteresis)
- Autonomous mode additionally enforces a **UWB-based constraint** (distance gating) to prevent motion when the cart is too close/far depending on your rule.

---

## 🛠️ Build / Flash Notes
### TM4C123
- Toolchain: Keil / GCC / your TM4C environment
- Ensure the following modules are included in the build:
  - `deca_*` driver files
  - `port.*`, `deca_spi.*`
  - `uart.*`, `motor.*`, `hcsr04.*`

### ESP8266 (Arduino IDE / PlatformIO)
- Board: NodeMCU / ESP8266
- Libraries:
  - `ESP8266WiFi`
  - `ESP8266WebServer`
- Flash and then connect to SoftAP to control the cart.

---

## 📚 Learning Outcomes
This project demonstrates:
- Multi-protocol embedded integration (**SPI, UART, PWM, GPIO**)
- Real-time state-machine design (Remote vs Autonomous control)
- UWB ranging concepts (TOF-based distance estimation + clock offset compensation)
- Sensor fusion / safety gating (UWB + ultrasonic obstacle checks)
- Embedded debugging via UART logs and register-level peripherals
- Practical system integration across multiple MCUs (TM4C + ESP8266)

---

## 🚀 Future Enhancements
- Replace simple autonomous behavior with full waypoint / follower logic
- Add sensor fusion filtering (moving average / Kalman) for UWB stability
- Add closed-loop speed control (encoders + PID)
- Improve obstacle behavior (slow-down zones, detour logic)
- Add telemetry to web UI (live distance + ultrasonic display)
- Add watchdog + fault handling for comms loss (ESP8266 UART timeout)

---

## 📄 License
Educational / portfolio use.

---

## 👥 Authors
Developed as part of an embedded systems portfolio project.  
Maintained for academic and professional demonstration purposes.
