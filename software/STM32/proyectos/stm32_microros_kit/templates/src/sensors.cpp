#include "sensors.h"
#include "hardware_config.h"
#include <math.h>
namespace sensors {
static VL53L0X tof[4];
static bool tof_ok[4]={false,false,false,false};
static bool mux_ok=false;
static bool select(uint8_t ch){
  if(ch>7) return false;
  Wire.beginTransmission(MUX_ADDR);
  Wire.write((uint8_t)(1u<<ch));
  return Wire.endTransmission()==0;
}
static bool readSharp(uint8_t reg, uint8_t *data, uint8_t count){
  Wire.beginTransmission(SHARP_ADDR); Wire.write(reg);
  if(Wire.endTransmission(false)!=0) return false;
  if(Wire.requestFrom((uint8_t)SHARP_ADDR,count)!=(int)count) return false;
  for(uint8_t i=0;i<count;i++) data[i]=Wire.read();
  return true;
}
bool begin(){
  for(uint8_t i=0;i<4;i++){
    pinMode(US_TRIG[i],OUTPUT); digitalWrite(US_TRIG[i],LOW);
    pinMode(US_ECHO[i],INPUT);
  }
  Wire.setSCL(PB8); Wire.setSDA(PB9); Wire.begin(); Wire.setClock(100000);
  Wire.beginTransmission(MUX_ADDR); mux_ok=(Wire.endTransmission()==0);
  if(mux_ok){
    for(uint8_t i=0;i<4;i++) if(select(i)){
      tof[i].setBus(&Wire); tof[i].setTimeout(60);
      tof_ok[i]=tof[i].init();
      if(tof_ok[i]) tof[i].startContinuous(80);
    }
  }
  return mux_ok;
}
static bool us100(uint8_t i,float &meters){
  digitalWrite(US_TRIG[i],LOW); delayMicroseconds(3);
  digitalWrite(US_TRIG[i],HIGH); delayMicroseconds(12); digitalWrite(US_TRIG[i],LOW);
  // Timeout prevents unbounded blocking; no measurement => NaN.
  unsigned long duration=pulseIn(US_ECHO[i],HIGH,25000UL);
  if(duration==0) return false;
  meters=(duration*0.000343f)/2.0f;
  return meters>=0.02f && meters<=4.0f;
}
static bool vl(uint8_t i,float &meters){
  if(!mux_ok || !tof_ok[i] || !select(i)) return false;
  uint16_t mm=tof[i].readRangeContinuousMillimeters();
  if(tof[i].timeoutOccurred() || mm==0 || mm>=8190) return false;
  meters=mm/1000.0f; return true;
}
static bool sharp(uint8_t i,float &meters){
  if(!mux_ok || !select(i+4)) return false;
  uint8_t d[2], shift=2;
  if(!readSharp(0x5E,d,2)) return false;
  uint8_t reg35;
  if(readSharp(0x35,&reg35,1)) shift=(reg35&0x07);
  uint16_t raw=((uint16_t)d[0]<<4)|(d[1]&0x0f);
  float cm=raw/(16.0f*(1u<<shift));
  if(cm<4.0f || cm>50.0f) return false;
  meters=cm*0.01f; return true;
}
bool measure(uint8_t index,float &meters){
  meters=NAN;
  if(index<4) return us100(index,meters);
  if(index<8) return vl(index-4,meters);
  if(index<12) return sharp(index-8,meters);
  return false;
}
}
