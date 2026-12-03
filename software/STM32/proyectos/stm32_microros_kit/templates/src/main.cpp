#include <Arduino.h>
#include <micro_ros_platformio.h>
#include <rcl/rcl.h>
#include <rclc/rclc.h>
#include <rclc/executor.h>
#include <sensor_msgs/msg/range.h>
#include <std_msgs/msg/float32.h>
#include <std_msgs/msg/bool.h>
#include <rmw_microros/rmw_microros.h>
#include <math.h>
#include <stdio.h>
#include <rosidl_runtime_c/string_functions.h>
#include "sensors.h"
#include "motors.h"

// EXPERIMENTAL target: black_f407zg, transport implementation MUST be verified.
// No Serial.println() debug on the micro-ROS transport port.
static rcl_allocator_t allocator;
static rclc_support_t support;
static rcl_node_t node;
static rcl_publisher_t publisher[12];
static rcl_subscription_t speed_sub[2], enable_sub[2];
static rclc_executor_t executor;
static sensor_msgs__msg__Range range_msg[12];
static std_msgs__msg__Float32 speed_msg[2];
static std_msgs__msg__Bool enable_msg[2];
static char frames[12][24];
static char topic_names[12][40];
static bool started=false;
static uint8_t next_sensor=0;
static uint32_t last_sample=0;

#define REQUIRE_OK(fn) do { if((fn)!=RCL_RET_OK) return false; } while(0)
void speed1(const void *m){motors::commandSpeed(0,((const std_msgs__msg__Float32*)m)->data);}
void speed2(const void *m){motors::commandSpeed(1,((const std_msgs__msg__Float32*)m)->data);}
void enable1(const void *m){motors::commandEnable(0,((const std_msgs__msg__Bool*)m)->data);}
void enable2(const void *m){motors::commandEnable(1,((const std_msgs__msg__Bool*)m)->data);}
static bool initROS(){
 allocator=rcl_get_default_allocator();
 REQUIRE_OK(rclc_support_init(&support,0,NULL,&allocator));
 REQUIRE_OK(rclc_node_init_default(&node,"stm32f407_sensors","",&support));
 for(uint8_t i=0;i<12;i++){
   const char *kind=(i<4)?"us100":(i<8?"vl53l0x":"sharp");
   int num=(i%4)+1;
   snprintf(topic_names[i],sizeof(topic_names[i]),"/sensors/%s/%d",kind,num);
   snprintf(frames[i],sizeof(frames[i]),"%s_%d_link",kind,num);
   sensor_msgs__msg__Range__init(&range_msg[i]);
   // Use bounded string buffers for frame_id, with no heap copies per publish.
   rosidl_runtime_c__String__assign(&range_msg[i].header.frame_id,frames[i]);
   range_msg[i].radiation_type=(i<4)?sensor_msgs__msg__Range__ULTRASOUND:sensor_msgs__msg__Range__INFRARED;
   range_msg[i].field_of_view=(i<4)?0.26f:0.44f; // provisional; calibrate from actual hardware
   range_msg[i].min_range=(i<4)?0.02f:(i<8?0.03f:0.04f);
   range_msg[i].max_range=(i<4)?4.0f:(i<8?2.0f:0.50f);
   range_msg[i].variance=0.0f; // unknown
   REQUIRE_OK(rclc_publisher_init_best_effort(&publisher[i],&node,
      ROSIDL_GET_MSG_TYPE_SUPPORT(sensor_msgs,msg,Range),topic_names[i]));
 }
 REQUIRE_OK(rclc_subscription_init_default(&speed_sub[0],&node,ROSIDL_GET_MSG_TYPE_SUPPORT(std_msgs,msg,Float32),"/motor1/speed"));
 REQUIRE_OK(rclc_subscription_init_default(&speed_sub[1],&node,ROSIDL_GET_MSG_TYPE_SUPPORT(std_msgs,msg,Float32),"/motor2/speed"));
 REQUIRE_OK(rclc_subscription_init_default(&enable_sub[0],&node,ROSIDL_GET_MSG_TYPE_SUPPORT(std_msgs,msg,Bool),"/motor1/enable"));
 REQUIRE_OK(rclc_subscription_init_default(&enable_sub[1],&node,ROSIDL_GET_MSG_TYPE_SUPPORT(std_msgs,msg,Bool),"/motor2/enable"));
 REQUIRE_OK(rclc_executor_init(&executor,&support.context,4,&allocator));
 REQUIRE_OK(rclc_executor_add_subscription(&executor,&speed_sub[0],&speed_msg[0],&speed1,ON_NEW_DATA));
 REQUIRE_OK(rclc_executor_add_subscription(&executor,&speed_sub[1],&speed_msg[1],&speed2,ON_NEW_DATA));
 REQUIRE_OK(rclc_executor_add_subscription(&executor,&enable_sub[0],&enable_msg[0],&enable1,ON_NEW_DATA));
 REQUIRE_OK(rclc_executor_add_subscription(&executor,&enable_sub[1],&enable_msg[1],&enable2,ON_NEW_DATA));
 return true;
}
void setup(){
 motors::begin(); sensors::begin();
 Serial.begin(115200);
 set_microros_serial_transports(Serial);
 delay(1500);
 if(rmw_uros_ping_agent(1000,3)==RMW_RET_OK) started=initROS();
}
void loop(){
 motors::tick();
 if(!started){delay(500);return;}
 rclc_executor_spin_some(&executor,RCL_MS_TO_NS(5));
 // Rotating sampling: ~25 ms per slot; approximately 3.3 Hz per sensor.
 if(millis()-last_sample<25)return;
 last_sample=millis();
 float meters=NAN;
 bool valid=sensors::measure(next_sensor,meters);
 auto &msg=range_msg[next_sensor];
 // No synchronization with agent yet; stamp may be zero (time unsynchronized).
 msg.header.stamp.sec=0;
 msg.header.stamp.nanosec=0;
 // Range convention: +Inf when no obstacle detected, -Inf when too close.
 msg.range=valid?meters:INFINITY;
 (void)rcl_publish(&publisher[next_sensor],&msg,NULL);
 next_sensor=(next_sensor+1)%12;
}
