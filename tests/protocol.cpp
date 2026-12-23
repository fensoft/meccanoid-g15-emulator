#include <cassert>
#include <cstdio>
#include <cstring>
#include "../src/g15.h"

Frame msg(unsigned char op, unsigned char v = 0) {
    Frame f{};
    f[0] = op;
    f[1] = v;
    return f;
}

int main() {
    G15 g;
    Frame reply{};
    auto send = [&](Frame f) {
        unsigned sum = 0;
        for(int i=0;i<18;i++) sum += f[i];
        f[18] = sum >> 8; f[19] = sum;
        Result result = g.receive(f.data(), f.size(), reply);
        if(result == Result::Reply) {
            assert(reply[0] == f[0]);
            unsigned total = 0;
            for(int i=0;i<18;i++) total += reply[i];
            assert(total == 256u * reply[18] + reply[19]);
        }
        return result;
    };
    Frame pin{0x1a,1,0,1};
    assert(send(msg(1)) == Result::Rejected);
    assert(g.receive(pin.data(),19,reply)==Result::Rejected);
    assert(g.receive(pin.data(),20,reply)==Result::Rejected);
    assert(send(msg(0x1a))==Result::Reply && reply[3]==255 && !g.ready);
    assert(send(pin)==Result::Reply && g.ready && reply[18]==13 && reply[19]==15);
    g.buttons=8;
    assert(send(msg(1))==Result::Reply && reply[1]==2 && reply[3]==0 && reply[8]==8 && reply[12]==5);
    assert(send(msg(2))==Result::Reply && reply[1]==1 && reply[5]==2 && reply[9]==1);
    assert(send(msg(3))==Result::Reply && reply[1]==0);
    assert(send(msg(0x20))==Result::Reply && reply[2]==0x21 && reply[5]==1);
    assert(send(msg(7))==Result::Reply && reply[1]=='G');
    assert(send(Frame{6,'L','A','B'})==Result::Applied);
    assert(send(msg(7))==Result::Reply && !memcmp(&reply[1],"LAB",4));
    assert(send(Frame{0x1f,255,1,2})==Result::Applied);
    assert(send(msg(0x20))==Result::Reply && reply[1]==255 && reply[3]==2);
    for(unsigned n=0;n<20;++n)
        assert(g.receive(pin.data(),n,reply)==Result::Rejected);
    assert(g.receive(pin.data(),21,reply)==Result::Rejected);
    assert(g.ready);
    assert(send(msg(11,3))==Result::Rejected && !g.direct);
    Frame pose{8,100,101,102,103,104,105,106,107};
    assert(send(pose)==Result::Rejected);
    for(int version : {1,4}) {
        Frame mode{}, read{};
        mode.fill(version==1?1:4);
        mode[0]=11; if(version==4) mode[17]=0;
        read.fill(version==1?1:0); read[0]=9;
        assert(send(mode)==Result::Applied && !g.direct);
        assert(send(read)==Result::Reply);
        mode.fill(version==1?0:2); mode[0]=11; mode[17]=0;
        assert(send(mode)==Result::Applied && g.direct);
        assert(send(msg(10))==Result::Reply && reply[2]==mode[1] && reply[5]==mode[1]);
        pose[2]++;
        assert(send(pose)==Result::Applied);
        assert(send(read)==Result::Reply && !memcmp(&reply[1], &pose[1], 8));
    }
    assert(send(Frame{0x11,0,0,0x1f,5})==Result::Applied);
    assert(g.rgb[0]==7 && g.rgb[1]==3 && g.rgb[2]==5);
    assert(send(Frame{0x1c,1,0,1,0})==Result::Applied && g.chest==5);
    assert(send(Frame{12,0,4,0,1,7})==Result::Applied && g.lights[1]==4);
    assert(send(Frame{13,1,2,75,120,255,255})==Result::Applied);
    assert(g.wheels[0]==75 && g.wheels[1]==-120);
    assert(send(msg(0x18,8))==Result::Reply && !memcmp(&reply[3],"STOP",4));
    for(int id=0;id<256;id++) {
        assert(send(msg(0x18,id))==Result::Reply && reply[1]==id);
        assert((reply[3]!=0)==(id>0 && unsigned(id)<=G15::presetCount));
    }
    assert(send(msg(0x19,8))==Result::Applied && g.wheels[0]==0);
    Frame awake{};
    awake.fill(0x1d);
    awake[0]=0x19;
    assert(send(awake)==Result::Applied && g.routine==8);
    assert(send(msg(0x19,29))==Result::Rejected && g.routine==8);
    assert(send(msg(0x1b,1))==Result::Applied && send(msg(0x1d))==Result::Reply && reply[1]==1);
    assert(send(msg(0xfe))==Result::Unknown);
    send(Frame{13,1,1,255,255});
    g.disconnect();
    assert(!g.ready && !g.direct && !g.wheels[1] && !g.buttons);
    assert(send(msg(9))==Result::Rejected);
    assert(send(pin)==Result::Reply && g.ready);
    assert(send(msg(1))==Result::Reply && reply[8]==0);
    puts("G15 protocol: OK");
}
