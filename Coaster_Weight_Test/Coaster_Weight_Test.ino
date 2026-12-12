#include <HX711.h>

HX711 scale;

void setup(){
  Serial.begin(9600);
  scale.begin(3,2); // DT는 3번, SCK는 2번
}

void loop(){
  if (scale.wait_ready_timeout(1000)) {
    Serial.println(scale.read());
  } else {
    Serial.println("HX711 not responding");
  }

  delay(300);
}

