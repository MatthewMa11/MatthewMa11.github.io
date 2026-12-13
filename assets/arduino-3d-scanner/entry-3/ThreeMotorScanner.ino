#include <Arduino.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

// Scanner Studio V2: Uno + Sharp GP2Y0A21YK0F + three A4988 drivers.
const byte SENSOR_PIN=A0;
const byte PAN_STEP_PIN=2, PAN_DIR_PIN=3;
const byte TILT_STEP_PIN=4, TILT_DIR_PIN=5;
const byte PLATE_STEP_PIN=6, PLATE_DIR_PIN=7;
const byte ENABLE_PIN=8; // All three A4988 ENABLE inputs. LOW enables.

// CHECK: pulses/rev = full steps/rev * physical microsteps * gear ratio.
// Defaults: 200-step motors, full-step, direct drive. For 1/16 use 3200.
// These numbers must match each driver's physical MS1/MS2/MS3 settings.
const float PAN_PULSES_PER_REV=200.0, TILT_PULSES_PER_REV=200.0, PLATE_PULSES_PER_REV=200.0;
const bool PAN_REVERSED=false, TILT_REVERSED=false, PLATE_REVERSED=false;
const unsigned int STEP_INTERVAL_US=10000;
const unsigned long SETTLE_MS=150, HOST_TIMEOUT_MS=8000;
const float ADC_REFERENCE_V=5.0;
// Initial approximation: calibrate with a ruler before reconstruction.
const float DISTANCE_K=27.86, DISTANCE_EXPONENT=-1.15;

int panMin=0,panMax=150,panStep=5,tiltMin=-30,tiltMax=30,tiltStep=10,plateStep=15;
long panPosition=0,tiltPosition=0,platePosition=0;
bool busy=false,stopRequested=false,zeroed=false,startPending=false,homePending=false;
unsigned long lastHost=0;
char commandBuffer[96]; byte commandLength=0; bool commandOverflow=false;

