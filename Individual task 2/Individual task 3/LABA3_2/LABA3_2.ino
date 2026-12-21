#include <OneWire.h>
#include <DallasTemperature.h>


const int PINTEMP = 2;
const int PINBTN1 = 6;
const int PINBTN2 = 7;
const int PINBTN3 = 5;
const int PINLED = 4;


OneWire oneWire(PINTEMP);
DallasTemperature sensors(&oneWire);
bool measuring = false;


void setup() {
  Serial.begin(9600);
  pinMode(PINBTN1, INPUT);
  pinMode(PINBTN2, INPUT);
  pinMode(PINBTN3, INPUT);
  pinMode(PINLED, OUTPUT);
  sensors.begin();
}


void loop() {
  if(digitalRead(PINBTN1) == HIGH)
  {
    digitalWrite(PINLED, HIGH);
  }
  if(digitalRead(PINBTN2) == HIGH)
  {
    measuring = true;
  }
  if(digitalRead(PINBTN3) == HIGH)
  {
    measuring = false;
    digitalWrite(PINLED, LOW);
  }
  if(measuring)
  {
  sensors.requestTemperatures();
  float t = sensors.getTempCByIndex(0);
  if(t == DEVICE_DISCONNECTED_C)
  {
    Serial.println("Датчик не знайдено <3");
  }
  else
  {
      Serial.print("T = ");
      Serial.print(t);
      Serial.println(" C");
  }
  delay(100);
  }
}
