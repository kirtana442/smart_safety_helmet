#include <SoftwareSerial.h>
#include <TinyGPS++.h>

TinyGPSPlus gps;
static const int RXPin = 8, TXPin = 9;
SoftwareSerial ss(RXPin, TXPin);
SoftwareSerial BTSerial(11, 10); // RX, TX


#define BUZZER 2
#define IRSensor 3
#define GAS_SENSOR A0


const float maxDistance = 0; //  geofence distance in meters
float initialLatitude = 11.005941;
float initialLongitude = 76.942481;
float latitude, longitude;

const int ledPin = 13; 
char command;

void setup() {
  pinMode(ledPin, OUTPUT);
  pinMode(BUZZER, OUTPUT);
  pinMode(IRSensor, INPUT);
  BTSerial.begin(9600); 
  Serial.begin(9600);   
}

void loop() {
  Serial.println("Loop start"); 
  
  if (BTSerial.available()) {
    command = BTSerial.read();
    Serial.print("Received command: ");
    Serial.println(command); 

    if (command == '1') {
      digitalWrite(ledPin, HIGH);
      Serial.println("Helmet ON");
    } else if (command == '0') {
      digitalWrite(ledPin, LOW);
      Serial.println("Helmet OFF");
    }
  }
  
  if (command == '1') {
    checkGPS();
    checkIRSensor();
    checkGasSensor();
  } else {
    digitalWrite(BUZZER, LOW); 
  }
  
  delay(500); 
}

float getDistance(float lat1, float lon1, float lat2, float lon2) {
  float difLat = radians(lat2 - lat1);
  float difLon = radians(lon2 - lon1);
  lat1 = radians(lat1);
  lat2 = radians(lat2);
  float a = sin(difLat / 2) * sin(difLat / 2) + cos(lat1) * cos(lat2) * sin(difLon / 2) * sin(difLon / 2);
  return 2 * atan2(sqrt(a), sqrt(1 - a)) * 6371000; // in meters
}


void checkGPS() {
  while (ss.available() > 0) {
    Serial.print("gps available");
    gps.encode(ss.read());
    if (gps.location.isUpdated()) {
      latitude = gps.location.lat();
      longitude = gps.location.lng();
      float distance = getDistance(latitude, longitude, initialLatitude, initialLongitude);

      if (distance > maxDistance) {
        Serial.println("Outside geo-fence");
        digitalWrite(BUZZER, HIGH);
        BTSerial.println("ALERT: Outside geo-fence"); // Send alert to Bluetooth
        delay(500);
      } else {
        digitalWrite(BUZZER, LOW);
      }
    }
  }
}

// IR Obstacle Detection with continuous alert
void checkIRSensor() {
  if (digitalRead(IRSensor) == HIGH) {
    digitalWrite(BUZZER, HIGH);     
    Serial.println("Helmet not worn!");
    delay(500);
  } else {
    digitalWrite(BUZZER, LOW);
  }
}

// Gas Sensor check with threshold
void checkGasSensor() {
  int gasValue = analogRead(GAS_SENSOR);
  int threshold = 100; 

  if (gasValue > threshold) {
    digitalWrite(BUZZER, HIGH);
    Serial.println("Gas levels too high!");
    BTSerial.println("\ngas levels high");
    delay(500);
  } else {
    digitalWrite(BUZZER, LOW);
  }
}
