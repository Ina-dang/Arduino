#include <HX711.h>

const int HX_DT = 3;   // 무게 측정값을 받는 핀
const int HX_SCK = 2;  // 측정값을 읽는 박자를 보내는 핀
const int BUZZER = 8;  // 부저를 켜고 끄는 핀

const long CUP_ON = 60000;        // 빈 코스터보다 이만큼 무거우면 컵이 있다고 판단
const long CUP_OFF = 45000;       // 이 값 이하로 내려가면 컵을 들었다고 판단
const long WEIGHT_CHANGE = 10000; // 이 정도 이상 달라지면 무게가 바뀌었다고 판단

const long STABLE_RANGE = 3000;           // 같은 무게로 보는 작은 흔들림 범위
const unsigned long STABLE_MS = 700;      // 컵을 내려놓고 숫자가 안정되기를 기다리는 시간
const unsigned long ALARM_DELAY_MS = 30UL * 60UL * 1000UL; // 30분

HX711 scale;

long zeroReading = 0;
bool zeroReady = false;

bool cupPresent = false;
bool timerStarted = false;
long referenceLoad = 0;         // 타이머를 시작했을 때의 컵 무게
unsigned long lastChangeMs = 0;

bool checkingStability = false;
long stableCandidate = 0;
unsigned long stableSinceMs = 0;

bool alarmRinging = false;
unsigned long alarmStartedMs = 0;

void setup() {
  pinMode(BUZZER, OUTPUT);
  digitalWrite(BUZZER, LOW);
  Serial.begin(9600);
  scale.begin(HX_DT, HX_SCK);
}

void loop() {
  if (!scale.wait_ready_timeout(1000)) {
    digitalWrite(BUZZER, LOW);
    alarmRinging = false;
    checkingStability = false;
    Serial.println("HX711의 응답이 없습니다.");
    return;
  }

  if (!zeroReady) {
    // 켤 때는 컵을 빼고 규조토 코스터만 올려둡니다.
    long total = 0;
    for (int i = 0; i < 10; i++) {
      if (!scale.wait_ready_timeout(1000)) {
        Serial.println("영점을 잡는 중 센서 응답이 끊겼어요.");
        return;
      }
      total += scale.read();
    }
    zeroReading = total / 10;
    zeroReady = true;
    Serial.println("Zero set. 컵을 올리세요.");
    return;
  }

  const long load = scale.read() - zeroReading;
  const unsigned long now = millis();

  if (cupPresent && load <= CUP_OFF) {
    cupPresent = false;
    alarmRinging = false;
    digitalWrite(BUZZER, LOW);
    Serial.println("컵을 들었어요. 소리를 멈춥니다.");
    // 타이머와 기준 무게는 기억해 둡니다.
  }

  if (!checkingStability || labs(load - stableCandidate) > STABLE_RANGE) {
    checkingStability = true;
    stableCandidate = load;
    stableSinceMs = now;
  }
  const bool weightStable = now - stableSinceMs >= STABLE_MS;

  if (!cupPresent && load >= CUP_ON && weightStable) {
    cupPresent = true;
    if (!timerStarted || labs(load - referenceLoad) >= WEIGHT_CHANGE) {
      timerStarted = true;
      referenceLoad = load;
      lastChangeMs = now;
      Serial.println("컵을 감지했어요. 타이머를 시작합니다.");
    } else {
      Serial.println("무게가 비슷해요. 기존 타이머를 이어갑니다.");
    }
  }

  if (cupPresent && weightStable && !alarmRinging &&
      labs(load - referenceLoad) >= WEIGHT_CHANGE) {
    referenceLoad = load;
    lastChangeMs = now;
    Serial.println("무게 변화 감지. 타이머를 다시 시작합니다.");
  }

  if (cupPresent && !alarmRinging && now - lastChangeMs >= ALARM_DELAY_MS) {
    alarmRinging = true;
    alarmStartedMs = now;
    Serial.println("물 마실 시간이에요!");
  }

  if (alarmRinging) {
    // 1.5초마다 짧게 두 번 울립니다.
    // delay() 없이 시간을 확인해서, 소리가 나는 중에도 컵을 들었는지 확인합니다.
    const unsigned long phase = (now - alarmStartedMs) % 1500UL;
    const bool beepOn = phase < 150 || (phase >= 300 && phase < 450);
    digitalWrite(BUZZER, beepOn ? HIGH : LOW);
  }
}