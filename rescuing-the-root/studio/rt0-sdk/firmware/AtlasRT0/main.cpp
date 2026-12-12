#include <Arduino.h>
#if defined(ARDUINO_SPARKFUN_XRP_CONTROLLER_BETA) && !defined(ATLAS_BETA)
#define ATLAS_BETA 1
#endif
#if defined(ARDUINO_SPARKFUN_XRP_CONTROLLER) || defined(ARDUINO_SPARKFUN_XRP_CONTROLLER_BETA)
#define ATLAS_XRP 1
#endif
#ifndef ATLAS_XRP
#include <NimBLEDevice.h>
#ifdef ATLAS_CUTE
#include <freertos/queue.h>
#endif
#endif
#include <atomic>
#include "RootEngine.h"

static constexpr char ROOT_UUID[]="48c5d828-ac2a-442d-97a3-0c9822b04979";
static constexpr char UART_UUID[]="6e400001-b5a3-f393-e0a9-e50e24dcca9e";
static constexpr char RX_UUID[]="6e400002-b5a3-f393-e0a9-e50e24dcca9e";
static constexpr char TX_UUID[]="6e400003-b5a3-f393-e0a9-e50e24dcca9e";
struct InputFrame {uint32_t epoch;uint8_t bytes[20];};
uint8_t ledPattern=0,ledR=0,ledG=0,ledB=0;
#include "Hardware.h"
#ifdef ATLAS_XRP
#include "PicoLink.h"
#else
QueueHandle_t rxQueue,txQueue;
NimBLEServer* server;
NimBLECharacteristic* tx;
std::atomic<int> connection{-1};
std::atomic<uint32_t> epoch{0},badLengths{0},rxOverflow{0};
std::atomic<uint16_t> subscription{0};
bool wantDisconnect=false,advertisingDirty=false;
void printPacket(const char* direction,const uint8_t* b) {
    if(!Serial)return;
    Serial.printf("%lu %s ",static_cast<unsigned long>(millis()),direction);
    for(int i=0;i<20;i++)Serial.printf("%02X",b[i]);
    Serial.printf(" dev=%u cmd=%u id=%u\n",b[0],b[1],b[2]);
}
class BoardOutput:public atlas::Output {
    void send(const atlas::Packet& p) override {
        if(connection.load()<0)return;
        if(xQueueSend(txQueue,p.b,0)!=pdTRUE){log("FAULT: TX overflow; disconnecting");wantDisconnect=true;}
    }
    void log(const char* s) override {if(Serial)Serial.printf("%lu %s\n",static_cast<unsigned long>(millis()),s);}
    void led(uint8_t pattern,uint8_t r,uint8_t g,uint8_t b) override {
        ledPattern=pattern;ledR=r;ledG=g;ledB=b;
        if(Serial)Serial.printf("LED pattern=%u RGB=(%u,%u,%u); \n",pattern,r,g,b);
    }
    void renamed(const char* name) override {
        advertisingDirty=true;if(Serial)Serial.printf("Name now '%s'; advertising refreshes on disconnect\n",name);
    }
    void disconnect() override {wantDisconnect=true;}
} output;
#ifdef ATLAS_BENCH
atlas::RootEngine engine(output);
#else
atlas::RootEngine engine(output,&robot);
#endif

class ServerCallbacks:public NimBLEServerCallbacks {
    void onConnect(NimBLEServer* s,NimBLEConnInfo& info) override {
        int none=-1;
        if(!connection.compare_exchange_strong(none,info.getConnHandle())){s->disconnect(info.getConnHandle());return;}
        subscription.store(0);epoch.fetch_add(1);
    }
    void onDisconnect(NimBLEServer*,NimBLEConnInfo& info,int) override {
        if(connection.load()==info.getConnHandle()){subscription.store(0);connection.store(-1);epoch.fetch_add(1);}
    }
} serverCallbacks;
class RXCallbacks:public NimBLECharacteristicCallbacks {
    void onWrite(NimBLECharacteristic* c,NimBLEConnInfo& info) override {
        if(connection.load()!=info.getConnHandle())return;
        auto v=c->getValue();
        if(v.size()!=20){badLengths.fetch_add(1);return;}
        InputFrame f{};f.epoch=epoch.load();memcpy(f.bytes,v.data(),20);
        if(xQueueSend(rxQueue,&f,0)!=pdTRUE)rxOverflow.fetch_add(1);
    }
} rxCallbacks;
class TXCallbacks:public NimBLECharacteristicCallbacks {
    void onSubscribe(NimBLECharacteristic*,NimBLEConnInfo& info,uint16_t value) override {
        if(connection.load()==info.getConnHandle())subscription.store(value);
    }
} txCallbacks;

