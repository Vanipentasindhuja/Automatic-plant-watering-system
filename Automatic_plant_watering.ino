#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#define SENSOR_PIN A0
#define RELAY_PIN 7

LiquidCrystal_I2C lcd(0x27, 16, 2);

// Thresholds (default Tomato)
int lowerLimit = 400;
int upperLimit = 950;
int cropChoice = 0;

// Motor control
bool motorState = false;           // false = OFF, true = ON
unsigned long motorOnTime = 0;
unsigned long motorDuration = 10000;  // Motor stays ON for 10 seconds

// For LCD update control
String lastSoilStatus = "";
String lastMotorStatus = "";
unsigned long lastLCDUpdate = 0;
const unsigned long lcdUpdateInterval = 1000; // 1 sec refresh

void setup() {
  Serial.begin(9600);
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, HIGH);  // Active LOW relay OFF initially

  // LCD initialization
  lcd.init();
  lcd.begin(16, 2);
  lcd.backlight();
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("Select Crop:");
  lcd.setCursor(0, 1);
  lcd.print("1:Tom 2:Rice 3:Cact");

  Serial.println("\nSelect your crop type:");
  Serial.println("1 - Tomato");
  Serial.println("2 - Rice");
  Serial.println("3 - Cactus");

  delay(5000);

  while (Serial.available() == 0) {}
  cropChoice = Serial.parseInt();

  switch (cropChoice) {
    case 1: // Tomato
      lowerLimit = 400; upperLimit = 950;
      lcd.clear(); lcd.print("Crop: Tomato"); break;
    case 2: // Rice
      lowerLimit = 300; upperLimit = 700;
      lcd.clear(); lcd.print("Crop: Rice"); break;
    case 3: // Cactus
      lowerLimit = 600; upperLimit = 1023;
      lcd.clear(); lcd.print("Crop: Cactus"); break;
    default:
      lcd.clear(); lcd.print("Invalid Choice!");
      lcd.setCursor(0, 1); lcd.print("Default: Tomato");
      lowerLimit = 400; upperLimit = 950; cropChoice = 1; break;
  }

  delay(2000);
  lcd.clear();
}

void loop() {
  // Read average sensor value
  int sensorValue = 0;
  for (int i = 0; i < 10; i++) {
    sensorValue += analogRead(SENSOR_PIN);
    delay(20);
  }
  sensorValue /= 10;

  Serial.print("Soil Sensor Value: ");
  Serial.println(sensorValue);

  // Determine soil status
  String soilStatus;
  String motorStatus;

  if (sensorValue > upperLimit) {
    soilStatus = "DRY";
    if (!motorState) {
      motorState = true;
      motorOnTime = millis();
      digitalWrite(RELAY_PIN, LOW); // Active LOW relay
    }
  }
  else if (sensorValue < lowerLimit - 50) { // hysteresis
    soilStatus = "WET";
    motorState = false;
    digitalWrite(RELAY_PIN, HIGH);
  }
  else {
    soilStatus = "MEDIUM";
  }

  // Maintain motor ON duration
  if (motorState && millis() - motorOnTime < motorDuration) {
    motorStatus = "Motor: ON ";
    digitalWrite(RELAY_PIN, LOW);
  } 
  else if (motorState && millis() - motorOnTime >= motorDuration) {
    motorState = false;
    motorStatus = "Motor: OFF";
    digitalWrite(RELAY_PIN, HIGH);
  } 
  else {
    motorStatus = "Motor: OFF";
  }

  // Update LCD only if content changed or after interval
  if (soilStatus != lastSoilStatus || motorStatus != lastMotorStatus ||
      millis() - lastLCDUpdate > lcdUpdateInterval) {

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Soil: " + soilStatus);
    lcd.setCursor(0, 1);
    lcd.print(motorStatus);

    lastSoilStatus = soilStatus;
    lastMotorStatus = motorStatus;
    lastLCDUpdate = millis();
  }

  delay(500); // small stability delay
}
