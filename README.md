# Smart Multi-Layer Door Lock System 🚪
**(Face Recognition + Fingerprint + PIN Code)**

This project is a highly secure access control system that combines two independent microcontrollers: an **ESP32-CAM** (for facial recognition) and an **Arduino** (for PIN code and fingerprint management). 

The system operates completely offline (no Internet connection required), ensuring maximum privacy, security, and rapid response times.

---

## 🌟 Key Features

### 1. Facial Biometric Security Layer (ESP32-CAM)
* **Offline AI Recognition:** Utilizes a neural network (MTMN) to detect and recognize faces directly on the microcontroller.
* **Local Web Interface:** Acts as a standalone Wi-Fi Access Point. Use your smartphone or PC to view the live camera feed, add/remove users, and control the door.
* **Secure Storage:** Saves up to 7 user faces in static Flash memory (data remains safe even during power outages).

### 2. Fingerprint & PIN Code Layer (Arduino)
* **Fingerprint Authentication:** Add, delete, and authenticate fingerprints at high speed.
* **PIN Code Authentication:** Enter passwords via a 4x3 Matrix Keypad. Includes a built-in menu to change the PIN directly.
* **LCD Interface (16x2 I2C):** Displays system status and provides an intuitive setup menu.
* **Alert System:** Integrated Buzzer alerts for incorrect PINs or successful/failed biometric recognitions.

---

## 🛠️ Hardware Requirements

1. **ESP32-CAM Section:**
   * ESP32-CAM module (AI-Thinker model preferred).
   * FT232RL USB-to-TTL programmer (or equivalent).
2. **Arduino Section:**
   * Arduino Uno / Nano.
   * Fingerprint sensor (e.g., AS608 / R307 / R503).
   * 16x2 LCD Display with I2C module.
   * 4x3 Matrix Keypad.
3. **General:**
   * 1-Channel Relay module (to control the 12V/24V electronic lock).
   * Electric Dropbolt / Magnetic Lock.
   * 5V - 2A Power Supply (Crucial for ensuring stable current for the ESP32-CAM).

---

## 📂 Directory Structure & Source Code

The project consists of 2 main code files to be uploaded to the 2 different microcontrollers:

* `ESP32CAMWifiAP.ino`: Main source code for the ESP32-CAM.
* `camera_index.h` / `camera_pins.h`: Web configuration and hardware pin definitions for the ESP32.
* `partitions.csv` / `rzo_partitions.csv`: Custom partition schemes to allocate memory for Face IDs.
* `HTML_interface.html`: The original uncompressed source code for the web management interface.
* `MainCode.ino`: Main control code for the Arduino (Manages the Keypad, LCD, and Fingerprint sensor).

---

## ⚙️ Installation & Flashing Guide

### 1. Flashing the ESP32-CAM
**⚠️ CRITICAL NOTE:** This facial recognition code **WORKS BEST** on **ESP32 Arduino Hardware Libraries version 1.0.5**. Newer 2.x.x versions have altered the algorithm, causing the face recognition to run extremely slowly on this hardware.

1. Open Arduino IDE. Install the ESP32 board package (downgrade to version `1.0.5` in the Boards Manager).
2. Install the `ArduinoWebsockets` library via Library Manager.
3. Open the `ESP32CAMWifiAP.ino` file.
4. Go to Tools > Board and select **AI Thinker ESP32-CAM**.
5. Set Partition Scheme to **Huge APP (3MB No OTA/1MB SPIFFS)**.
6. Upload the code to your board.

### 2. Flashing the Arduino
1. Open the `MainCode.ino` file.
2. Install the following libraries via Library Manager:
   * `LiquidCrystal_I2C`
   * `Adafruit_Fingerprint`
3. Select the correct Arduino board (Uno/Nano) and COM port.
4. Upload the code.

---

## 🔌 Wiring Reference (Arduino)

Based on the configuration in `MainCode.ino`:
* **Buzzer:** Pin 13
* **Relay (Door Lock):** Pin 12
* **Keypad (Rows A, B, C, D):** Pins 10, 9, 8, 7
* **Keypad (Cols 1, 2, 3):** Pins 6, 5, 4
* **Fingerprint Sensor:** Communicates via SoftwareSerial (Tx/Rx)
* **LCD Display:** I2C Pins (SDA / SCL)

---

## 📱 Usage Guide (ESP32-CAM Web Interface)

1. Power up the system.
2. Use your phone or computer to connect to the Wi-Fi network broadcasted by the ESP32:
   * **Wi-Fi SSID:** `ESP32CAM-192.168.4.1`
   * **Password:** `12345678`
3. Open a web browser and navigate to: `http://192.168.4.1`
4. On the interface:
   * Click **Stream** to view the live camera feed.
   * Type a name and click **Add User** to enroll a new face (move your head slightly so the system can capture 5 distinct samples).
   * Click **Access Control** to put the system into automatic door-guarding mode.
