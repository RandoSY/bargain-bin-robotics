#pragma once
#include <Arduino_Alvik.h>
// Preserve Arduino's STM32 controller and its native velocity loop.
// Alvik's two RGB packages expose binary colour channels in Arduino_Alvik 1.1.1.
class Robot final:public atlas::Chassis {
    Arduino_Alvik a;
    float mg=0;
    bool ready=false;
public:
    bool begin(){
        ready=a.begin(true)==0;
        if(ready){halt();delay(200);calibrateScale();}
        return ready;
    }
    double track() const override {return WHEEL_TRACK_MM;}
    bool read(atlas::Wheels& w) override {
        if(!ready||!a.is_on())return false;
        float l,r;a.get_wheels_position(l,r,DEG);
        const double mm=3.141592653589793*WHEEL_DIAMETER_MM/360.;
        w={l*mm,r*mm};return isfinite(l)&&isfinite(r);
    }
    bool drive(atlas::Wheels v,atlas::Wheels) override {
        if(!ready||!a.is_on())return false;
        const double rpm=60./(3.141592653589793*WHEEL_DIAMETER_MM);
        a.set_wheels_speed(v.l*rpm,v.r*rpm,RPM);return true;
    }
    void halt() override {if(ready)a.stop();}
    void lights(bool l,bool r,uint8_t red,uint8_t green,uint8_t blue){
        a.left_led.set_color(l&&red,l&&green,l&&blue);
        a.right_led.set_color(r&&red,r&&green,r&&blue);
    }
    bool armKey(){return a.get_touch_ok();}
    uint8_t bumpers(){
        // Optional near-field teaching proxy. Zero means no valid range.
        // Neither an impact sensor nor a protective stop.
#if ATLAS_NEAR_BUMP
        float l,cl,c,cr,r;a.get_distance(l,cl,c,cr,r,MM);
        auto nearZone=[](float mm){return isfinite(mm)&&mm>0&&mm<=55;};
        return ((nearZone(l)||nearZone(cl)||nearZone(c))?128:0)|
               ((nearZone(r)||nearZone(cr)||nearZone(c))?64:0);
#else
        return 0;
#endif
    }
    bool emergency(){return !a.is_on()||a.get_touch_cancel();}
    uint8_t touch(){
        return (a.get_touch_left()?128:0)|(a.get_touch_right()?64:0)|
               (a.get_touch_down()?32:0)|(a.get_touch_up()?16:0);
    }
    int batteryPercent() override{
        int v=a.get_battery_charge();return v>=0&&v<=100?v:-1;
    }
    void calibrateScale(){
        // Identify native units once while stationary. Never normalize live movement.
        float x,y,z;a.get_accelerations(x,y,z);
        float n=sqrtf(x*x+y*y+z*z);
        if(n>0.85f&&n<1.15f)mg=1000;
        else if(n>8.5f&&n<11.5f)mg=1000.f/9.80665f;
        else if(n>850&&n<1150)mg=1;
    }
    bool acceleration(int16_t* xyz)override{
        if(!mg)return false;
        float v[3];a.get_accelerations(v[0],v[1],v[2]);
        for(int i=0;i<3;i++){
            if(!isfinite(v[i])||fabs(v[i]*mg)>32767)return false;
            xyz[i]=int16_t(lroundf(v[i]*mg));
        }
        return true;
    }
#if ATLAS_PEN_ENABLE
    bool marker(bool down)override{
        a.servo_A.set_position(down?ATLAS_PEN_DOWN:ATLAS_PEN_UP);
        return true;
    }
#endif
};
