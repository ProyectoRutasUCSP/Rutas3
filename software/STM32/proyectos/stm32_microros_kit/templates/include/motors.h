#pragma once
#include <Arduino.h>
namespace motors {
 void begin();
 void commandSpeed(uint8_t motor,float duty);
 void commandEnable(uint8_t motor,bool enable);
 void tick();
 void stopAll();
}
