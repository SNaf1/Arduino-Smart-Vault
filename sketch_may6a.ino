#include "secrets.h"
#include <Keypad.h>
#include <LiquidCrystal_I2C.h>
#include <MFRC522.h>
#include <SPI.h>
#include <Servo.h>
#include <SoftwareSerial.h>
#include <Wire.h>

#define SS_PIN 10
#define RST_PIN 9
#define SERVO_PIN 8

MFRC522 rfid(SS_PIN, RST_PIN);
Servo lockServo;
LiquidCrystal_I2C lcd(0x27, 16, 2);

const byte rows = 4;
const byte columns = 4;

SoftwareSerial gsmSerial(7, 6); // GSM TX/RX

char hexaKeys[rows][columns] = {{'1', '2', '3', '1'},
                                {'4', '5', '6', '4'},
                                {'7', '8', '9', '7'},
                                {'*', '0', '#', 'D'}};

byte rowPins[rows] = {2, 3, 4, 5};
byte colPins[columns] = {A0, A1, A2, A3};

Keypad keypad = Keypad(makeKeymap(hexaKeys), rowPins, colPins, rows, columns);

String storedUID = "";
String storedPassword = "";
bool isLocked = false;
String userPhoneNumber = "";

int wrongAttemptCounter = 0;
unsigned long lockoutStart = 0;
const unsigned long lockoutDuration = 30000; // 30 seconds

void setup() {
  Serial.begin(115200);
  delay(2000);
  Serial.println("AT");
  delay(1000);
  Serial.println("AT+CWMODE=1");
  delay(1000);
  Serial.print("AT+CWJAP=\"");
  Serial.print(WIFI_SSID);
  Serial.print("\",\"");
  Serial.print(WIFI_PASS);
  Serial.println("\"");
  delay(5000);

  SPI.begin();
  rfid.PCD_Init();
  lcd.init();
  lcd.backlight();
  lockServo.attach(SERVO_PIN);
  unlockLocker();

  lcd.setCursor(0, 0);
  lcd.print("Welcome!");
  lcd.setCursor(0, 1);
  lcd.print("Scan Card");

  gsmSerial.begin(9600);
}

void loop() {
  // Handle timeout
  if (wrongAttemptCounter >= 3) {
    if (millis() - lockoutStart < lockoutDuration) {
      lcd.setCursor(0, 0);
      lcd.print("Timeout 30s      ");
      lcd.setCursor(0, 1);
      lcd.print("Please wait...   ");
      delay(1000);
      return;
    } else {
      wrongAttemptCounter = 0;
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Locker Locked");
      lcd.setCursor(0, 1);
      lcd.print("Scan Card");
    }
  }

  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial())
    return;

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Scanning Card..");
  delay(1000);

  String currentUID = getUID();

  if (!isLocked) {
    storedUID = currentUID;
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Enter Password:");
    storedPassword = getPassword();
    if (storedPassword.length() > 0) {
      userPhoneNumber = getPhoneNumber();
      lockLocker();
      isLocked = true;
    }
  } else {
    if (currentUID == storedUID) {
      bool passwordAccepted = false;
      while (!passwordAccepted && wrongAttemptCounter < 3) {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Enter Password:");
        String entered = getPassword();

        if (entered == storedPassword) {
          unlockLocker();
          storedUID = "";
          storedPassword = "";
          wrongAttemptCounter = 0;
          isLocked = false;
          lcd.clear();
          lcd.setCursor(0, 0);
          lcd.print("Unlocked!");
          delay(2000);
          lcd.clear();
          lcd.setCursor(0, 0);
          lcd.print("Welcome!");
          lcd.setCursor(0, 1);
          lcd.print("Scan Card");
          passwordAccepted = true;
        } else {
          wrongAttemptCounter++;
          lcd.clear();
          lcd.setCursor(0, 0);
          lcd.print("Wrong Password!");
          delay(2000);

          if (wrongAttemptCounter >= 3) {
            lcd.clear();
            lcd.setCursor(0, 0);
            lcd.print("Timeout 30s");
            sendSMS("ALERT: Someone attempted to unlock your locker");
            lockoutStart = millis();
            break; // Exit the loop
          }
        }
      }
    } else {
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Wrong Card!");
      delay(2000);
      resetPrompt();
    }
  }

  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
}

String getUID() {
  String uid = "";
  for (byte i = 0; i < rfid.uid.size; i++) {
    uid += String(rfid.uid.uidByte[i], HEX);
  }
  uid.toUpperCase();
  return uid;
}

String getPassword() {
  String pass = "";
  lcd.setCursor(0, 1);
  lcd.print("                ");
  lcd.setCursor(0, 1);
  while (true) {
    char key = keypad.getKey();
    if (key) {
      if (key == '#') {
        if (pass.length() > 0) {
          pass.remove(pass.length() - 1);
          lcd.setCursor(pass.length(), 1);
          lcd.print(" ");
          lcd.setCursor(pass.length(), 1);
        }
      } else if (key == 'D') {
        if (pass.length() == 5)
          return pass;
      } else if (isDigit(key) && pass.length() < 5) {
        pass += key;
        lcd.setCursor(pass.length() - 1, 1);
        lcd.print("*");
      }
    }
  }
}

String getPhoneNumber() {
  String number = "";
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Enter Phone No:");
  lcd.setCursor(0, 1);
  lcd.print("+88");

  while (true) {
    char key = keypad.getKey();
    if (key) {
      if (key == '#') {
        if (number.length() > 0) {
          number.remove(number.length() - 1);
          lcd.setCursor(3 + number.length(), 1);
          lcd.print(" ");
          lcd.setCursor(3 + number.length(), 1);
        }
      } else if (key == 'D' && number.length() == 11) {
        break;
      } else if (isDigit(key) && number.length() < 11) {
        number += key;
        lcd.setCursor(3 + number.length() - 1, 1);
        lcd.print(key);
      }
    }
  }
  return "+88" + number;
}

void lockLocker() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Locker Locked");
  lcd.setCursor(0, 1);
  lcd.print("Scan Card");
  lockServo.write(90);
  delay(1000);
  sendThingSpeakData(storedUID);
}

void unlockLocker() {
  lockServo.write(0);
  delay(500);
  sendSMS("ALERT: Your locker has been opened.");
}

void resetPrompt() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Locker Locked");
  lcd.setCursor(0, 1);
  lcd.print("Scan Card");
}

void sendSMS(String message) {
  if (userPhoneNumber == "")
    return;
  gsmSerial.println("AT+CMGF=1");
  delay(100);
  gsmSerial.print("AT+CMGS=\"");
  gsmSerial.print(userPhoneNumber);
  gsmSerial.println("\"");
  delay(100);
  gsmSerial.print(message);
  delay(100);
  gsmSerial.write(26);
  delay(5000);
}

void sendThingSpeakData(String uid) {
  String apiKey = THINGSPEAK_API_KEY; // Using key from secrets.h
  String url = "/update?api_key=" + apiKey + "&field1=" + uid;

  Serial.println("AT+CIPMUX=0");
  delay(1000);
  Serial.println("AT+CIPSTART=\"TCP\",\"api.thingspeak.com\",80");
  delay(2000);

  String getRequest =
      "GET " + url +
      " HTTP/1.1\r\nHost: api.thingspeak.com\r\nConnection: close\r\n\r\n";
  Serial.print("AT+CIPSEND=");
  Serial.println(getRequest.length());
  delay(1000);
  Serial.print(getRequest);
  delay(1000);
  Serial.println("AT+CIPCLOSE");
}
