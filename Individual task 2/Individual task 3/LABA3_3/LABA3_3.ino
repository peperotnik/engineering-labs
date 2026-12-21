// код написаний для одного датчика ds18b20
#include <OneWire.h>
#include <DallasTemperature.h>

OneWire oneWire(2);
DallasTemperature sensors(&oneWire);

float sum = 0;

void setup() 
{
  Serial.begin(9600);
  sensors.begin();
  Serial.println("Вимірювання 2 хвилини, довго~~~(❁´◡`❁)(┬┬﹏┬┬):P○( ＾皿＾)っ Hehehe…");
  for (int i = 0; i < 120; i++) 
  {
    sensors.requestTemperatures();
    sum += sensors.getTempCByIndex(0); 
    delay(1000);
  }
  float t = sum / 120;
  float rr = abs(t - 36.6) / 36.6 * 100;

  Serial.print("Температура: ");
  Serial.print(t);
  Serial.print(" C, похибка ");
  Serial.print(rr);
  Serial.println(" %");
}

void loop() {
}