void configureMotor(byte stepPin,byte dirPin) {
  digitalWrite(stepPin,LOW);digitalWrite(dirPin,LOW);
  pinMode(stepPin,OUTPUT);pinMode(dirPin,OUTPUT);
}
void reportState() {
  Serial.println(F("#READY,2"));
  Serial.print(F("#STATE,"));Serial.print(busy?F("busy"):F("idle"));
  Serial.print(',');Serial.println(zeroed?1:0);
}
void handleCommand(char *command) {
  if(strcmp(command,"P")==0){Serial.println(F("#PONG"));return;}
  if(strcmp(command,"Q")==0){reportState();return;}
  if(strcmp(command,"X")==0||strcmp(command,"x")==0){
    stopRequested=true;startPending=false;homePending=false;
    Serial.println(F("#STOP_REQUESTED"));return;
  }
  if(busy){Serial.println(F("#ERROR,busy"));return;}
  if(strcmp(command,"Z")==0){
    // User physically aligned the axes; this does not seek home.
    panPosition=0;tiltPosition=0;platePosition=0;zeroed=true;
    Serial.println(F("#ZEROED"));return;
  }
  if(strcmp(command,"S")==0||strcmp(command,"s")==0){
    if(!zeroed){Serial.println(F("#ERROR,manual_zero_required"));return;}
    startPending=true;return;
  }
  if(strcmp(command,"H")==0){
    if(!zeroed){Serial.println(F("#ERROR,manual_zero_required"));return;}
    homePending=true;return;
  }
  if(strncmp(command,"C,",2)==0){
    long v[7];char *token=strtok(command+2,",");
    for(byte i=0;i<7;i++){
      if(!token){Serial.println(F("#ERROR,bad_config"));return;}
      char *end;v[i]=strtol(token,&end,10);
      if(*token=='\0'||*end!='\0'||v[i]<-360||v[i]>360){Serial.println(F("#ERROR,bad_config"));return;}
      token=strtok(NULL,",");
    }
    if(token||v[0]<0||v[1]>150||v[0]>v[1]||v[2]<1||v[2]>30||v[3]<-60||v[4]>60||v[3]>v[4]||v[5]<1||v[5]>30||v[6]<1||v[6]>90){
      Serial.println(F("#ERROR,config_out_of_bounds"));return;
    }
    panMin=v[0];panMax=v[1];panStep=v[2];tiltMin=v[3];tiltMax=v[4];tiltStep=v[5];plateStep=v[6];
    Serial.println(F("#CONFIG_OK"));return;
  }
  Serial.println(F("#ERROR,unknown_command"));
}
void serviceHost() {
  while(Serial.available()>0){
    char c=Serial.read();lastHost=millis();
    if(c=='\r')continue;
    if(c=='\n'){
      if(commandOverflow)Serial.println(F("#ERROR,command_too_long"));
      else if(commandLength){commandBuffer[commandLength]='\0';handleCommand(commandBuffer);}
      commandLength=0;commandOverflow=false;
    }else if(!commandOverflow){
      if(commandLength<sizeof(commandBuffer)-1)commandBuffer[commandLength++]=c;
      else commandOverflow=true;
    }
  }
  if(busy&&!stopRequested&&millis()-lastHost>HOST_TIMEOUT_MS){
    stopRequested=true;Serial.println(F("#ERROR,heartbeat_lost"));
  }
}
bool waitResponsive(unsigned long duration) {
  unsigned long started=millis();
  while(millis()-started<duration){serviceHost();if(stopRequested)return false;delay(1);}
  return !stopRequested;
}
bool moveToAngle(byte stepPin,byte dirPin,long &position,float angle,float pulsesPerRev,bool reversed) {
  long target=lroundf(angle*pulsesPerRev/360.0);
  if(target==position)return !stopRequested;
  bool forward=target>position;
  digitalWrite(dirPin,(forward!=reversed)?HIGH:LOW);delayMicroseconds(5);
  while(position!=target){
    serviceHost();if(stopRequested)return false;
    digitalWrite(stepPin,HIGH);delayMicroseconds(5);digitalWrite(stepPin,LOW);
    position+=forward?1:-1;delayMicroseconds(STEP_INTERVAL_US-5);
  }
  return true;
}
bool movePan(float a){return moveToAngle(PAN_STEP_PIN,PAN_DIR_PIN,panPosition,a,PAN_PULSES_PER_REV,PAN_REVERSED);}
bool moveTilt(float a){return moveToAngle(TILT_STEP_PIN,TILT_DIR_PIN,tiltPosition,a,TILT_PULSES_PER_REV,TILT_REVERSED);}
bool movePlate(float a){return moveToAngle(PLATE_STEP_PIN,PLATE_DIR_PIN,platePosition,a,PLATE_PULSES_PER_REV,PLATE_REVERSED);}
bool printMeasurement() {
  if(!waitResponsive(SETTLE_MS))return false;
  unsigned long sum=0;
  for(byte i=0;i<3;i++){if(i&&!waitResponsive(50))return false;sum+=analogRead(SENSOR_PIN);}
  float adc=sum/3.0,voltage=adc*ADC_REFERENCE_V/1023.0;
  float distance=voltage>0?DISTANCE_K*powf(voltage,DISTANCE_EXPONENT):-1;
  if(stopRequested)return false;
  Serial.print(platePosition*360.0/PLATE_PULSES_PER_REV,2);Serial.print(',');
  Serial.print(panPosition*360.0/PAN_PULSES_PER_REV,2);Serial.print(',');
  Serial.print(tiltPosition*360.0/TILT_PULSES_PER_REV,2);Serial.print(',');
  if(distance<10||distance>80)Serial.print(F("OUT_OF_RANGE"));else Serial.print(distance,2);
  Serial.print(',');Serial.println(adc,2);return true;
}
bool returnHome(){return movePan(0)&&moveTilt(0)&&movePlate(0);}
void runScan() {
  busy=true;stopRequested=false;lastHost=millis();
  unsigned long total=(unsigned long)((panMax-panMin)/panStep+1)*((tiltMax-tiltMin)/tiltStep+1)*((359/plateStep)+1),completed=0;
  Serial.print(F("#SCAN_START,"));Serial.println(total);
  Serial.println(F("plate_deg,pan_deg,tilt_deg,distance_cm,adc"));
  for(int plate=0;plate<360&&!stopRequested;plate+=plateStep){
    if(!movePan(panMin)||!moveTilt(0)||!movePlate(plate))break;
    bool forward=true;
    for(int tilt=tiltMin;tilt<=tiltMax&&!stopRequested;tilt+=tiltStep){
      if(!moveTilt(tilt))break;
      int intervals=(panMax-panMin)/panStep;
      for(int index=0;index<=intervals&&!stopRequested;index++){
        int pan=panMin+(forward?index:intervals-index)*panStep;
        if(!movePan(pan)||!printMeasurement())break;
        completed++;
        if(completed%20==0||completed==total){Serial.print(F("#PROGRESS,"));Serial.print(completed);Serial.print(',');Serial.println(total);}
      }
      forward=!forward;
    }
  }
  if(!stopRequested){Serial.println(F("#RETURNING"));returnHome();}
  if(stopRequested){Serial.print(F("#SCAN_STOPPED,"));Serial.println(completed);}
  else Serial.println(F("#SCAN_COMPLETE"));
  busy=false;startPending=false;homePending=false;
  // Keep holding torque. Stopping never triggers automatic return motion.
}
void setup() {
  digitalWrite(ENABLE_PIN,HIGH);pinMode(ENABLE_PIN,OUTPUT);
  configureMotor(PAN_STEP_PIN,PAN_DIR_PIN);configureMotor(TILT_STEP_PIN,TILT_DIR_PIN);configureMotor(PLATE_STEP_PIN,PLATE_DIR_PIN);
  pinMode(SENSOR_PIN,INPUT);analogReference(DEFAULT);Serial.begin(115200);
  digitalWrite(ENABLE_PIN,LOW);delay(500);lastHost=millis();reportState();
}
void loop() {
  serviceHost();
  if(startPending){startPending=false;runScan();}
  else if(homePending){
    homePending=false;busy=true;stopRequested=false;lastHost=millis();Serial.println(F("#HOMING"));
    bool ok=returnHome();busy=false;Serial.println(ok?F("#HOMED"):F("#SCAN_STOPPED"));
  }
}
