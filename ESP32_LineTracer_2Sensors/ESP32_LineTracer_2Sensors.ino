#include <Arduino.h>
#include <Wire.h>
#include "TB6612FNG_XCR.h"

#define LED_R1  4
#define LED_G1  2
#define LED_B1  12

#define LED_USR 15

#define SW_PIN2 14
#define SW_PIN1 27

#define IR_O1   33
#define IR_O2   32
#define IR_O3   35
#define IR_O4   34
#define IR_O5   39
#define IR_O6   36

#define BEEP_PWM  13

#define BIN2_PIN  16
#define BIN1_PIN  19
#define PWMB_PIN  18

#define AIN2_PIN  25
#define AIN1_PIN  23
#define PWMA_PIN  26

#define STBY_PIN  17

TB6612FNG_XCR leftMotor;
TB6612FNG_XCR rightMotor;

void setup() {

  Serial.begin(115200);

  pinMode(BEEP_PWM,OUTPUT);  

  pinMode(LED_R1, OUTPUT);
  pinMode(LED_G1, OUTPUT);
  pinMode(LED_B1, OUTPUT);
  digitalWrite(LED_R1, HIGH);
  digitalWrite(LED_G1, HIGH);
  digitalWrite(LED_B1, HIGH);

  pinMode(IR_O1, INPUT);
  pinMode(IR_O2, INPUT);
  pinMode(IR_O3, INPUT);
  pinMode(IR_O4, INPUT);
  pinMode(IR_O5, INPUT);
  pinMode(IR_O6, INPUT);

  pinMode(SW_PIN1, INPUT_PULLUP);
  pinMode(SW_PIN2, INPUT_PULLUP);

  // 10mS間隔の音を鳴らす
  for (int i=0; i<50; i++) {
    digitalWrite(BEEP_PWM,HIGH);
    delay(10);
    digitalWrite(BEEP_PWM,LOW);
    delay(10);
  }

  pinMode(LED_R1, OUTPUT);
  
  leftMotor.attach(PWMA_PIN, AIN1_PIN, AIN2_PIN, "Left");
  rightMotor.attach(PWMB_PIN, BIN1_PIN, BIN2_PIN, "Right");

  leftMotor.setStandbyPin(STBY_PIN);
  rightMotor.setStandbyPin(STBY_PIN);

  rightMotor.invert(true);

}

void led_full_color(uint8_t lednum){
  if((lednum & 0x04) == 0x04 ){
    digitalWrite(LED_R1, HIGH); 
  }else{
    digitalWrite(LED_R1, LOW);  
  }

  if((lednum & 0x02) == 0x02 ){
    digitalWrite(LED_G1, HIGH); 
  }else{
    digitalWrite(LED_G1, LOW);  
  }

  if((lednum & 0x01) == 0x01 ){
    digitalWrite(LED_B1, HIGH); 
  }else{
    digitalWrite(LED_B1, LOW);  
  }
}

void switch_read(uint8_t *sw_status){
  uint8_t tmp_sw = 0 ;

  if(digitalRead(SW_PIN1)==1){
    tmp_sw |= 0x01 ;
  }
  if(digitalRead(SW_PIN2)==1){
    tmp_sw |= 0x02 ;
  }
  *sw_status = tmp_sw;
}

void sensor_read(uint8_t *ir_status){
  uint8_t tmp_ir = 0 ;

  if(digitalRead(IR_O1)==1){
    tmp_ir |= 0x01 ;
  }
  if(digitalRead(IR_O2)==1){
    tmp_ir |= 0x02 ;
  }
  if(digitalRead(IR_O3)==1){
    tmp_ir |= 0x04 ;
  }
  if(digitalRead(IR_O4)==1){
    tmp_ir |= 0x08 ;
  }
  if(digitalRead(IR_O5)==1){
    tmp_ir |= 0x10 ;
  }
  if(digitalRead(IR_O6)==1){
    tmp_ir |= 0x20 ;
  }
  *ir_status = tmp_ir ;
}

uint8_t ir_sensor ;  
uint8_t sw_status ;  
uint8_t cnt=0;

#define MOTR_VAL  60
#define MOTL_VAL  60

void forward() {
    leftMotor.write(MOTL_VAL);
    rightMotor.write(MOTR_VAL);
}

void turnLeft() {
    leftMotor.write(MOTL_VAL/2);
    rightMotor.write(MOTR_VAL);
}

void turnRight() {
    leftMotor.write(MOTL_VAL);
    rightMotor.write(MOTR_VAL/2);
}

void stopMotors() {
    leftMotor.stop();
    rightMotor.stop();
}

void loop() {
  char str[32];
  sensor_read(&ir_sensor);
  switch_read(&sw_status);
  Serial.printf("cnt= %d ir_sensor = %02x switch = %01x \n\r"
  ,cnt%8,ir_sensor,sw_status);

  led_full_color(0);
  cnt++;

  if(digitalRead(IR_O4)==1 && digitalRead(IR_O3)==1){
    forward();
  }else{
    if(digitalRead(IR_O4)==1 && digitalRead(IR_O3)==0){
        turnRight();
    }else{
      if(digitalRead(IR_O4)==0 && digitalRead(IR_O3)==1){
        turnLeft();
      }else{
        forward();
      }
    }
  } 

  delay(20);
}
