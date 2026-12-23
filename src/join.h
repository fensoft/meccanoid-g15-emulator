#pragma once
#include <cstdint>
#include <cstring>

struct Credentials {
    char ssid[33]{};
    char key[65]{};
    bool valid() const {
        if(ssid[32] || key[64] || !ssid[0]) return false;
        size_t n=strlen(key);
        return n==0 || (n>=8 && n<=63) ||
               (n==64 && strspn(key,"0123456789abcdefABCDEF")==64);
    }
};

enum class Action { Wait, Connect, Save, Failed, Online, CloseAP, Reconnect };

// The caller owns radio I/O. Only a successful trial replaces the saved profile.
struct Join {
    Credentials saved{}, pending{};
    enum Phase { Idle, Queued, Trying, Connected, LanOnly } phase=Idle;
    bool failed=false;
    uint32_t since=0;

    bool busy() const { return phase==Queued || phase==Trying; }
    bool online() const { return phase==Connected || phase==LanOnly; }

    bool submit(const char* ssid,const char* key,uint32_t now) {
        if(busy() || strlen(ssid)>32 || strlen(key)>64) return false;
        Credentials c{};
        strcpy(c.ssid,ssid);
        strcpy(c.key,key);
        if(!c.valid()) return false;
        pending=c;
        failed=false;
        phase=Queued;
        since=now;
        return true;
    }

    Action tick(uint32_t now,bool hasIP) {
        uint32_t elapsed=now-since;
        if(phase==Queued) {
            if(elapsed<300) return Action::Wait; // send HTTP response before switching channels
            phase=Trying;
            since=now;
            return Action::Connect;
        }
        if(phase==Trying) {
            if(hasIP) {
                saved=pending;
                pending={};
                phase=Connected;
                since=now;
                return Action::Save;
            }
            if(elapsed<20000) return Action::Wait;
            pending={};
            failed=true;
            phase=Idle;
            since=now;
            return Action::Failed;
        }
        if(hasIP) {
            if(!online()) {
                phase=Connected;
                since=now;
                return Action::Online;
            }
            if(phase==Connected && elapsed>=90000) {
                phase=LanOnly;
                return Action::CloseAP;
            }
        } else if(saved.ssid[0] && (online() || elapsed>=30000)) {
            phase=Idle;
            since=now;
            return Action::Reconnect;
        }
        return Action::Wait;
    }
};
