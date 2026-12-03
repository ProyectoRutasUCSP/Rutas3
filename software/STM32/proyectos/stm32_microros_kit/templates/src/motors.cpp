#include "motors.h"
#include "hardware_config.h"
#include <math.h>
namespace motors {
static float requested[2]={0,0};
static bool enabled[2]={false,false};
static uint32_t last_command[2]={0,0};
// Safety: electrical polarity/voltage of EL, ZF, VR has not been validated.
// This firmware does NOT energize the motor controller unless the build flag
// MOTOR_OUTPUTS_ENABLED is explicitly changed after bench testing.
void stopAll(){
  for(uint8_t i=0;i<2;i++){
    requested[i]=0; enabled[i]=false;
#if MOTOR_OUTPUTS_ENABLED
    analogWrite(M_PWM[i],0);
    // EL direction/active polarity must be validated for the exact JYQD board.
#endif
  }
}
void begin(){
#if MOTOR_OUTPUTS_ENABLED
  for(uint8_t i=0;i<2;i++){
    pinMode(M_PWM[i],OUTPUT); pinMode(M_ENABLE[i],OUTPUT); pinMode(M_DIR[i],OUTPUT);
    analogWrite(M_PWM[i],0);
  }
#endif
  stopAll();
}
void commandSpeed(uint8_t i,float duty){
  if(i>1 || !isfinite(duty)) return;
  requested[i]=constrain(duty,-1.0f,1.0f);
  last_command[i]=millis();
}
void commandEnable(uint8_t i,bool value){
  if(i>1)return;
  enabled[i]=value;
  last_command[i]=millis();
}
void tick(){
  for(uint8_t i=0;i<2;i++){
    if(millis()-last_command[i]>MOTOR_WATCHDOG_MS){enabled[i]=false;requested[i]=0;}
#if MOTOR_OUTPUTS_ENABLED
    // Deliberately do not drive EL/ZF until exact controller logic is verified.
    // Add tested direction + enable control here, then separately enable outputs.
    analogWrite(M_PWM[i],0);
#endif
  }
}
}
