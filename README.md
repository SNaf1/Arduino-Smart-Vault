# Arduino Smart Vault / Smart Security Locker

An IoT-based **Smart Locker System** that uses multiple layers of security to ensure the safety of valuable belongings. This project integrates an ESP8266 (Wi-Fi), a GSM Module (for SMS alerts), RFID scanning, and a Keypad to create a robust and secure access control mechanism.

## Features
- **RFID Access**: Scan an authorized RFID card to initiate the unlocking process.
- **PIN/Password Verification**: Entering a correct 5-digit PIN using the 4x4 Keypad after a valid RFID scan.
- **GSM Alerts**: Sends SMS notifications to the registered phone number when the locker is unlocked, or if multiple unauthorized attempts are made.
- **ThingSpeak IoT Logging**: Uses the ESP8266 Wi-Fi module to log unlocking events to ThingSpeak for remote monitoring.
- **Intrusion Timeout**: Temporarily locks out further attempts for 30 seconds after 3 wrong password attempts.
- **Servo Motor Lock**: Actuates a servo motor to lock and unlock the vault door.

## Components Required
- Arduino Uno/Mega (or similar microcontroller)
- ESP8266 Wi-Fi Module (for cloud logging to ThingSpeak)
- GSM Module (e.g., SIM900/SIM800 for SMS)
- MFRC522 RFID Reader
- 4x4 Matrix Keypad
- 16x2 I2C LCD Display
- Servo Motor (for locking mechanism)
- Connecting jumper wires, breadboard, power supply

## Installation and Setup

### 1. Hardware Connections
Please refer to the pin definitions in the `.ino` file for specific wiring. Ensure that the MFRC522 (SPI), Keypad, LCD (I2C), Servo, and GSM software serial connections are matched to the correct pins.

### 2. Configure Credentials (`secrets.h`)
The project uses a separate `secrets.h` file to keep your Wi-Fi credentials and API keys safe.
1. Copy `secrets.h.example` and rename it to `secrets.h` in the exact same directory as the `.ino` file.
2. Open `secrets.h` and populate it with your actual values:

```cpp
#ifndef SECRETS_H
#define SECRETS_H

#define WIFI_SSID "YOUR_WIFI_SSID"
#define WIFI_PASS "YOUR_WIFI_PASSWORD"
#define THINGSPEAK_API_KEY "YOUR_THINGSPEAK_API_KEY"

#endif
```

**Note**: `secrets.h` is gitignored by default, so your private keys won't be pushed to public repositories.

### 3. Upload the Code
1. Open the project folder in the Arduino IDE.
2. Select your board and COM port.
3. Make sure all required libraries are installed:
   - `Wire.h`, `SPI.h` (Built-in)
   - `LiquidCrystal_I2C.h`
   - `Keypad.h`
   - `Servo.h`
   - `MFRC522.h`
4. Click **Upload**.

## Usage
1. On boot, the LCD will display a welcome message and prompt you to scan your card.
2. **First Time Set up limit:** Scan your card. The system will prompt you for a password and a phone number (11 digits, excluding the country code prefix setup). Once entered, the locker secures itself.
3. **Unlocking**: 
   - Scan the same registered RFID card.
   - Enter your 5-digit password using the keypad.
   - The locker will open and send an SMS alert. 
   - Unlocking events are logged securely to your ThingSpeak dashboard.
4. **Lockout Mechanism**: 3 wrong password attempts trigger an SMS alert to the registered owner and lock the system interface for 30 seconds.

## License
Feel free to modify, distribute, and enhance this project under the MIT License.
