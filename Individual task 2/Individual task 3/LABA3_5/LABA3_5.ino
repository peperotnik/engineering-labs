#include <Wire.h>
#include "MAX30105.h"
#include "heartRate.h"

MAX30105 sensor;
const int BTN = 2;

float bpm = 0;          
long lastBeat = 0;
bool wasPressed = false;

void setup() 
{
  Serial.begin(9600);
  pinMode(BTN, INPUT_PULLUP);

  if (!sensor.begin(Wire, I2C_SPEED_FAST)) 
  {
    Serial.println("Датчик не знайдено!");
    while (1);
  }
  sensor.setup();
}

void loop() {
  long ir = sensor.getIR();
  bool finger = ir > 30000;
  if (!finger) 
  {
    bpm = 0;
  } 
  else if (checkForBeat(ir)) 
  {
    long now = millis();
    float b = 60000.0 / (now - lastBeat);
    lastBeat = now;
    if (b > 40 && b < 180) bpm = b;
  }
  bool pressed = (digitalRead(BTN) == LOW);
  if (pressed && !wasPressed) 
  {
    if (!finger) 
    {
      Serial.println("Палець не на датчику!");
    } 
    else if (bpm == 0) 
    {
      Serial.println("Пульс ще вимірюється, зачекайте...");
    } 
    else 
    {
      Serial.print("Пульс: ");
      Serial.print(bpm, 0);
      Serial.println(" уд/хв");
    }
  }
  wasPressed = pressed;
}