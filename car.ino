 const int in1=26;
 const int in2 =27;
 const int ena=14;
 //right motor legs A//

 const int in3=25;
 const int in4=33;
 const int enb=32;
 //left motor legs B//

//speed settgs//
 const int pwmFreq=30000;
 const int pwmRes=8; 
 const int leftchannel=0;
 const int rightchannel=1;
 //function to help in moving of the two motors//
 void drivemotors(int leftspeed,int rightspeed){
  leftspeed=constrain(leftspeed,-255,255);
  rightspeed=constrain(rightspeed,-255,255);

  //control in the movement of left control//
  if(leftspeed>0){
    digitalWrite(in1,LOW);
    digitalWrite(in2,HIGH);
    ledcWrite(leftchannel,leftspeed);}
  else if(leftspeed<0){
    digitalWrite(in1,HIGH);
    digitalWrite(in2,LOW);
    ledcWrite(leftchannel,-leftspeed);}
    else{
      digitalWrite(in1,LOW);
      digitalWrite(in2,LOW);
      ledcWrite(leftchannel,0);}
    
    //control of movement of right motor//
    if(rightspeed>0){
      digitalWrite(in3,HIGH);
      digitalWrite(in4,LOW);
      ledcWrite(rightchannel,rightspeed);
    }
    else if(rightspeed<0){
      digitalWrite(in3,LOW);
      digitalWrite(in4,HIGH);
      ledcWrite(rightchannel,-rightspeed);
    }
    else{
      digitalWrite(in3,LOW);
      digitalWrite(in4,LOW);
      ledcWrite(rightchannel,0);
    }
    
  
    
  

 
 
 
 
 
 
 void setup() {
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

void loop() {
  //go ahead//
  drivemotors(180,180);
  delay(2000);

  //to right//
  drivemotors(180,-180);
  delay(1000);

  //to left//
  drivemotors(-180,180);
  delay(1000);

  //backwards//
  drivemotors(-180,-180);
  delay(2000);

  drivemotors(0,0);
  delay(2000);

}
