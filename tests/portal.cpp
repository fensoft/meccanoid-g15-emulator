#include <cassert>
#include <cstdio>
#include <cstring>
#include "../src/portal.h"

int main(){
    const uint8_t ip[]={192,168,4,1};
    const uint8_t request[]={0x6a,5,1,0,0,1,0,0,0,0,0,1,
        7,'c','a','p','t','i','v','e',5,'a','p','p','l','e',3,'c','o','m',0,0,1,0,1,
        0,0,41,4,208,0,0,0,0,0,0};
    uint8_t packet[512]{};
    constexpr size_t end=sizeof(request)-11;
    auto reset=[&](){memcpy(packet,request,sizeof request);};
    for(size_t n=0;n<end;n++){
        reset();
        assert(!dnsReply(packet,n,ip));
    }
    reset();
    assert(dnsReply(packet,sizeof request,ip)==end+16);
    assert(packet[0]==0x6a && packet[1]==5 && packet[2]==0x85 && packet[3]==0);
    assert(packet[7]==1 && packet[11]==0);
    assert(packet[end]==0xc0 && packet[end+1]==12 && !memcmp(packet+end+12,ip,4));
    assert(!dnsReply(packet,end+16,ip)); // never respond to responses
    reset(); packet[end-3]=28; // AAAA: no IPv6 address
    assert(dnsReply(packet,sizeof request,ip)==end && !packet[7]);
    reset(); packet[12]=0xc0; assert(!dnsReply(packet,sizeof request,ip));
    reset(); packet[5]=2; assert(!dnsReply(packet,sizeof request,ip));
    reset(); packet[end-1]=3; assert(!dnsReply(packet,sizeof request,ip));
    reset(); packet[2]=0; assert(dnsReply(packet,end,ip)==end+16 && packet[2]==0x84);
    memset(packet,0,sizeof packet);
    packet[5]=1;
    for(int i=12;i<268;i+=64)packet[i]=63;
    packet[270]=packet[272]=1;
    assert(!dnsReply(packet,273,ip));
    puts("Captive DNS: OK");
}
