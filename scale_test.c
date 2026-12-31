#include "scale.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// Every input column or row should contribute at typical window sizes.
// A constant background must stay flat even at non-integer magnifications.
static void check_axis(int src,int dst){
    Tap taps[4096];
    int seen[1280]={0};
    uint32_t line[1280], result[4096];
    make_axis(taps,dst,src);
    for(int i=0;i<dst;i++){
        Tap t=taps[i];
        assert(t.lo>=0 && t.lo<=t.hi && t.hi<src && t.weight<=255);
        seen[t.lo]++;
        if(t.weight)seen[t.hi]++;
    }
    for(int i=0;i<src;i++){
        assert(seen[i]);
        line[i]=0x27e2d9;
    }
    scale_row(result,line,line,taps,dst,157);
    for(int i=0;i<dst;i++)assert(result[i]==0x27e2d9);
}
int main(void){
    for(uint32_t v=0;v<=0xffffffu;v++) {
        uint32_t expected=((v>>16)*7/8<<16) | (((v>>8)&255)*7/8<<8) | ((v&255)*7/8);
        assert(fade_rgb(v)==expected);
    }
    uint32_t white=0xffffff;
    for(int tick=0;tick<40;tick++)white=fade_rgb(white);
    assert(white==0);
    puts("Passed: all RGB values decay per channel, white reaches black");
    int widths[]={800,1024,1211,1264,1280,1366,1920,2560,3840};
    for(unsigned i=0;i<sizeof widths/sizeof *widths;i++){
        check_axis(1280,widths[i]);
        check_axis(720,widths[i]*9/16);
    }
    for(unsigned t=0;t<256;t++){
        assert(blend(0xffffff,0xffffff,t)==0xffffff);
        assert(blend(0xff00ff,0x00ff00,t)==((255*(256-t)+128)/256)*0x10001+((255*t+128)/256)*256);
    }
    puts("Passed: no skipped columns or rows, uniform colors and channel isolation");
}
