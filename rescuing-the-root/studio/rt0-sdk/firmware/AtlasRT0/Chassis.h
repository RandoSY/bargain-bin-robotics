#pragma once
#include <stdint.h>
#include <math.h>

namespace atlas {
// Samples are cumulative, signed wheel travel (mm), increasing forward.
// The driver owns conversion of encoder counts and motor effort.
struct Wheels { double l=0, r=0; };
struct Chassis {
    virtual ~Chassis() = default;
    virtual double track() const = 0;
    virtual bool read(Wheels& mm) = 0;
    virtual bool drive(Wheels mmPerSec,Wheels measured) = 0;
    virtual void halt() = 0;
    virtual bool acceleration(int16_t*) { return false; } // milli-g
    virtual int batteryPercent() { return -1; }
    virtual bool marker(bool) { return false; }
    virtual bool note(uint32_t) { return false; }
};

enum class Result { idle, running, arrived, stallL, stallR, invalid, timeout };
class WheelLoop {
    Chassis* io;
    Wheels base{}, previous{}, goal{}, target{}, velocity{}, checkpoint{};
    uint32_t sample=0, started=0, limit=0, progress[2]{};
    bool running=false, finiteMove=false;
    int settled=0;
    static double largest(Wheels w){ return fmax(fabs(w.l),fabs(w.r)); }
    static double regulate(double remaining,double cap){
        if(fabs(remaining)<=1.25) return 0;
        return copysign(fmin(cap,fmax(13.,fabs(remaining)*4.)),remaining);
    }
    static bool stuck(double x,double desired,double& checkpoint,uint32_t& at,uint32_t now){
        if(fabs(desired)<1 || (x-checkpoint)*copysign(1.,desired)>=0.45){
            checkpoint=x;at=now;
        }
        return now-at>750;
    }
public:
    explicit WheelLoop(Chassis* hw):io(hw){}
    bool busy() const {return running;}
    void cancel(){
        if(io)io->halt();
        running=false; velocity={};target={};
    }
    bool begin(Wheels w,bool relative,uint32_t now){
        cancel();
        if(!io || !io->read(base) || !isfinite(base.l) || !isfinite(base.r))return false;
        started=sample=progress[0]=progress[1]=now;
        previous=checkpoint=base; finiteMove=relative; settled=0;
        if(relative){
            goal={base.l+w.l,base.r+w.r};
            limit=uint32_t(2500.+largest(w)*45.);
        }else{
            target=w;limit=10000;
            if(!w.l && !w.r) return true;
        }
        running=true;
        return true;
    }
    Result step(uint32_t now,Wheels& delta){
        delta={};
        if(!running)return Result::idle;
        uint32_t dt=now-sample;
        if(dt<20)return Result::running;
        if(dt>350 || now-started>limit)return Result::timeout;
        Wheels current;
        if(!io->read(current))return Result::invalid;
        delta={current.l-previous.l,current.r-previous.r};
        if(!isfinite(delta.l)||!isfinite(delta.r)||largest(delta)>8+0.45*dt){
            delta={};return Result::invalid;
        }
        previous=current; sample=now;
        velocity={0.6*velocity.l+400.*delta.l/dt,0.6*velocity.r+400.*delta.r/dt};
        if(stuck(current.l,target.l,checkpoint.l,progress[0],now))return Result::stallL;
        if(stuck(current.r,target.r,checkpoint.r,progress[1],now))return Result::stallR;
        if(finiteMove){
            Wheels error{goal.l-current.l,goal.r-current.r};
            // Preserve wheel ratio for arcs. Slow both wheels near the endpoint.
            double scale=fmax(1.,largest(error));
            auto cap=[scale](double e){return fmax(13.,80.*fabs(e)/scale);};
            target={regulate(error.l,cap(error.l)),regulate(error.r,cap(error.r))};
            if(!target.l && !target.r){
                io->halt();
                if(largest(delta)<0.4 && ++settled>=4){running=false;return Result::arrived;}
                if(largest(delta)>=0.4)settled=0;
                return Result::running;
            }
            settled=0;
        }
        return io->drive(target,velocity)?Result::running:Result::invalid;
    }
};

// Low-speed trim for PWM-only drivers. Tune bias and slope on the actual floor.
inline int effort(double desired,double measured,double bias,double slope){
    if(fabs(desired)<0.5)return 0;
    double magnitude=fabs(desired);
    double correction=0.20*(magnitude-measured*copysign(1.,desired));
    double level=fmax(0.,fmin(50.,bias+slope*magnitude+correction));
    return int(lround(copysign(level,desired)));
}
}