uint8_t advertisedBattery(){
#ifdef ATLAS_BENCH
    return 100;
#else
    int percent=robot.batteryPercent();return percent<0?0:uint8_t(percent);
#endif
}
bool advertise() {
    // Legacy BLE: flags + 128-bit identifier + manufacturer data fit in 28 bytes.
    NimBLEAdvertisementData primary,scan;
    uint8_t manufacturer[]={0x00,0x06,'R','T','0'}; // Company ID 0x0600, little-endian.
    uint8_t state[]={0,advertisedBattery()};
    bool ok=primary.setFlags(0x06);
    ok=primary.addServiceUUID(NimBLEUUID(ROOT_UUID)) && ok;
    ok=primary.setManufacturerData(manufacturer,sizeof(manufacturer)) && ok;
    ok=scan.setName(engine.name()) && ok;
    ok=scan.setServiceData(NimBLEUUID(uint16_t(0x8bb6)),state,sizeof(state)) && ok;
    auto a=NimBLEDevice::getAdvertising();a->stop();
    ok=a->setAdvertisementData(primary) && ok;
    ok=a->setScanResponseData(scan) && ok;
    advertisingDirty=false;
    return ok && a->start();
}

void help() {
    if(!Serial)return;
#ifndef ATLAS_BENCH
    Serial.println("ATLAS 0.2.0 | w wheels | p pose | a arm after connecting | s STOP | d disconnect");
#else
    Serial.println("\nATLAS RT0 v0.2.0 / BENCH SIMULATOR / NO MOTOR OUTPUTS");
    Serial.println("Single-key commands (no Enter required):");
    Serial.println("  h help   p pose/status   s STOP project   d disconnect");
    Serial.println("  l left bumper   r right bumper   b both bumpers   0 release bumpers");
    Serial.println("  1/2/3/4 touch FL/FR/RR/RL   t release all touch");
    Serial.println("  + bright light   - dark light   v simulated battery event");
    Serial.println("GPIO9 BOOT button also stops a running project.");
#endif
    Serial.println("Never use the SAM firmware updater on this emulator.");
}

void setup() {
    Serial.begin(115200); // No wait-for-terminal: BLE starts even without a USB console.
#ifndef ATLAS_BENCH
    startHardware();
#else
    if(ATLAS_LED_PIN>=0){pinMode(ATLAS_LED_PIN,OUTPUT);digitalWrite(ATLAS_LED_PIN,ATLAS_LED_ACTIVE_LOW?HIGH:LOW);}
    if(ATLAS_BUTTON_PIN>=0)pinMode(ATLAS_BUTTON_PIN,INPUT_PULLUP);
#endif
    rxQueue=xQueueCreate(32,sizeof(InputFrame));txQueue=xQueueCreate(64,20);
    if(!rxQueue || !txQueue){if(Serial)Serial.println("FATAL: queue allocation");while(true)delay(1000);}
    NimBLEDevice::init(engine.name());
    NimBLEDevice::setMTU(23);
    server=NimBLEDevice::createServer();server->setCallbacks(&serverCallbacks);
    server->advertiseOnDisconnect(false);
    auto identifier=server->createService(ROOT_UUID);
    identifier->start();
    auto info=server->createService(NimBLEUUID(uint16_t(0x180a)));
    info->createCharacteristic(NimBLEUUID(uint16_t(0x2a25)),NIMBLE_PROPERTY::READ)->setValue("ATLAS0000001");
    info->createCharacteristic(NimBLEUUID(uint16_t(0x2a26)),NIMBLE_PROPERTY::READ)->setValue("2.7");
    info->createCharacteristic(NimBLEUUID(uint16_t(0x2a27)),NIMBLE_PROPERTY::READ)->setValue("1.0");
    info->createCharacteristic(NimBLEUUID(uint16_t(0x2a29)),NIMBLE_PROPERTY::READ)->setValue("ATLAS");
    uint8_t state[]={0,advertisedBattery()};
    info->createCharacteristic(NimBLEUUID(uint16_t(0x8bb6)),NIMBLE_PROPERTY::READ)->setValue(state,2);
    info->start();
    auto uart=server->createService(UART_UUID);
    auto rx=uart->createCharacteristic(RX_UUID,NIMBLE_PROPERTY::WRITE|NIMBLE_PROPERTY::WRITE_NR);
    rx->setCallbacks(&rxCallbacks);
    tx=uart->createCharacteristic(TX_UUID,NIMBLE_PROPERTY::NOTIFY|NIMBLE_PROPERTY::INDICATE);
    tx->setCallbacks(&txCallbacks);uart->start();server->start();
    if(!advertise() && Serial)Serial.println("FATAL: advertising failed");
    help();
}

