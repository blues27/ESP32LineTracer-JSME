#include <Arduino.h>
#include "TB6612FNG_XCR.h"

// ─── ピン定義 ───────────────────────────
#define LED_R1    4
#define LED_G1    2
#define LED_B1    12

#define LED_USR   15

#define SW_PIN2   14
#define SW_PIN1   27

#define IR_O1     33   // 右外：マーカー用（未使用）
#define IR_O2     32   // 右中：ライントレース用
#define IR_O3     35   // 右内：ライントレース用
#define IR_O4     34   // 左内：ライントレース用
#define IR_O5     39   // 左中：ライントレース用
#define IR_O6     36   // 左外：マーカー用（未使用）

#define BEEP_PWM  13

#define BIN2_PIN  16
#define BIN1_PIN  19
#define PWMB_PIN  18

#define AIN2_PIN  25
#define AIN1_PIN  23
#define PWMA_PIN  26

#define STBY_PIN  17

// ─── 速度定義 ───────────────────────────
#define SPD_FAST    80  // 高速
#define SPD_MID     55  // 中速
#define SPD_SLOW    25  // 低速
#define SPD_REV    -35  // 逆進
#define SPD_SEARCH  40  // 迷走中

// ─── 状態定義（enumは必ずここで宣言）──────
// センサ配置：
//   [O1]    [O2] [O3] | [O4] [O5]    [O6]
//  マーカ   右中  右内   左内  左中   マーカ
//  (未使用) ←ライントレース用→      (未使用)
//
enum LineState {
    ST_LOST        = 0,  // 全白：ライン見失い
    ST_CENTER      = 1,  // O3+O4黒：中央
    ST_INNER_LEFT  = 2,  // O3のみ黒：少し左寄り
    ST_INNER_RIGHT = 3,  // O4のみ黒：少し右寄り
    ST_MID_LEFT    = 4,  // O2+O3黒：中程度左寄り
    ST_MID_RIGHT   = 5,  // O4+O5黒：中程度右寄り
    ST_LARGE_LEFT  = 6,  // O2のみ黒：大きく左寄り
    ST_LARGE_RIGHT = 7,  // O5のみ黒：大きく右寄り
    ST_FULL_LINE   = 8,  // 全黒：スタート/ゴール線
};

// ─── グローバル変数 ─────────────────────
int8_t    lastTurnDir  = 0;
LineState currentState = ST_LOST;
LineState prevState    = ST_LOST;
uint8_t   ir_sensor;
uint8_t   sw_status;

// ─── インスタンス ────────────────────────
TB6612FNG_XCR leftMotor;
TB6612FNG_XCR rightMotor;

// ─── LED制御 ─────────────────────────────
void led_full_color(uint8_t lednum) {
    digitalWrite(LED_R1, (lednum & 0x04) ? HIGH : LOW);
    digitalWrite(LED_G1, (lednum & 0x02) ? HIGH : LOW);
    digitalWrite(LED_B1, (lednum & 0x01) ? HIGH : LOW);
}

// ─── スイッチ読み取り ────────────────────
void switch_read(uint8_t *sw) {
    uint8_t tmp = 0;
    if (digitalRead(SW_PIN1) == 1) tmp |= 0x01;
    if (digitalRead(SW_PIN2) == 1) tmp |= 0x02;
    *sw = tmp;
}

// ─── センサ読み取り（全6チャンネル）───────
void sensor_read(uint8_t *ir_status) {
    uint8_t tmp = 0;
    if (digitalRead(IR_O1) == 1) tmp |= 0x01;
    if (digitalRead(IR_O2) == 1) tmp |= 0x02;
    if (digitalRead(IR_O3) == 1) tmp |= 0x04;
    if (digitalRead(IR_O4) == 1) tmp |= 0x08;
    if (digitalRead(IR_O5) == 1) tmp |= 0x10;
    if (digitalRead(IR_O6) == 1) tmp |= 0x20;
    *ir_status = tmp;
}

// ─── センサパターン → 状態変換 ──────────
LineState detectState(bool s2, bool s3, bool s4, bool s5) {
    if (!s2 && !s3 && !s4 && !s5) return ST_LOST;
    if ( s2 &&  s3 &&  s4 &&  s5) return ST_FULL_LINE;
    if (s3 && s4)                  return ST_CENTER;       // 内側2つ黒→中央（最優先）
    if (s2 &&  s3 && !s4)         return ST_MID_LEFT;
    if (!s3 && s4 &&  s5)         return ST_MID_RIGHT;
    if (s3 && !s4 && !s2)         return ST_INNER_LEFT;
    if (!s3 && s4 && !s5)         return ST_INNER_RIGHT;
    if (s2 && !s3)                 return ST_LARGE_LEFT;
    if (!s4 && s5)                 return ST_LARGE_RIGHT;
    return prevState;                                       // 想定外→前状態維持
}

