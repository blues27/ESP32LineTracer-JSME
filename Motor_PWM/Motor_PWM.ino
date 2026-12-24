
/*
 * ライントレースロボット
 * 実習09：PWMの数字を変えてみよう
 *
 * 左右のモーターを2秒間回して、3秒間止める
 */

#include <Arduino.h>
#include "TB6612FNG_XCR.h"

// モータードライバの端子番号
#define PWMA_PIN  26
#define AIN1_PIN  23
#define AIN2_PIN  25

#define PWMB_PIN  18
#define BIN1_PIN  19
#define BIN2_PIN  16

#define STBY_PIN  17

// ★ ここを変えてみよう！ ★
int leftSpeed  = 60;  // 左モーターの速さ
int rightSpeed = 60;  // 右モーターの速さ

// モーターの準備
TB6612FNG_XCR leftMotor;
TB6612FNG_XCR rightMotor;

void setup() {
  // 左右のモーターを設定
  leftMotor.attach(
    PWMA_PIN, AIN1_PIN, AIN2_PIN, "Left"
  );

  rightMotor.attach(
    PWMB_PIN, BIN1_PIN, BIN2_PIN, "Right"
  );

  // スタンバイ端子
  leftMotor.setStandbyPin(STBY_PIN);
  rightMotor.setStandbyPin(STBY_PIN);

  // 右モーターの回転方向を反転
  rightMotor.invert(true);

  // 最初は停止
  leftMotor.stop();
  rightMotor.stop();
}

void loop() {
  // 左右のモーターを回す
  leftMotor.write(leftSpeed);
  rightMotor.write(rightSpeed);

  delay(2000);  // 2秒間回す

  // 左右のモーターを止める
  leftMotor.stop();
  rightMotor.stop();

  delay(3000);  // 3秒間止める
}

