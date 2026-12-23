#pragma once
#include <array>
#include <cstdint>
#include <cstring>

using Frame = std::array<uint8_t,20>;
enum class Result { Reply, Applied, Rejected, Unknown };

struct G15 {
    bool ready = false, direct = false;
    uint8_t buttons = 0, chest = 0, counter = 0, mode = 4;
    uint8_t pose[8] = {127,128,64,192,128,127,127,127};
    uint8_t lights[8]{}, rgb[3]{}, clockData[17]{};
    int wheels[2]{};
    uint8_t name[16] = {'G','1','5',' ','L','A','B'};
    // Four active logical slots on a small G15. CH3 = right, CH1 = left.
    uint8_t mapping[16] = {255,0x21,0x20,0,1,255,255,255,255,255,255,255,255,255,255,255};
    uint8_t routine = 0;
    static constexpr const char *presets[] = {
        "", "INTRODUCE", "HI FIVE", "JOKE", "WALK WITH ME", "EXERCISE",
        "DANCE", "KUNG FU", "STOP", "VOLUMESSSS", "SYSTEM CHECK", "USER NAME",
        "ROBOT NAME", "FORWARD", "BACKWARD", "LEFT", "RIGHT", "TURN AROUND"
    };
    static constexpr unsigned presetCount = sizeof(presets)/sizeof(*presets)-1;

    void disconnect() {
        ready = direct = false;
        mode = 4;
        wheels[0] = wheels[1] = buttons = routine = 0;
    }

    static unsigned sum(const uint8_t* b) {
        unsigned s = 0;
        for(int i=0;i<18;i++) s += b[i];
        return s;
    }

    Result receive(const uint8_t* b, size_t len, Frame& out) {
        if(len != 20 || sum(b) != 256u*b[18]+b[19]) return Result::Rejected;
        if(!ready && b[0]!=0x1a) return Result::Rejected;
        out = {};
        out[0] = b[0];
        ++counter;
        switch(b[0]) {
        case 0x1a:
            disconnect();
            ready = b[1]==1 && b[2]==0 && b[3]==1;
            if(ready) {
                out[1]=out[3]=1;
                memset(&out[5],255,13);
            } else {
                out[2]=1; out[3]=255;
            }
            break;
        case 1:
            out[1]=2; out[2]=0; out[3]=0; out[4]=10; // G15, US English, 0.10 (synthetic)
            out[5]=counter; out[8]=buttons; out[9]=chest;
            out[12]=5; out[14]=presetCount;
            break;
        case 2:
            out[1]=out[2]=out[9]=out[10]=1;
            out[5]=2;
            break;
        case 3: break;
        case 6: memcpy(name,b+1,16); return Result::Applied;
        case 7: memcpy(&out[1],name,16); break;
        case 8:
            if(!direct) return Result::Rejected;
            memcpy(pose,b+1,8);
            return Result::Applied;
        case 9: memcpy(&out[1],pose,8); break;
        case 0x0a: memset(&out[2],mode,4); break;
        case 0x0b:
            if(b[1]!=0 && b[1]!=1 && b[1]!=2 && b[1]!=4) return Result::Rejected;
            mode=b[1];
            direct = mode==0 || mode==2;
            return Result::Applied;
        case 0x0c:
            for(int i=0;i<8;i++) lights[i]=b[i+1]&7;
            return Result::Applied;
        case 0x0d:
            for(int i=0;i<2;i++)
                wheels[i]=(b[i+1]==1 ? 1 : b[i+1]==2 ? -1 : 0)*b[i+3];
            return Result::Applied;
        case 0x11:
            rgb[0]=b[3]&7; rgb[1]=(b[3]>>3)&7; rgb[2]=b[4]&7;
            return Result::Applied;
        case 0x18:
            out[1]=b[1];
            if(b[1]<=presetCount) memcpy(&out[3],presets[b[1]],strlen(presets[b[1]]));
            break;
        case 0x19:
            // v4 SendAwake fills all 17 payload bytes, not a preset numbered 29.
            if(b[1]==0x1d) {
                for(int i=2;i<=17;i++) if(b[i]!=0x1d) return Result::Rejected;
                return Result::Applied;
            }
            if(b[1]==0 || b[1]>presetCount) return Result::Rejected;
            routine=b[1];
            if(routine==8) wheels[0]=wheels[1]=0;
            return Result::Applied;
        case 0x1b: memcpy(clockData,b+1,17); return Result::Applied;
        case 0x1c:
            chest=0;
            for(int i=0;i<4;i++) if(b[i+1]) chest |= 1u<<i;
            return Result::Applied;
        case 0x1d: memcpy(&out[1],clockData,17); break;
        case 0x1f: memcpy(mapping,b+1,16); return Result::Applied;
        case 0x20: memcpy(&out[1],mapping,16); break;
        default: return Result::Unknown;
        }
        unsigned s=sum(out.data());
        out[18]=s>>8;
        out[19]=s&255;
        return Result::Reply;
    }
};
