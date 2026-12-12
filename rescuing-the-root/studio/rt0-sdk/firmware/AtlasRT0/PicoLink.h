#pragma once
#include <BLE.h>
#include <btstack.h>
#include <ble/att_db_util.h>
#include <BluetoothLock.h>
#include <pico/util/queue.h>

// Use Arduino-Pico for controller startup and the bundled BTstack for the
// exact advertising data, subscription state and notification backpressure.
static queue_t inputQ,outputQ;
static std::atomic<int> handle{-1};
static std::atomic<unsigned> generation{0};
static std::atomic<bool> closeLink{false};
static std::atomic<unsigned> subscribed{0};
static uint16_t rxAttr,txAttr;
static uint8_t scanResponse[31];
static uint8_t advData[]={
  2,1,6,17,7,0x79,0x49,0xb0,0x22,0x98,0x0c,0xa3,0x97,
  0x2d,0x44,0x2a,0xac,0x28,0xd8,0xc5,0x48,6,0xff,0,6,'R','T','0'};
static const uint8_t ident[]={0x48,0xc5,0xd8,0x28,0xac,0x2a,0x44,0x2d,
  0x97,0xa3,0x0c,0x98,0x22,0xb0,0x49,0x79};
static uint8_t nus[]={0x6e,0x40,0,1,0xb5,0xa3,0xf3,0x93,0xe0,0xa9,0xe5,0x0e,0x24,0xdc,0xca,0x9e};
struct PicoOutput:atlas::Output {
    void log(const char* text)override{if(Serial)Serial.println(text);}
    void send(const atlas::Packet& p)override{
        if(handle.load()>=0 && !queue_try_add(&outputQ,&p))closeLink=true;
    }
    void led(uint8_t pattern,uint8_t r,uint8_t g,uint8_t b)override{
        ledPattern=pattern;ledR=r;ledG=g;ledB=b;
    }
    void renamed(const char*)override{}
    void disconnect()override{closeLink=true;}
} output;
atlas::RootEngine engine(output,&robot);
static void advertisePico(){
    auto name=engine.name();int n=strlen(name);
    scanResponse[0]=n+1;scanResponse[1]=9;memcpy(scanResponse+2,name,n);
    uint8_t state[]={5,0x16,0xb6,0x8b,0,0};memcpy(scanResponse+2+n,state,6);
    gap_scan_response_set_data(n+8,scanResponse);
    gap_advertisements_set_data(sizeof advData,advData);
    gap_advertisements_enable(1);
}
static void eventsPico(uint8_t type,uint16_t,uint8_t* data,uint16_t){
    if(type!=HCI_EVENT_PACKET)return;
    switch(hci_event_packet_get_type(data)){
    case ATT_EVENT_CONNECTED:
        subscribed=0;handle=att_event_connected_get_handle(data);++generation;break;
    case ATT_EVENT_DISCONNECTED:
        subscribed=0;handle=-1;++generation;break;
    }
}
static uint16_t readPico(hci_con_handle_t,uint16_t attr,uint16_t off,uint8_t* buffer,uint16_t size){
    if(attr!=txAttr+1)return 0;
    uint8_t state[2]={uint8_t(subscribed.load()),0};
    return att_read_callback_handle_blob(state,2,off,buffer,size);
}
static int writePico(hci_con_handle_t h,uint16_t attr,uint16_t mode,uint16_t off,uint8_t* data,uint16_t len){
    if(h!=handle.load() || mode || off)return ATT_ERROR_REQUEST_NOT_SUPPORTED;
    if(attr==txAttr+1 && len==2){subscribed=data[0]&1;return 0;}
    if(attr!=rxAttr || len!=20)return ATT_ERROR_INVALID_ATTRIBUTE_VALUE_LENGTH;
    InputFrame f{};f.epoch=generation.load();memcpy(f.bytes,data,20);
    if(!queue_try_add(&inputQ,&f))closeLink=true;
    return 0;
}
static void info16(uint16_t id,const char* val){
    att_db_util_add_characteristic_uuid16(id,ATT_PROPERTY_READ,0,0,(uint8_t*)val,strlen(val));
}
void setup(){
    Serial.begin(115200);
    queue_init(&inputQ,sizeof(InputFrame),32);queue_init(&outputQ,sizeof(atlas::Packet),32);
    BLE.begin(ATLAS_DEFAULT_NAME);
    startHardware();
    BluetoothLock lock;
    att_db_util_init();
    att_db_util_add_service_uuid16(0x1800);info16(0x2a00,ATLAS_DEFAULT_NAME);
    att_db_util_add_service_uuid128(ident);att_db_util_add_service_uuid16(0x180a);
    info16(0x2a25,"ATLAS0000001");info16(0x2a26,"2.7");info16(0x2a27,"1.0");info16(0x2a29,"ATLAS");
    uint8_t blank[]={0,0};att_db_util_add_characteristic_uuid16(0x8bb6,ATT_PROPERTY_READ,0,0,blank,2);
    att_db_util_add_service_uuid128(nus);nus[3]=2;
    rxAttr=att_db_util_add_characteristic_uuid128(nus,ATT_PROPERTY_WRITE|ATT_PROPERTY_WRITE_WITHOUT_RESPONSE|ATT_PROPERTY_DYNAMIC,0,0,nullptr,0);
    nus[3]=3;
    txAttr=att_db_util_add_characteristic_uuid128(nus,ATT_PROPERTY_NOTIFY|ATT_PROPERTY_DYNAMIC,0,0,nullptr,0);
    att_server_init(att_db_util_get_address(),readPico,writePico);
    att_server_register_packet_handler(eventsPico);
    bd_addr_t any{};gap_advertisements_set_params(0x50,0x70,0,0,any,7,0);
    advertisePico();
}
void loop(){
    static uint32_t seen=0,blocked=0;
    static bool closing=false;
    auto now=millis();int h=handle.load();
    atlas::Packet p;InputFrame f;
    if(seen!=generation.load()){
        seen=generation.load();engine.arm(false);engine.reset(now);
        while(queue_try_remove(&outputQ,&p)){}
        blocked=0;closing=false;closeLink=false;
        if(h<0){BluetoothLock lock;advertisePico();}
        output.log(h<0?"Disconnected":"Connected, disarmed");
    }
    physicalTick(engine,now,h>=0);
    for(int i=0;i<8 && queue_try_remove(&inputQ,&f);++i){
        if(!stopHeld&&!closing&&!closeLink && h>=0 && f.epoch==seen && generation.load()==seen)
            engine.receive(f.bytes,20,now);
    }
    if(!closing && !closeLink && h>=0 && generation.load()==seen)engine.tick(now);
    if(Serial.available())controls(engine,Serial.read(),h>=0&&!closing);
    if(h>=0 && queue_try_peek(&outputQ,&p)){
        if(!blocked)blocked=now;
        if(subscribed){
            BluetoothLock lock;
            if(handle.load()==h && att_server_can_send_packet_now(h) && !att_server_notify(h,txAttr,p.b,20)){
                queue_try_remove(&outputQ,&p);blocked=0;
            }
        }
        if(blocked && now-blocked>3000)closeLink=true;
    }
    if(closeLink && !closing){
        closing=true;engine.arm(false);engine.reset(now);
        if(h>=0){BluetoothLock lock;gap_disconnect(h);}
    }
    delay(1);
}
