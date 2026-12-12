#pragma once
#if defined(ATLAS_ALVIK)
#include "Alvik.h"
#elif defined(ATLAS_CUTE)
#include "CuteBot.h"
#elif defined(ATLAS_XRP)
#include "Xrp.h"
#endif
#ifndef ATLAS_BENCH
Robot robot;
static bool stopHeld=false;
static void physicalTick(atlas::RootEngine& core,uint32_t now,bool online){
    static uint32_t last=0,lastLED=~0u,lastBattery=0;
    if(now-last<20)return;
    last=now;
    bool key=robot.emergency();
    if(key && !stopHeld){core.stopButton(now);Serial.println("Local STOP: disarmed");}
    stopHeld=key;
    if(key && core.armed())core.arm(false);
#ifdef ATLAS_ALVIK
    // Require release after connecting. Holding CANCEL never arms.
    static bool released=false,holding=false;
    static uint32_t since=0;
    if(!online||key||core.armed()){released=false;holding=false;}
    else if(!robot.armKey()){released=true;holding=false;}
    else if(released){
        if(!holding){holding=true;since=now;}
        if(now-since>=1800){core.arm(true);released=false;Serial.println("Alvik OK held, ARMED");}
    }
#endif
    if(online && !key){
#ifdef ATLAS_ALVIK
        auto bumps=robot.bumpers();
        if(bumps!=core.bumper())core.bump(bumps,now);
#endif
        auto buttons=robot.touch();
        if(buttons!=core.touch())core.touched(buttons,now);
        if(now-lastBattery>=60000){lastBattery=now;core.battery(now);}
    }
    bool phase=(now/250)%2;
    bool l=ledPattern==1||((ledPattern==2||ledPattern==3)&&phase);
    bool r=ledPattern==3?!phase:l;
    uint32_t state=(uint32_t(l)<<25)|(uint32_t(r)<<24)|(uint32_t(ledR)<<16)|(uint32_t(ledG)<<8)|ledB;
    if(state!=lastLED){robot.lights(l,r,ledR,ledG,ledB);lastLED=state;}
}
static void controls(atlas::RootEngine& core,char c,bool online){
    if(c=='a' && online && !stopHeld && !robot.emergency() && !core.moving()){
        core.arm(true);Serial.println("ARMED. s = stop and disarm");
    }
    if(c=='w'){
        atlas::Wheels w;
        if(robot.read(w)){Serial.print("Wheel mm L=");Serial.print(w.l);Serial.print(" R=");Serial.println(w.r);}
        else Serial.println("Wheel read failed");
    }
    if(c=='s'){core.stopButton(millis());Serial.println("STOP. Disarmed");}
    if(c=='p'){
        Serial.print(core.armed()?"ARMED ":"DISARMED ");
        Serial.print("x y heading: ");Serial.print(core.x());Serial.print(' ');
        Serial.print(core.y());Serial.print(' ');Serial.println(core.heading());
    }
}
static void startHardware(){
    Serial.println("ATLAS 0.2.0 | DISARMED | w wheels | after BLE connect: a arm, s stop, p pose");
    if(!robot.begin()){
        for(;;){Serial.println("Chassis setup failed. Check power, revision and firmware.");delay(2000);}
    }
}
#endif
