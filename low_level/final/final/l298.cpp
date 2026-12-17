#include "l298.h"


L298::L298(){
    EN = 0;
    IN1 = 0;
    IN2 = 0;
}

void L298::init(uint8_t EN,uint8_t IN1,uint8_t IN2){
    this->EN = EN;
    this->IN1 = IN1;
    this->IN2 = IN2;
    pinMode(EN,OUTPUT);
    pinMode(IN1,OUTPUT);
    pinMode(IN2,OUTPUT);
}

void L298::move(float speed){
    //putting constarns for speed
    speed = constrain(speed , -255 , 255);
    
    if (speed>0){
        analogWrite(EN,speed);
        digitalWrite(IN1,LOW);
        digitalWrite(IN2,HIGH);
    }
    else if(speed<0){
        analogWrite(EN,-speed);
        digitalWrite(IN1,HIGH);
        digitalWrite(IN2,LOW);
    }
    else{
        digitalWrite(EN,LOW);
        digitalWrite(IN1,LOW);
        digitalWrite(IN2,LOW);
    }
}

void L298::stop(){
//    Serial.println("Stopping");
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, LOW);
    analogWrite(EN, 0);
}