void loop() {
    static uint32_t seenEpoch=0,blockedSince=0;
    static bool terminalWasOpen=false;
    uint32_t now=millis(),currentEpoch=epoch.load();
    if(currentEpoch!=seenEpoch){
        seenEpoch=currentEpoch;engine.arm(false);engine.reset(now);xQueueReset(txQueue);blockedSince=0;wantDisconnect=false;
        if(Serial)Serial.printf("SESSION %lu %s\n",static_cast<unsigned long>(seenEpoch),connection.load()>=0?"CONNECTED":"DISCONNECTED");
        if(connection.load()<0 && !advertise() && Serial)Serial.println("FAULT: restart advertising failed");
    }
    if(Serial && !terminalWasOpen)help();
    terminalWasOpen=bool(Serial);
    if(badLengths.exchange(0) && Serial)Serial.println("DROP: BLE write length is not 20");
    if(rxOverflow.exchange(0)){if(Serial)Serial.println("FAULT: RX overflow; disconnecting");wantDisconnect=true;}
    // Bound work per pass so timers and Stop remain responsive under incoming traffic.
#ifndef ATLAS_BENCH
    physicalTick(engine,now,connection.load()>=0);
    if(stopHeld)xQueueReset(rxQueue);
#endif
    InputFrame f;
    for(int n=0;!wantDisconnect && n<8 && xQueueReceive(rxQueue,&f,0)==pdTRUE;n++){
        if(f.epoch!=seenEpoch || epoch.load()!=seenEpoch || connection.load()<0)continue;
        printPacket("RX",f.bytes);engine.receive(f.bytes,20,now);
    }
    if(!wantDisconnect && epoch.load()==seenEpoch)engine.tick(now);
    while(Serial.available()) {
        char c=Serial.read();
        switch(c){
        case 'h':help();break;
#ifndef ATLAS_BENCH
        case 'd':wantDisconnect=true;break;
        default:controls(engine,c,connection.load()>=0);break;
#else
        case 'p':Serial.printf("BENCH name=%s connected=%d subscribed=%u pose_mm=(%.1f,%.1f) heading_deg=%.1f moving=%d\n",engine.name(),connection.load()>=0,subscription.load(),engine.x(),engine.y(),engine.heading(),engine.moving());break;
        case 's':engine.stopButton(now);break;
        case 'd':wantDisconnect=true;break;
        case 'l':engine.bump(0x80,now);break;case 'r':engine.bump(0x40,now);break;case 'b':engine.bump(0xC0,now);break;case '0':engine.bump(0,now);break;
        case '1':engine.touched(0x80,now);break;case '2':engine.touched(0x40,now);break;case '3':engine.touched(0x20,now);break;case '4':engine.touched(0x10,now);break;case 't':engine.touched(0,now);break;
        case '+':engine.light(true,now);break;case '-':engine.light(false,now);break;case 'v':engine.battery(now);break;
#endif
        }
    }
#ifdef ATLAS_BENCH
    static int lastRaw=HIGH,stable=HIGH;static uint32_t changed=0;
    if(ATLAS_BUTTON_PIN>=0){
        int raw=digitalRead(ATLAS_BUTTON_PIN);if(raw!=lastRaw){lastRaw=raw;changed=now;}
        if(raw!=stable && uint32_t(now-changed)>=30){stable=raw;if(stable==LOW)engine.stopButton(now);}
    }
    if(ATLAS_LED_PIN>=0){
        bool on=ledPattern!=0 && (ledR||ledG||ledB);
        if(ledPattern==2 || ledPattern==3)on=on && ((now/250)%2==0);
        digitalWrite(ATLAS_LED_PIN,(on ^ bool(ATLAS_LED_ACTIVE_LOW))?HIGH:LOW);
    }
#endif
    // Preserve queued completions until accepted by the stack. Fail closed on a stalled link.
    uint8_t bytes[20];
    if(connection.load()>=0 && uxQueueMessagesWaiting(txQueue)>0){
        if(!blockedSince)blockedSince=now?now:1;
        uint16_t sub=subscription.load();bool sent=false;
        if(sub && xQueuePeek(txQueue,bytes,0)==pdTRUE){
            sent=(sub&1)?tx->notify(bytes,20,uint16_t(connection.load())):tx->indicate(bytes,20,uint16_t(connection.load()));
            if(sent){xQueueReceive(txQueue,bytes,0);printPacket("TX",bytes);blockedSince=0;}
        }
        if(blockedSince && uint32_t(now-blockedSince)>3000){if(Serial)Serial.println("FAULT: response delivery stalled; disconnecting");wantDisconnect=true;}
    } else blockedSince=0;
    if(wantDisconnect){
        engine.arm(false);engine.reset(now);xQueueReset(txQueue);xQueueReset(rxQueue);wantDisconnect=false;
        int h=connection.load();if(h>=0)server->disconnect(uint16_t(h));
    }
    delay(1);
}

#endif
