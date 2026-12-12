#include <HX711.h>

const int HX_DT = 3;
const int HX_SCK = 2;
const int BUZZER = 8;

const unsigned long ALARM_DELAY_MS = 30UL * 1000UL;
const long CHANGE_THRESHOLD = 1500; // 그램이 아닌 센서 값의 차이

HX711 scale;

bool haveReference = false;
bool timerRunning = false;
long referenceReading = 0;
unsigned long lastChangeMs = 0;

void setup() {
  pinMode(BUZZER, OUTPUT);
  digitalWrite(BUZZER, LOW);
  Serial.begin(9600);
  scale.begin(HX_DT, HX_SCK);
}

void loop(){
  if (!scale.wait_ready_timeout(1000)) {
    haveReference = false;
    timerRunning = false;
    Serial.println("HX711 not responding");
    return;
  }

  long reading = scale.read();
  unsigned long now = millis();

  Serial.print("Raw: ");
  Serial.println(reading);

  if (!haveReference) {
    referenceReading = reading;
    haveReference = true;
  }

  if (labs(reading - referenceReading) >= CHANGE_THRESHOLD) {
    referenceReading = reading;
    lastChangeMs = now;
    timerRunning = true;
    Serial.println("Timer restarted");
  }

  if (timerRunning && now - lastChangeMs >= ALARM_DELAY_MS) {
    timerRunning = false;
    Serial.println("Alarm");

    digitalWrite(BUZZER, HIGH);
    delay(150);
    digitalWrite(BUZZER, LOW);
    delay(150);
    digitalWrite(BUZZER, HIGH);
    delay(150);
    digitalWrite(BUZZER, LOW);
    delay(150);
  }

  delay(100);
}

