#include "../firmware/AtlasRT0/RootEngine.h"
#include <vector>
#include <string>
#include <assert.h>
#include <stdio.h>
using namespace atlas;
struct Sink:Output {
    std::vector<Packet> packets;
    uint8_t pattern=0,r=0,g=0,b=0;bool disconnected=false;
    void send(const Packet& p)override{assert(p.valid());packets.push_back(p);}
    void log(const char*)override{}
    void led(uint8_t p,uint8_t rr,uint8_t gg,uint8_t bb)override{pattern=p;r=rr;g=gg;b=bb;}
    void renamed(const char*)override{}
    void disconnect()override{disconnected=true;}
};
bool submit(RootEngine& e,Packet p,uint32_t now){p.seal();return e.receive(p.b,20,now);}
void close(double a,double b){assert(fabs(a-b)<0.02);}
int main(){
    assert(Packet::crc(reinterpret_cast<const uint8_t*>("123456789"),9)==0xF4);
    Sink s;RootEngine e(s);
    Packet p(0,0,42);p.b[3]=0xA5;assert(submit(e,p,0));
    assert(s.packets.back().b[2]==42 && s.packets.back().b[10]==1 && s.packets.back().b[11]==3);
    p.seal();p.b[3]^=1;assert(!e.receive(p.b,20,0));assert(!e.receive(p.b,19,0));
    s.packets.clear();p=Packet(1,8,255);p.put32(3,200);assert(submit(e,p,100));
    e.tick(1100);assert(s.packets.empty());close(e.y(),100);
    e.tick(2100);assert(s.packets.size()==1);assert(s.packets.back().b[2]==255);close(e.y(),200);
    p=Packet(1,12,0);p.put32(3,900);submit(e,p,2100);e.tick(3100);close(e.heading(),0);
    p=Packet(1,8,1);p.put32(3,100);submit(e,p,3100);e.tick(4100);close(e.x(),100);
    // Stop cancels pending work and resets pose; no late completion after stop.
    p=Packet(1,8,2);p.put32(3,1000);submit(e,p,4100);s.packets.clear();
    submit(e,Packet(0,3,3),4200);e.tick(20000);assert(s.packets.empty());close(e.x(),0);close(e.y(),0);close(e.heading(),90);
    // Interrupted motion reports partial pose with the ORIGINAL request ID.
    p=Packet(1,8,4);p.put32(3,200);submit(e,p,20000);e.tick(20500);
    p=Packet(1,12,5);p.put32(3,900);submit(e,p,20500);
    assert(s.packets.back().b[2]==4);assert(s.packets.back().i32(11)==50);
    e.tick(21500);assert(s.packets.back().b[2]==5);
    // Counterclockwise left turn and reverse distance use signed operands.
    submit(e,Packet(0,3,6),22000);p=Packet(1,12,7);p.put32(3,uint32_t(-900));submit(e,p,22000);e.tick(23000);close(e.heading(),180);
    p=Packet(1,8,8);p.put32(3,uint32_t(-100));submit(e,p,23000);e.tick(24000);close(e.x(),100);
    // Separate channels complete independently (sound does not block a move).
    p=Packet(1,8,9);p.put32(3,200);submit(e,p,24000);
    p=Packet(5,0,10);p.put32(3,440);p.put16(7,100);submit(e,p,24000);s.packets.clear();
    e.tick(24100);assert(s.packets.size()==1 && s.packets.back().b[0]==5);
    e.tick(26000);assert(s.packets.size()==2 && s.packets.back().b[2]==9);
    // RT0 has no eraser. Pen responses are delayed and echo position.
    p=Packet(2,0,11);p.b[3]=2;assert(!submit(e,p,26000));p.b[3]=1;submit(e,p,26000);s.packets.clear();
    e.tick(26249);assert(s.packets.empty());e.tick(26250);assert(s.packets.back().b[3]==1);
    // Event masks use reversed byte indexing. Device 0 cannot be disabled.
    p=Packet(0,9,12);p.b[3+15-12/8]=1<<(12%8);p.b[18]|=1;submit(e,p,27000);
    assert(!e.enabled(12) && e.enabled(0));s.packets.clear();e.bump(0x80,27000);assert(s.packets.empty());
    p.b[1]=7;submit(e,p,27000);e.bump(0xC0,27000);assert(s.packets.back().b[7]==0xC0);
    e.touched(0x20,27000);assert(s.packets.back().b[0]==17 && s.packets.back().b[7]==0x20);
    // Fixed synthetic battery and accelerometer payloads.
    submit(e,Packet(14,1,13),28000);assert(s.packets.back().u16(7)==4000 && s.packets.back().b[9]==100);
    submit(e,Packet(16,1,14),28000);assert(s.packets.back().u16(11)==1000);
    p=Packet(3,2,15);p.b[3]=2;p.b[4]=255;submit(e,p,28000);assert(s.pattern==2 && s.r==255);
    // Name bounded to 16 bytes, persists across a connection reset only in RAM.
    p=Packet(0,1,16);memcpy(p.b+3,"ABCDEFGHIJKLMNOP",16);submit(e,p,28000);e.reset(28000);
    submit(e,Packet(0,2,17),28000);assert(memcmp(s.packets.back().b+3,"ABCDEFGHIJKLMNOP",16)==0);
    // Timer wraparound must not finish early.
    e.reset(0xFFFFFF00u);p=Packet(1,8,18);p.put32(3,100);submit(e,p,0xFFFFFF00u);s.packets.clear();
    e.tick(0x000000F4u);assert(s.packets.empty());e.tick(0x000002E8u);assert(s.packets.size()==1);close(e.y(),100);
    // Continuous wheels integrate correctly; an arc produces the expected endpoint.
    e.reset(0);p=Packet(1,4,19);p.put32(3,100);p.put32(7,100);submit(e,p,0);e.tick(1000);close(e.y(),100);
    e.reset(0);p=Packet(1,27,20);p.put32(3,900);p.put32(7,100);submit(e,p,0);e.tick(2000);close(e.x(),100);close(e.y(),100);close(e.heading(),0);
    e.stopButton(2100);assert(s.packets.back().b[0]==0 && s.packets.back().b[1]==4);assert(!e.moving());
    assert(!submit(e,Packet(100,2,21),2100)); // No vendor firmware updates.
    submit(e,Packet(0,6,22),2100);assert(s.disconnected);
    puts("PASS: CRC, validation, identification, timing, signed motion, interruption, stop, concurrent channels, event masks, sensors, LED, names, wraparound, arcs, disconnect");
}
