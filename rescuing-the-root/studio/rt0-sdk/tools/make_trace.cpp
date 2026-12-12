// Run from the SDK root. Generate a deterministic demo with the SDK's real
// request parser, wheel feedback loop and CRC. No board or BLE traffic involved.
#include "../firmware/AtlasRT0/RootEngine.h"
#include <cstdio>
#include <cassert>
using namespace atlas;
uint32_t now=1000;
void logPacket(const char* direction,const Packet& p){
    printf("%u %s ",unsigned(now),direction);
    for(auto b:p.b)printf("%02X",b);
    printf(" dev=%u cmd=%u id=%u\n",p.b[0],p.b[1],p.b[2]);
}
struct Sink:Output {
    void send(const Packet& p)override{assert(p.valid());logPacket("TX",p);}
    void log(const char* s)override{printf("%u %s\n",unsigned(now),s);}
    void led(uint8_t,uint8_t,uint8_t,uint8_t)override{}
    void renamed(const char*)override{}
    void disconnect()override{}
} sink;
struct Virtual:Chassis {
    Wheels pos{},v{};
    double track()const override{return 89.;}
    bool read(Wheels& w)override{w=pos;return true;}
    bool drive(Wheels values,Wheels)override{v=values;return true;}
    void halt()override{v={};}
    void sample(){printf("Wheel mm L=%.2f R=%.2f\n",pos.l,pos.r);}
} robot;
RootEngine engine(sink,&robot);
void submit(Packet p){
    p.seal();logPacket("RX",p);
    bool accepted=engine.receive(p.b,20,now);assert(accepted);(void)accepted;
}
void move(int id,int cmd,int arg){
    Packet p(1,cmd,id);p.put32(3,arg);submit(p);
    for(int i=0;engine.moving()&&i<500;i++){
        now+=20;robot.pos.l+=robot.v.l*.020;robot.pos.r+=robot.v.r*.020;
        if(i%12==0)robot.sample();
        engine.tick(now);
    }
    assert(engine.armed()&&!engine.moving());robot.sample();now+=100;
}
int main(){
    puts("# SIMULATED ATLAS RT0 bench example | no device connected");
    puts("SESSION 1 CONNECTED");
    engine.reset(now);engine.arm(true);
    Packet on(3,2,40);on.b[3]=1;on.b[4]=255;on.b[5]=180;submit(on);
    now+=80;robot.sample();
    move(41,8,100);move(42,12,900);move(43,8,100);
    submit(Packet(3,2,44));
}
