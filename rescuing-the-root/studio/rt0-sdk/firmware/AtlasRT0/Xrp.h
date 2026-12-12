#pragma once
#include <initializer_list>
#include "Accel.h"
// GPIO assignments come from the two SparkFun XRP Arduino-Pico variants.
namespace xrp {
static volatile uint32_t leftCount=0,rightCount=0;
static uint8_t leftPhase=0,rightPhase=0;
inline uint8_t phase(int a,int b){return digitalRead(a)|(digitalRead(b)<<1);}
inline int update(uint8_t& last,uint8_t value){
    static const int8_t transitions[16]={0,-1,1,0, 1,0,0,-1, -1,0,0,1, 0,1,-1,0};
    int n=transitions[(last<<2)|value];last=value;return n;
}
void leftISR(){leftCount=leftCount-update(leftPhase,phase(MOTOR_L_ENCODER_A,MOTOR_L_ENCODER_B));}
void rightISR(){rightCount=rightCount+update(rightPhase,phase(MOTOR_R_ENCODER_A,MOTOR_R_ENCODER_B));}
void apply(int a,int b,int command){
    int pwm=(abs(command)*255)/100;
#ifdef ATLAS_BETA
    digitalWrite(a,command<0);analogWrite(b,pwm);
#else
    int idle=command<0?b:a,active=command<0?a:b;
    analogWrite(idle,0);analogWrite(active,pwm);
#endif
}
}
class Robot final:public atlas::Chassis {
#ifdef ATLAS_BETA
    Accel accel{Wire};
#else
    Accel accel{Wire1};
#endif
public:
    bool acceleration(int16_t* v)override{return accel.read(v);}
    bool begin(){
        using namespace xrp;
        for(int p:{MOTOR_L_IN_1,MOTOR_L_IN_2,MOTOR_R_IN_1,MOTOR_R_IN_2}){
            pinMode(p,OUTPUT);digitalWrite(p,LOW);
        }
        pinMode(BOARD_USER_BUTTON,INPUT_PULLUP);
        pinMode(BOARD_LED,OUTPUT);
        analogWriteRange(255);analogWriteFreq(1000);halt();accel.begin();
        for(int p:{MOTOR_L_ENCODER_A,MOTOR_L_ENCODER_B,MOTOR_R_ENCODER_A,MOTOR_R_ENCODER_B})
            pinMode(p,INPUT_PULLUP);
        leftPhase=phase(MOTOR_L_ENCODER_A,MOTOR_L_ENCODER_B);
        rightPhase=phase(MOTOR_R_ENCODER_A,MOTOR_R_ENCODER_B);
        for(int p:{MOTOR_L_ENCODER_A,MOTOR_L_ENCODER_B})attachInterrupt(p,leftISR,CHANGE);
        for(int p:{MOTOR_R_ENCODER_A,MOTOR_R_ENCODER_B})attachInterrupt(p,rightISR,CHANGE);
        return true;
    }
    bool read(atlas::Wheels& w)override{
        constexpr double k=60.*3.141592653589793/585.;
        w={int32_t(xrp::leftCount)*k,int32_t(xrp::rightCount)*k};return true;
    }
    double track()const override{return 155.;}
    void halt()override{
        xrp::apply(MOTOR_L_IN_1,MOTOR_L_IN_2,0);
        xrp::apply(MOTOR_R_IN_1,MOTOR_R_IN_2,0);
    }
    bool drive(atlas::Wheels v,atlas::Wheels measured)override{
        xrp::apply(MOTOR_L_IN_1,MOTOR_L_IN_2,-atlas::effort(v.l,measured.l,10.,0.15));
        xrp::apply(MOTOR_R_IN_1,MOTOR_R_IN_2, atlas::effort(v.r,measured.r,10.,0.15));
        return true;
    }
    void lights(bool l,bool r,uint8_t red,uint8_t green,uint8_t blue){
        digitalWrite(BOARD_LED,(l||r)&&(red||green||blue));
    }
    uint8_t touch(){return 0;}
    bool emergency(){return !digitalRead(BOARD_USER_BUTTON);}
};
