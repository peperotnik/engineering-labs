#include <Wire.h>
#include "MAX30105.h"
#include "spo2_algorithm.h"
#include <OneWire.h>
#include <DallasTemperature.h>

OneWire oneWire(3);                   
DallasTemperature tempSensor(&oneWire);
MAX30105 particleSensor;


#define MAX_BRIGHTNESS 255


#if defined(__AVR_ATmega328P__) || defined(__AVR_ATmega168__)
//Arduino Uno не має достатньо SRAM для зберігання 100 зразків даних інфрачервоного світлодіода та даних червоного світлодіода в 32-розрядному форматі
//Щоб вирішити цю проблему, 16-бітний MSB вибіркових даних буде скорочено. Зразки стають 16-бітними даними.
uint16_t irBuffer[100]; //дані інфрачервоного світлодіодного датчика
uint16_t redBuffer[100];  //дані датчика червоного світлодіода
#else
uint32_t irBuffer[100]; //дані інфрачервоного світлодіодного датчика
uint32_t redBuffer[100];  //дані датчика червоного світлодіода
#endif


int32_t bufferLength; //довжина даних
int32_t spo2; //SPO2 величина
int32_t spo2mid=96; //SPO2 середня величина
int8_t validSPO2; //індикатор, який показує, чи дійсний розрахунок SPO2
int32_t heartRate; // значення ЧСС (частота серцевих скорочень)
int8_t validHeartRate; //індикатор, який показує, чи дійсний розрахунок пульсу


byte pulseLED = 11; //Має бути на штирі PWM
byte readLED = 13; //Блимає з кожним читанням даних

byte buttonPin = 2; 
int measureCount = 0; 


void setup()
{
  Serial.begin(115200); // ініціалізація послідовного зв'язку на 115200 біт на секунду:


  pinMode(pulseLED, OUTPUT);
  pinMode(readLED, OUTPUT);
  pinMode(buttonPin, INPUT_PULLUP); 
  tempSensor.begin();

  //Ініціалізація
  if (!particleSensor.begin(Wire, I2C_SPEED_FAST)) 
  {
    Serial.println(F("MAX30105 was not found. Please check wiring/power."));
    while (1);
  }


  byte ledBrightness = 60; // Дозволені значення: 0=Off to 255=50mA
  byte sampleAverage = 4; // Дозволені значення: 1, 2, 4, 8, 16, 32
  byte ledMode = 2; // Дозволені значення: = Red only, 2 = Red + IR, 3 = Red + IR + Green
  byte sampleRate = 100; // Дозволені значення: 50, 100, 200, 400, 800, 1000, 1600, 3200
  int pulseWidth = 411; // Дозволені значення: 69, 118, 215, 411
  int adcRange = 4096; // Дозволені значення: 2048, 4096, 8192, 16384


  particleSensor.setup(ledBrightness, sampleAverage, ledMode, sampleRate, pulseWidth, adcRange); //Завантажимо налаштування ↑ в датчик!
}


void loop()
{
  Serial.println(F("Приклади палець до датчика і натисни кнопку для початку."));
  while (digitalRead(buttonPin) == HIGH); // чекаємо натискання
  delay(50);
  while (digitalRead(buttonPin) == LOW);  // чекаємо відпускання
  delay(50);
  measureCount = 0; 
  spo2mid = 96;     
  Serial.println(F("Вимірювання почалось..."));

  bufferLength = 100; //довжина буфера 100 зберігає 4 секунди вибірок, що працюють зі швидкістю 25 sps


//прочитати перші 100 зразків і визначити діапазон сигналу
  for (byte i = 0 ; i < bufferLength ; i++)
  {
    while (particleSensor.available() == false) // чи є у нас нові дані?
      particleSensor.check(); //Перевіряємо датчик на наявність нових даних


    redBuffer[i] = particleSensor.getRed();
    irBuffer[i] = particleSensor.getIR();
    particleSensor.nextSample();// Ми закінчили з цим зразком, тому переходимо до наступного зразка


    Serial.print(F("red="));
    Serial.print(redBuffer[i], DEC);
    Serial.print(F(", ir="));
    Serial.println(irBuffer[i], DEC);
  }


//розрахувати частоту серцевих скорочень і SpO2 після перших 100 зразків (перші 4 секунди зразків)
  maxim_heart_rate_and_oxygen_saturation(irBuffer, bufferLength, redBuffer, &spo2, &validSPO2, &heartRate, &validHeartRate);


//Постійно беремо зразки з MAX30102. Частота серцевих скорочень і SpO2 обчислюються кожну 1 секунду
  while (1)
  {
//скидання перших 25 наборів семплів у пам'ять і переміщення останніх 75 наборів семплів угору
    for (byte i = 25; i < 100; i++)
    {
      redBuffer[i - 25] = redBuffer[i];
      irBuffer[i - 25] = irBuffer[i];
    }
//беремо 25 серій зразків перед обчисленням частоти серцевих скорочень.
    for (byte i = 75; i < 100; i++)
    {
      while (particleSensor.available() == false) // чи є у нас нові дані?
        particleSensor.check(); //Перевіряємо датчик на наявність нових даних


      digitalWrite(readLED, !digitalRead(readLED)); //Блимає вбудований світлодіод під час кожного зчитування даних


      redBuffer[i] = particleSensor.getRed();
      irBuffer[i] = particleSensor.getIR();
      particleSensor.nextSample(); // Ми закінчили з цим зразком, тому переходимо до наступного зразка


  //надсилаєм зразки та результат розрахунку до серійного монітору!
 Serial.print(F("SPO2 = "));
      Serial.print(spo2, DEC);
      Serial.print(F("    Середнє значення SPO2 = "));      
      spo2mid = (spo2mid+spo2)/2;
      Serial.print(spo2mid, DEC);
      Serial.println("");

      measureCount++;
    }


//Після збору 25 нових зразків перерахуєм HR і SP02
    maxim_heart_rate_and_oxygen_saturation(irBuffer, bufferLength, redBuffer, &spo2, &validSPO2, &heartRate, &validHeartRate);

    if (measureCount >= 100)
    {
      Serial.println(F("=== Вимірювання завершено ==="));
      Serial.print(F("Фінальне значення SPO2 = "));
      Serial.println(spo2mid, DEC);
      tempSensor.requestTemperatures();
      Serial.print(F("Температура = "));
      Serial.print(tempSensor.getTempCByIndex(0), 1);
      Serial.println(F(" C"));
      break; // повертаємось на початок loop() і чекаємо наступного натискання
    }
  }
}