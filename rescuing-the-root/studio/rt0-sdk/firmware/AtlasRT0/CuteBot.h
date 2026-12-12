#pragma once
#include "Accel.h"
// ELECFREAKS pxt-Cutebot-Pro v1.ts and v2.ts use distinct frame layouts.
class Robot final:public atlas::Chassis {
    Accel accel{Wire1};
    static constexpr uint8_t addr=0x10;
    bool command(uint8_t cmd,uint8_t a,uint8_t b=0,uint8_t c=0,uint8_t d=0,int count=4){
#if ATLAS_CUTE==1
        uint8_t bytes[]={0x99,cmd,a,b,c,d,0x88};
        count=7;
#else
        uint8_t bytes[]={0xff,0xf9,cmd,uint8_t(count),a,b,c,d};
        count+=4;
#endif
        Wire.beginTransmission(addr);
        Wire.write(bytes,count);
        bool ok=Wire.endTransmission()==0;
        delay(1);return ok;
    }
    bool degreesFor(uint8_t i,double& result){
        if(!command(0xa0,i+3,0,0,0,1) || Wire.requestFrom(addr,uint8_t(4))!=4)return false;
        uint32_t raw=0;
        for(int j=0;j<4;++j)raw|=uint32_t(Wire.read())<<(8*j);
        result=int32_t(raw);return true;
    }
    bool motor(int l,int r){
#if ATLAS_CUTE==1
        bool ok=command(1,1,l>=0,l?abs(l):200);
        return command(1,2,r>=0,r?abs(r):200)&&ok;
#else
        return command(0x10,2,abs(l),abs(r),(l<0?1:0)|(r<0?2:0));
#endif
    }
public:
    bool begin(){
        Wire.begin();pinMode(PIN_BUTTON_A,INPUT_PULLUP);
        pinMode(PIN_BUTTON_B,INPUT_PULLUP);
        // The vendor queries the V1 signature first, even on V2.
        uint8_t query[]={0x99,0x15,1,0,0,0,0x88};
        Wire.beginTransmission(addr);Wire.write(query,sizeof query);
        if(Wire.endTransmission()!=0)return false;
        delay(2);
        if(Wire.requestFrom(addr,uint8_t(1))!=1)return false;
        int revision=Wire.read()==1?1:2;
        if(revision!=ATLAS_CUTE)return false;
        halt();accel.begin();atlas::Wheels w;return read(w);
    }
    bool acceleration(int16_t* a)override{return accel.read(a);}
    // n-able BBCmicrobitV2 maps speaker pin 27 to P0.00. Reserve PWM3.
    bool note(uint32_t hz)override{
        static uint16_t duty;
        auto pwm=NRF_PWM3;
        if(pwm->ENABLE){pwm->TASKS_STOP=1;delayMicroseconds(50);pwm->ENABLE=0;}
        pinMode(27,OUTPUT);digitalWrite(27,LOW);
        if(!hz)return true;
        if(hz<32||hz>12000)return false;
        pwm->PSEL.OUT[0]=0;
        pwm->PRESCALER=4;pwm->MODE=0;pwm->DECODER=0;
        pwm->COUNTERTOP=1000000u/hz;duty=pwm->COUNTERTOP/2;
        pwm->SEQ[0].PTR=uint32_t(&duty);pwm->SEQ[0].CNT=1;
        pwm->SEQ[0].REFRESH=0;pwm->SEQ[0].ENDDELAY=0;
        pwm->ENABLE=1;pwm->TASKS_SEQSTART[0]=1;return true;
    }
    double track() const override{return CUTE_TRACK_MM;}
    bool read(atlas::Wheels& w)override{
        constexpr double circ=3.141592653589793*CUTE_DIAMETER_MM;
#if ATLAS_CUTE==1
        if(!command(0x16,0))return false;
        uint8_t b[10];
        for(auto& i:b){if(Wire.requestFrom(addr,uint8_t(1))!=1)return false;i=Wire.read();}
        auto pulses=[&](int j){return double(uint32_t(b[j])<<24|uint32_t(b[j+1])<<16|uint32_t(b[j+2])<<8|b[j+3]);};
        w={pulses(0)*(b[8]?-1:1)*circ/1428.,pulses(4)*(b[9]?-1:1)*circ/1428.};
#else
        double l,r;if(!degreesFor(0,l)||!degreesFor(1,r))return false;
        w={l*circ/360.,r*circ/360.};
#endif
        return true;
    }
    bool drive(atlas::Wheels v,atlas::Wheels actual)override{
        return motor(atlas::effort(v.l,actual.l,10.,0.16),atlas::effort(v.r,actual.r,10.,0.16));
    }
    void halt()override{
#if ATLAS_CUTE==1
        command(9,3);
#else
        motor(0,0);
#endif
    }
    void lights(bool l,bool r,uint8_t red,uint8_t green,uint8_t blue){
#if ATLAS_CUTE==1
        command(0x0f,2,l?red:0,l?green:0,l?blue:0);
        command(0x0f,1,r?red:0,r?green:0,r?blue:0);
#else
        command(0x20,0,l?red:0,l?green:0,l?blue:0);
        command(0x20,1,r?red:0,r?green:0,r?blue:0);
#endif
    }
    bool emergency(){return !digitalRead(PIN_BUTTON_A)&&!digitalRead(PIN_BUTTON_B);}
    uint8_t touch(){return (digitalRead(PIN_BUTTON_A)?0:128)|(digitalRead(PIN_BUTTON_B)?0:64);}
};
