#include"motors.h"

 void initMotors() {
  pinMode(in1,OUTPUT);
  pinMode(in2,OUTPUT);
  pinMode(ena,OUTPUT);

  pinMode(in3,OUTPUT);
  pinMode(in4,OUTPUT);
  pinMode(enb,OUTPUT);

  ledcSetup(leftchannel,pwmFreq,pwmRes);
  ledcAttachPin(ena,leftchannel);
  ledcSetup(rightchannel,pwmFreq,pwmRes);
  ledcAttachPin(enb,rightchannel);
 }
  static void setLeftMotor(int speed){
    speed=constrain(speed,-255,255);
  if(speed>0){
    digitalWrite(in1,LOW);
    digitalWrite(in2,HIGH);
    ledcWrite(leftchannel,speed);
  }else if(speed<0){
    digitalWrite(in1,HIGH);
    digitalWrite(in2,LOW);
    ledcWrite(leftchannel,-speed);
  }else{
      digitalWrite(in1,LOW);
      digitalWrite(in2,LOW);
      ledcWrite(leftchannel,0);
  }
  }


  static void setRightMotor(int speed){
    speed=constrain(speed,-255,255);
    if(speed>0){
      digitalWrite(in3,HIGH);
      digitalWrite(in4,LOW);
      ledcWrite(rightchannel,speed);
    }else if(speed<0){
      digitalWrite(in3,LOW);
      digitalWrite(in4,HIGH);
      ledcWrite(rightchannel,-speed);
    }else{
      digitalWrite(in3,LOW);
      digitalWrite(in4,LOW);
      ledcWrite(rightchannel,0);
    }
  }
  void goAhead(int speed){
    speed=constrain(speed,0,255);
    setLeftMotor(speed);
    setRightMotor(speed);
  }
  void goBack(int speed){
    speed=constrain(speed,0,255);
    setLeftMotor(-speed);
    setRightMotor(-speed);
  }
  void goLeft(int speed){
    speed=constrain(speed,0,255);
    setLeftMotor(-speed);
    setRightMotor(speed);
  }  
  void goRight(int speed){
    speed=constrain(speed,0,255);
    setLeftMotor(speed);
    setRightMotor(-speed);
  }
  void stopMotors(){
    setLeftMotor(0);
    setRightMotor(0);
  } 