// ─── 状態 → モーター制御 ────────────────
void executeState(LineState state) {
    switch (state) {
        case ST_CENTER:
            leftMotor.write(SPD_FAST);
            rightMotor.write(SPD_FAST);
            lastTurnDir = 0;
            led_full_color(0b010);   // 緑
            break;
        case ST_INNER_LEFT:
            leftMotor.write(SPD_SLOW);
            rightMotor.write(SPD_FAST);
            lastTurnDir = -1;
            led_full_color(0b011);   // シアン
            break;
        case ST_INNER_RIGHT:
            leftMotor.write(SPD_FAST);
            rightMotor.write(SPD_SLOW);
            lastTurnDir = 1;
            led_full_color(0b011);   // シアン
            break;
        case ST_MID_LEFT:
            leftMotor.write(0);
            rightMotor.write(SPD_MID);
            lastTurnDir = -1;
            led_full_color(0b110);   // 黄
            break;
        case ST_MID_RIGHT:
            leftMotor.write(SPD_MID);
            rightMotor.write(0);
            lastTurnDir = 1;
            led_full_color(0b110);   // 黄
            break;
        case ST_LARGE_LEFT:
            leftMotor.write(SPD_REV);
            rightMotor.write(SPD_MID);
            lastTurnDir = -1;
            led_full_color(0b100);   // 赤
            break;
        case ST_LARGE_RIGHT:
            leftMotor.write(SPD_MID);
            rightMotor.write(SPD_REV);
            lastTurnDir = 1;
            led_full_color(0b100);   // 赤
            break;
        case ST_FULL_LINE:
            leftMotor.write(SPD_FAST);
            rightMotor.write(SPD_FAST);
            led_full_color(0b111);   // 白
            break;
        case ST_LOST:
        default:
            if (lastTurnDir > 0) {
                leftMotor.write(SPD_SEARCH);
                rightMotor.write(-SPD_SEARCH);
            } else if (lastTurnDir < 0) {
                leftMotor.write(-SPD_SEARCH);
                rightMotor.write(SPD_SEARCH);
            } else {
                leftMotor.write(SPD_SLOW);
                rightMotor.write(SPD_SLOW);
            }
            led_full_color(0b001);   // 青
            break;
    }
}

// ─── ライントレース メイン ───────────────
void lineTrace() {
    bool s2 = (digitalRead(IR_O2) == 1);
    bool s3 = (digitalRead(IR_O3) == 1);
    bool s4 = (digitalRead(IR_O4) == 1);
    bool s5 = (digitalRead(IR_O5) == 1);

    prevState    = currentState;
    currentState = detectState(s2, s3, s4, s5);
    executeState(currentState);
}

// ─── setup ──────────────────────────────
void setup() {
    Serial.begin(115200);

    pinMode(BEEP_PWM, OUTPUT);
    pinMode(LED_R1, OUTPUT);
    pinMode(LED_G1, OUTPUT);
    pinMode(LED_B1, OUTPUT);
    led_full_color(0b111);   // 起動時：白

    pinMode(IR_O1, INPUT);
    pinMode(IR_O2, INPUT);
    pinMode(IR_O3, INPUT);
    pinMode(IR_O4, INPUT);
    pinMode(IR_O5, INPUT);
    pinMode(IR_O6, INPUT);

    pinMode(SW_PIN1, INPUT_PULLUP);
    pinMode(SW_PIN2, INPUT_PULLUP);

    for (int i = 0; i < 50; i++) {
        digitalWrite(BEEP_PWM, HIGH);
        delay(10);
        digitalWrite(BEEP_PWM, LOW);
        delay(10);
    }

    leftMotor.attach(PWMA_PIN, AIN1_PIN, AIN2_PIN, "Left");
    rightMotor.attach(PWMB_PIN, BIN1_PIN, BIN2_PIN, "Right");
    leftMotor.setStandbyPin(STBY_PIN);
    rightMotor.setStandbyPin(STBY_PIN);
    rightMotor.invert(true);
}

// ─── loop ───────────────────────────────
void loop() {
    sensor_read(&ir_sensor);
    switch_read(&sw_status);
    Serial.printf("S2=%d S3=%d S4=%d S5=%d ST=%d lastDir=%d\n\r",
        digitalRead(IR_O2), digitalRead(IR_O3),
        digitalRead(IR_O4), digitalRead(IR_O5),
        (int)currentState, lastTurnDir);

    lineTrace();
    delay(10);
}
