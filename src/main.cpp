#include <Arduino.h>
#include <HWCDC.h>
#include <WiFi.h>
#include <NetworkUdp.h>
#include <Preferences.h>
#include <ESPmDNS.h>
#include <WebServer.h>
#include <NimBLEDevice.h>
#include "g15.h"
#include "join.h"
#include "portal.h"
#include "dashboard.h"

namespace {
constexpr char bleName[] = "MECCANOID A1B2C3";
constexpr char apName[] = "G15-Lab";
constexpr char apPassword[] = "Meccanoid15";
constexpr uint16_t offline = 0xffff;
constexpr size_t history = 32;

struct Event {
    uint32_t time;
    const char* kind;
    Frame data;
    uint16_t length;
};
struct State {
    G15 robot;
    uint16_t peer = offline;
    bool subscribed = false;
    uint32_t count = 0, rejected = 0, missed = 0;
    Event events[history]{};
    uint32_t pressedAt[4]{};

    void log(const char* kind, const uint8_t* bytes, size_t length) {
        Event &e = events[count++ % history];
        e.time = millis();
        e.kind = kind;
        e.length = length;
        if(length) memcpy(e.data.data(), bytes, length < 20 ? length : 20);
    }
};
State live, snapshot;
SemaphoreHandle_t lock;
struct Guard {
    Guard() { xSemaphoreTake(lock,portMAX_DELAY); }
    ~Guard() { xSemaphoreGive(lock); }
};
WebServer http(80);
NetworkUDP dns;
bool dnsActive=false;
uint32_t dnsAnswers=0, redirects=0;
HWCDC usb;
NimBLECharacteristic* tx;
Join network;
bool saveError=false;
bool mdnsActive=false;

bool viaAP() {
    return (WiFi.getMode() & WIFI_AP) && http.client().localIP()==WiFi.softAPIP();
}

void captiveDns() {
    if(!dnsActive) return;
    static uint8_t packet[1460];
    for(int n=0;n<4;n++) {
        int size=dns.parsePacket();
        if(size<=0) break;
        const IPAddress ap=WiFi.softAPIP();
        const IPAddress client=dns.remoteIP();
        // The soft AP uses the default /24. Never answer a home LAN request.
        if(client[0]!=ap[0] || client[1]!=ap[1] || client[2]!=ap[2] ||
           size>int(sizeof packet)) { dns.clear(); continue; }
        const uint8_t address[]={ap[0],ap[1],ap[2],ap[3]};
        int got=dns.read(packet,size);
        if(got!=size) { dns.clear(); continue; }
        size_t length=dnsReply(packet,got,address);
        if(length && dns.beginPacket(client,dns.remotePort())) {
            dns.write(packet,length);
            if(dns.endPacket()) ++dnsAnswers;
        }
    }
}

void redirectPortal() {
    ++redirects;
    http.sendHeader("Cache-Control","no-store");
    http.sendHeader("Location",String("http://")+WiFi.softAPIP().toString()+"/setup",true);
    http.send(302,"text/plain","");
}

void servePage() {
    if(viaAP()) {
        const String ip=WiFi.softAPIP().toString();
        const String host=http.hostHeader();
        if(host.length() && host!=ip && host!=ip+":80") {
            redirectPortal();
            return;
        }
    }
    http.sendHeader("Cache-Control","no-store");
    http.send_P(200,"text/html; charset=utf-8",dashboard);
}

void openSetup() {
    if(!WiFi.softAP(apName,apPassword)) Serial.println("Wi-Fi AP failed");
    else {
        dnsActive=dns.begin(WiFi.softAPIP(),53);
        if(!dnsActive) Serial.println("Captive DNS unavailable");
        Serial.printf("%s : http://%s/\n",apName,WiFi.softAPIP().toString().c_str());
    }
}

void associate(const Credentials& c) {
    if(mdnsActive) { MDNS.end(); mdnsActive=false; }
    WiFi.disconnect(false,true,300);
    if(c.ssid[0]) WiFi.begin(c.ssid,c.key[0] ? c.key : nullptr);
}

void startWifi() {
    WiFi.persistent(false); // keep unverified credentials out of the SDK's flash storage
    WiFi.setHostname("g15-lab");
    WiFi.mode(WIFI_AP_STA);
    WiFi.setAutoReconnect(false);
    openSetup();
    Preferences prefs;
    if(prefs.begin("g15-net",false)) {
        Credentials c{};
        if(prefs.isKey("profile") && prefs.getBytesLength("profile")==sizeof c &&
           prefs.getBytes("profile",&c,sizeof c)==sizeof c && c.valid()) network.saved=c;
        prefs.end();
    }
    network.since=millis();
    if(network.saved.ssid[0]) associate(network.saved);
}

void wifiTick() {
    bool hasIP=WiFi.status()==WL_CONNECTED && WiFi.localIP()!=IPAddress(0,0,0,0);
    if(hasIP && network.phase==Join::Trying) hasIP=WiFi.SSID()==network.pending.ssid;
    switch(network.tick(millis(),hasIP)) {
    case Action::Connect: associate(network.pending); break;
    case Action::Failed:
    case Action::Reconnect:
        if(!(WiFi.getMode() & WIFI_AP)) openSetup();
        associate(network.saved);
        break;
    case Action::Save: {
        Preferences prefs;
        saveError=!prefs.begin("g15-net",false) ||
            prefs.putBytes("profile",&network.saved,sizeof network.saved)!=sizeof network.saved;
        prefs.end();
        if(saveError) Serial.println("Wi-Fi profile not saved");
        [[fallthrough]];
    }
    case Action::Online:
        mdnsActive=MDNS.begin("g15-lab");
        if(mdnsActive) MDNS.addService("http","tcp",80);
        Serial.printf("LAN : http://%s/\n",WiFi.localIP().toString().c_str());
        usb.printf("LAN : http://%s/\n",WiFi.localIP().toString().c_str());
        break;
    case Action::CloseAP:
        dns.stop();
        dnsActive=false;
        WiFi.mode(WIFI_STA);
        break;
    case Action::Wait: break;
    }
}

void configureWifi() {
    http.sendHeader("Cache-Control","no-store");
    if(!viaAP() || http.header("X-G15-Setup")!="1") {
        http.send(403,"text/plain","G15-Lab only");
        return;
    }
    if(network.busy()) { http.send(409,"text/plain","Busy"); return; }
    const String ssid=http.arg("ssid"), key=http.arg("key");
    if(!http.hasArg("key") || ssid.length()!=strlen(ssid.c_str()) ||
       key.length()!=strlen(key.c_str()) || !network.submit(ssid.c_str(),key.c_str(),millis())) {
        http.send(400,"text/plain","Invalid Wi-Fi settings");
        return;
    }
    http.send(202,"text/plain","Connecting");
}

struct Link : NimBLEServerCallbacks {
    void onConnect(NimBLEServer* server,NimBLEConnInfo& info) override {
        {
            Guard guard;
            if(live.peer==offline) {
                live.peer=info.getConnHandle();
                live.subscribed=false;
                live.robot.disconnect();
                return;
            }
        }
        server->disconnect(info.getConnHandle());
    }
    void onDisconnect(NimBLEServer*,NimBLEConnInfo& info,int) override {
        {
            Guard guard;
            if(live.peer!=info.getConnHandle()) return;
            live.peer=offline;
            live.subscribed=false;
            live.robot.disconnect();
        }
        NimBLEDevice::startAdvertising();
    }
} linkCallbacks;

struct Channel : NimBLECharacteristicCallbacks {
    void onSubscribe(NimBLECharacteristic*,NimBLEConnInfo& info,uint16_t value) override {
        Guard guard;
        if(live.peer==info.getConnHandle()) live.subscribed=(value&1)!=0;
    }
    void onWrite(NimBLECharacteristic* ch,NimBLEConnInfo& info) override {
        const auto bytes=ch->getValue();
        Frame out{};
        {
            Guard guard;
            if(live.peer!=info.getConnHandle()) return;
            auto result=live.robot.receive(bytes.data(),bytes.size(),out);
            const bool bad=result==Result::Rejected || result==Result::Unknown;
            if(bad) live.rejected++;
            live.log(result==Result::Rejected?"ERR":result==Result::Unknown?"?":"RX",
                     bytes.data(),bytes.size());
            if(result!=Result::Reply) return;
            if(!live.subscribed) { live.missed++; return; }
        }
        // Never hold the model lock while calling the BLE stack or serving HTTP.
        const bool sent=tx->notify(out.data(),out.size(),info.getConnHandle());
        Guard guard;
        if(!sent) live.missed++;
        live.log(sent?"TX":"FAIL",out.data(),out.size());
    }
} channel;

void startBle() {
    NimBLEDevice::init(bleName);
    auto* server=NimBLEDevice::createServer();
    server->setCallbacks(&linkCallbacks,false);
    auto* service=server->createService("FFF0");
    tx=service->createCharacteristic("FFF1",NIMBLE_PROPERTY::NOTIFY,20);
    tx->setCallbacks(&channel);
    auto* rx=service->createCharacteristic("FFF2",NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR);
    rx->setCallbacks(&channel);
    auto* adv=NimBLEDevice::getAdvertising();
    adv->addServiceUUID(service->getUUID());
    adv->setName(bleName);
    if(!adv->start()) Serial.println("BLE advertising failed");
}

template<class T> void arrayJson(String& json,const T* values,int size) {
    json+='[';
    for(int i=0;i<size;i++) {
        if(i) json+=',';
        json+=String(int(values[i]));
    }
    json+=']';
}

void sendState() {
    { Guard guard; snapshot=live; }
    const auto& g=snapshot.robot;
    String json;
    json.reserve(4608);
    char header[240];
    snprintf(header,sizeof(header),"{\"link\":%d,\"notify\":%d,\"ready\":%d,\"direct\":%d,\"buttons\":%u,"
                "\"chest\":%u,\"routine\":%u,\"count\":%lu,\"rejected\":%lu,\"missed\":%lu,",
                snapshot.peer!=offline,snapshot.subscribed,g.ready,g.direct,
                unsigned(g.buttons),unsigned(g.chest),unsigned(g.routine),
                (unsigned long)snapshot.count,(unsigned long)snapshot.rejected,(unsigned long)snapshot.missed);
    json+=header;
    char wifi[170];
    snprintf(wifi,sizeof wifi,"\"setup\":%d,\"joining\":%d,\"failed\":%d,\"saveError\":%d,\"ip\":\"%s\",",
             viaAP(),network.busy(),network.failed,saveError,
             network.online()?WiFi.localIP().toString().c_str():"");
    json+=wifi;
    json+="\"pose\":"; arrayJson(json,g.pose+1,4);
    json+=",\"wheels\":"; arrayJson(json,g.wheels,2);
    json+=",\"rgb\":"; arrayJson(json,g.rgb,3);
    json+=",\"lights\":"; arrayJson(json,g.lights+1,4);
    json+=",\"log\":[";
    const char hex[]="0123456789ABCDEF";
    for(size_t i=0;i<history && i<snapshot.count;i++) {
        const auto& e=snapshot.events[(snapshot.count-1-i)%history];
        if(i) json+=',';
        json+='['; json+=String(e.time); json+=",\""; json+=e.kind; json+="\",\"";
        for(int j=0;j<20 && j<e.length;j++) {
            if(j) json+=' ';
            json+=hex[e.data[j]>>4]; json+=hex[e.data[j]&15];
        }
        json+="\","; json+=String(e.length); json+=']';
    }
    json+="]}";
    http.sendHeader("Cache-Control","no-store");
    http.send(200,"application/json",json);
}

void input() {
    const String button=http.arg("button");
    const String joint=http.arg("joint");
    const String value=http.arg("value");
    int status=400;
    {
        Guard guard;
        if(button.length()==1 && button[0]>='0' && button[0]<='3') {
            int i=button[0]-'0';
            live.robot.buttons |= 1u<<i;
            live.pressedAt[i]=millis();
            status=204;
        } else if(joint.length()==1 && joint[0]>='0' && joint[0]<='3' &&
                  value.length() && value.length()<=3 && strspn(value.c_str(),"0123456789")==value.length()
                  && value.toInt()<=255) {
            if(live.robot.direct) status=409;
            else {
                live.robot.pose[1+joint[0]-'0']=value.toInt();
                status=204;
            }
        }
    }
    http.send(status,"text/plain","");
}
}

