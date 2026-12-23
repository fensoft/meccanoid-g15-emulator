#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>

// One ordinary IN question. Return an AP address for A; NOERROR/no data
// for AAAA and other types. Do not copy EDNS options or cache the answer.
template<size_t N>
size_t dnsReply(uint8_t (&p)[N],size_t len,const uint8_t (&ip)[4]) {
    if(len<17 || len>N || (p[2]&0xf8) || p[4]!=0 || p[5]!=1) return 0;
    size_t i=12;
    while(i<len && p[i]!=0) {
        if(p[i]>63) return 0; // no compression pointers in the first name
        i+=1+p[i];
    }
    if(i==12 || i-12>=255 || i+5>len) return 0;
    if(p[i+3]!=0 || p[i+4]!=1) return 0;
    const bool answer=p[i+1]==0 && p[i+2]==1;
    i+=5;
    if(answer && i+16>N) return 0;
    p[2]=0x84|(p[2]&1); // response, authoritative, preserve recursion desired
    p[3]=0;
    memset(p+6,0,6);
    if(!answer) return i;
    p[7]=1;
    const uint8_t record[]={0xc0,12,0,1,0,1,0,0,0,0,0,4};
    memcpy(p+i,record,sizeof record);
    memcpy(p+i+sizeof record,ip,4);
    return i+16;
}
