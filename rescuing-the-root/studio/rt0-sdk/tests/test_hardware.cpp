#include "../firmware/AtlasRT0/RootEngine.h"
#include <vector>
#include <cassert>
#include <cstdio>
using namespace atlas;
struct VirtualChassis : Chassis {
    Wheels pos{}, command{};
    bool readOK=true,writeOK=true;
    int stops=0;
    double width=89;
    bool read(Wheels& w) override {w=pos;return readOK;}
    double track() const override {return width;}
    bool drive(Wheels v,Wheels) override {command=v;return writeOK;}
    void halt() override {command={};++stops;}
    bool acceleration(int16_t* a)override{a[0]=-60;a[1]=10;a[2]=998;return true;}
    int batteryPercent() override{return 64;}
};
struct Transport: Output {
    std::vector<Packet> replies;
    bool dropped=false;
    void send(const Packet& p)override{assert(p.valid());replies.push_back(p);}
    void log(const char*)override{}
    void led(uint8_t,uint8_t,uint8_t,uint8_t)override{}
    void renamed(const char*)override{}
    void disconnect()override{dropped=true;}
};
struct Rig {
    Transport out;VirtualChassis hw;RootEngine core{out,&hw};uint32_t now=0;
    bool request(int cmd,int id,int value=0,int other=0,int dev=1){
        Packet q(dev,cmd,id);q.put32(3,value);q.put32(7,other);q.seal();
        return core.receive(q.b,20,now);
    }
    void step(double left=1.,double right=1.){
        hw.pos.l+=hw.command.l*left*.02;hw.pos.r+=hw.command.r*right*.02;
        now+=20;core.tick(now);
    }
    void run(int id,double rate=1){
        int n=0;while(core.moving() && n++<2000)step(rate,rate);
        assert(core.armed() && !core.moving());
        assert(!hw.command.l&&!hw.command.r);
        auto p=out.replies.back();assert(p.b[0]==1&&p.b[2]==id);
    }
};
int main(){
    for(double track:{89.,90.,155.}){
        Rig r;r.hw.width=track;
        assert(!r.request(8,1,100));assert(!r.hw.command.l && !r.hw.command.r);
        r.core.arm(true);r.out.replies.clear();
        r.request(8,21,100);
        for(int i=0;i<60;i++)r.step(.5,.5);
        assert(r.out.replies.empty() && r.core.y()<60);
        r.run(21,.5);assert(fabs(r.core.y()-100)<1.4);
        r.request(12,22,900);r.step();assert(r.hw.command.l>0&&r.hw.command.r<0);
        r.run(22);r.request(8,23,100);r.run(23);
        assert(fabs(r.core.x()-100)<2 && fabs(r.core.y()-100)<4);
        printf("L-path | track %.0f mm | simulated encoders | x %.2f y %.2f heading %.2f\n",
               track,r.core.x(),r.core.y(),r.core.heading());
        r.request(8,24,-100);r.run(24);assert(fabs(r.core.x())<2.);
        r.request(15,25);r.request(27,26,-900,-100);r.run(26);
        assert(fabs(r.core.x()+100)<5&&fabs(r.core.y()-100)<5);
        r.request(15,27);r.request(27,28,900,100);r.run(28);
        assert(fabs(r.core.x()-100)<5&&fabs(r.core.y()-100)<5);
        r.request(15,29);r.request(8,30,200);
        for(int i=0;i<15;i++)r.step();
        r.request(12,31,-900);
        auto p=r.out.replies.back();assert(p.b[2]==30 && p.i32(11)>10 && p.i32(11)<30);
        r.run(31);
        r.request(4,32,200,-200);r.step();assert(r.hw.command.l==100&&r.hw.command.r==-100);
        r.request(6,33,20);r.step();assert(r.hw.command.l==20&&r.hw.command.r==-100);
        r.request(7,34,30);r.step();assert(r.hw.command.l==20&&r.hw.command.r==30);
        r.request(3,35,0,0,0);assert(!r.hw.command.r && !r.core.moving());
        r.request(8,36,100);r.step();r.out.replies.clear();
        r.request(6,37,0,0,0);assert(r.out.dropped&&!r.hw.command.l);
        for(int i=0;i<100;++i)r.step();
        assert(r.out.replies.empty());
    }
    for(int side:{0,1}){
        Rig r;r.core.arm(true);r.request(8,3,210);
        for(int i=0;i<50;i++)r.step(side==0?0:1,side==1?0:1);
        assert(!r.core.armed()&&!r.hw.command.l&&!r.hw.command.r);
        assert(r.out.replies.size()==2);
        auto p=r.out.replies[0];assert(p.b[0]==1&&p.b[1]==29&&p.b[7]==side&&p.b[8]==3);
        assert(r.out.replies[1].b[0]==0&&r.out.replies[1].b[1]==4);
    }
    for(int fault=0;fault<6;++fault){
        Rig r;r.core.arm(true);r.request(8,44,100);r.step();
        if(fault==0)r.hw.readOK=false;
        if(fault==1)r.hw.writeOK=false;
        if(fault==2)r.hw.pos.l+=1000;
        if(fault==3)r.now+=500;
        if(fault==4)r.hw.pos.r=NAN;
        if(fault==5)r.core.stopButton(r.now);
        r.step();assert(!r.core.armed() && !r.hw.command.l && !r.hw.command.r);
        assert(r.out.replies.size()==1 && r.out.replies[0].b[1]==4);
    }
    Rig r;r.now=UINT32_MAX-100;r.core.arm(true);r.request(8,38,100);r.run(38);
    r.request(1,39,0,0,14);assert(r.out.replies.back().b[9]==64 && !r.out.replies.back().u16(7));
    r.request(1,40,0,0,16);assert(int16_t(r.out.replies.back().u16(7))==-60);
    assert(!r.request(1,41,0,0,13));assert(!r.request(0,42,0,0,2));
    r.core.arm(true);r.request(4,50,30,30);for(int i=0;i<510;i++)r.step();
    assert(!r.core.armed() && !r.hw.command.l);
    r.core.arm(true);assert(!r.request(8,51,3100));assert(!r.core.armed());
    puts("PASS: feedback, signed arcs, measured interruption, wheel commands, stalls, disconnect, faults, limits, rollover and telemetry");
}