void setup() {
    Serial.begin(115200);
    usb.begin(115200);
    lock=xSemaphoreCreateMutex();
    if(!lock) abort();
    startWifi();
    startBle();
    static const char* headers[]={"X-G15-Setup"};
    http.collectHeaders(headers,1);
    http.on("/wifi",HTTP_POST,configureWifi);
    http.on("/",HTTP_GET,servePage);
    http.on("/setup",HTTP_GET,servePage);
    // Includes Android /generate_204, Apple /hotspot-detect.html and Windows /connecttest.txt.
    http.onNotFound([]{
        if(viaAP() && (http.method()==HTTP_GET || http.method()==HTTP_HEAD)) redirectPortal();
        else http.send(404,"text/plain","Not found");
    });
    http.on("/state",HTTP_GET,sendState);
    http.on("/input",HTTP_POST,input);
    http.begin();
}

void loop() {
    static uint8_t previous[3]={255,255,255};
    uint8_t color[3];
    {
        Guard guard;
        memcpy(color,live.robot.rgb,sizeof color);
        for(int i=0;i<4;i++)
            if(uint32_t(millis()-live.pressedAt[i])>=1000) live.robot.buttons &= ~(1u<<i);
    }
    if(memcmp(color,previous,sizeof color)!=0) {
        // DevKitC-1 v1.2: onboard addressable LED on GPIO8, at reduced brightness.
        rgbLedWrite(RGB_BUILTIN,color[0]*3,color[1]*3,color[2]*3);
        memcpy(previous,color,sizeof color);
    }
    captiveDns();
    http.handleClient();
    wifiTick();
    if(usb.available() && usb.read()=='?') {
        usb.printf("Portal DNS %s | answers %lu | redirects %lu\n",dnsActive?"on":"off",
                   (unsigned long)dnsAnswers,(unsigned long)redirects);
        usb.printf("G15 Lab | AP %s | LAN %s | BLE %s | uptime %lu ms\n",
                   WiFi.softAPIP().toString().c_str(),WiFi.localIP().toString().c_str(),
                   NimBLEDevice::getAdvertising()->isAdvertising()?"advertising":"not advertising",
                   (unsigned long)millis());
    }
    delay(2);
}
