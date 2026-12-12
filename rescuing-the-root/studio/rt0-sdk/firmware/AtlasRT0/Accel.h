#pragma once
#include <Wire.h>
// Native board axes. Only enable an identified device. No constant fallback.
class Accel {
    TwoWire& bus;
    uint8_t addr=0;
    bool writeReg(uint8_t reg,uint8_t value){
        bus.beginTransmission(addr);bus.write(reg);bus.write(value);
        return bus.endTransmission()==0;
    }
    bool bytes(uint8_t reg,uint8_t* dest,uint8_t count){
        bus.beginTransmission(addr);bus.write(reg);
        if(bus.endTransmission(false)!=0||bus.requestFrom(addr,count)!=count)return false;
        for(int i=0;i<count;++i)dest[i]=bus.read();
        return true;
    }
public:
    explicit Accel(TwoWire& wire):bus(wire){}
    void begin(){
        bus.begin();uint8_t id=0;
#ifdef ATLAS_CUTE
        addr=0x19; // ST LSM303AGR accelerometer, 50 Hz, high resolution, +/- 2g
        if(bytes(0x0f,&id,1)&&id==0x33&&writeReg(0x20,0x47)&&writeReg(0x23,0x88))return;
#else
        for(int i=0;i<2;i++){
            addr=0x6a+i; // ST LSM6DSO, 104 Hz, +/- 2g
            if(bytes(0x0f,&id,1)&&id==0x6c&&writeReg(0x12,0x44)&&writeReg(0x10,0x40))return;
        }
#endif
        addr=0;
    }
    bool read(int16_t* v){
        uint8_t b[6];
        if(!addr||!bytes(addr==0x19?0xa8:0x28,b,6))return false;
        for(int i=0;i<3;i++){
            int16_t raw=int16_t(b[i*2]|(uint16_t(b[i*2+1])<<8));
            v[i]=addr==0x19?raw/16:int16_t(lround(raw*.061));
        }
        return true;
    }
};
