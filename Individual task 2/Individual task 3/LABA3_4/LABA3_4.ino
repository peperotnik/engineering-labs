#include <Wire.h>
#include "MAX30105.h"
#include "heartRate.h"

MAX30105 sensor;
const int BTN = 2;

float bpm = 0;
long lastBeat = 0;
float dcRed = 0, dcIr = 0;  
float acRed = 0, acIr = 0;  
unsigned long lastPrint = 0;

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

void loop() 
{
  if (digitalRead(BTN) == HIGH) 
  {
    dcRed = 0;
    dcIr = 0;
    acRed = 0;
    acIr = 0;
    bpm = 0;
    return;
  }
  long red = sensor.getRed();
  long ir = sensor.getIR();
  if (ir < 50000) 
  {
    if (millis() - lastPrint > 1000) 
    {
      Serial.println("Покладіть палець на датчик");
      lastPrint = millis();
    }
    return;
  }
  if (dcRed == 0) 
  {
    dcRed = red;
    dcIr = ir;
  }
  if (checkForBeat(ir)) 
  {
    long now = millis();
    float b = 60000.0 / (now - lastBeat);
    lastBeat = now;
    if (b > 40 && b < 180) bpm = b;
  }

  // я не відповідальний за ці формули ＞﹏＜ =D
  dcRed = 0.95 * dcRed + 0.05 * red;
  dcIr = 0.95 * dcIr + 0.05 * ir;
  acRed = 0.95 * acRed + 0.05 * abs(red - dcRed);
  acIr = 0.95 * acIr + 0.05 * abs(ir - dcIr);

  if (millis() - lastPrint > 1000) 
  {
    lastPrint = millis();
    float R = (acRed / dcRed) / (acIr / dcIr);
    float spo2 = 110.0 - 25.0 * R;
    spo2 = constrain(spo2, 0, 100);
    Serial.print("Пульс: ");
    Serial.print(bpm, 0);
    Serial.print(" уд/хв  |  SpO2: ");
    Serial.print(spo2, 0);
    Serial.println(" %");
  }
}