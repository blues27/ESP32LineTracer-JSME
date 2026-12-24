
/*
 * ライントレースロボット
 * 実習1：LEDを点滅させよう（Lチカ）
 */

const int LED_PIN = 15;  // LED制御用GPIO
const int LED_R_PIN = 4;  // LED_R制御用GPIO
const int LED_G_PIN = 2;  // LED_G制御用GPIO
const int LED_B_PIN = 12;  // LED_B制御用GPIO

void setup() {
  // LEDの端子を出力に設定
  pinMode(LED_PIN, OUTPUT);
  pinMode(LED_R_PIN, OUTPUT);
  pinMode(LED_G_PIN, OUTPUT);
  pinMode(LED_B_PIN, OUTPUT);
}

void loop() {
  // LEDを点灯
  digitalWrite(LED_PIN, HIGH);

  // 500ミリ秒待つ
  delay(500);

  // LEDを消灯
  digitalWrite(LED_PIN, LOW);

  // 500ミリ秒待つ
  delay(500);
}
