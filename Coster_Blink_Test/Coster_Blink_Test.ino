void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
}

// 작은 불을 1초 켜고 1초 끄는 걸 계속 반복해
void loop() {
  digitalWrite(LED_BUILTIN, HIGH);
  delay(1000);

  digitalWrite(LED_BUILTIN, LOW);
  delay(1000);
}