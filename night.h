#ifndef GENESIS_NIGHT
#define GENESIS_NIGHT
#include <stdint.h>
#include "scale.h"
#define SKYLEN (16+8192*8)
#define SHORE 602
static float sky[SKYLEN];
static uint32_t night[SHORE][1280], light[SHORE][1280];
static uint32_t palette[]={0xffb334,0xff235e,0x21e5ff,0xa263ff,0x37ff96,0xff481c,0xfff4da};
static unsigned noise(unsigned v){
    v^=v>>16;v*=0x7feb352du;v^=v>>15;v*=0x846ca68bu;return v^(v>>16);
}
static uint32_t tint(uint32_t c,int a){
    return ((((c&0xff00ffu)*a)>>8)&0xff00ffu)|((((c&0xff00u)*a)>>8)&0xff00u);
}
static uint32_t add_rgb(uint32_t c,uint32_t d){
    unsigned r=(c>>16)+(d>>16),g=((c>>8)&255)+((d>>8)&255),b=(c&255)+(d&255);
    return ((r>255?255:r)<<16)|((g>255?255:g)<<8)|(b>255?255:b);
}
static void halo(uint32_t plane[][1280],int x,int y,int radius,uint32_t c,int power){
    int rr=radius*radius;
    for(int j=-radius;j<=radius;j++){
        if((unsigned)(y+j)>=SHORE)continue;
        for(int i=-radius;i<=radius;i++){
            int d=i*i+j*j;
            if(d>=rr || (unsigned)(x+i)>=1280)continue;
            int k=power*(rr-d)/(rr+16*d);
            uint32_t *p=&plane[y+j][x+i];
            *p=add_rgb(*p,tint(c,k));
        }
    }
}
static void init_night(void){
    for(int y=0;y<SHORE;y++)for(int x=0;x<1280;x++){
        int k=y*y*255/(SHORE*SHORE);
        uint32_t c=blend(0x020416,0x25356b,k);
        if(y>375)c=blend(c,0xad546a,(y-375)*(y-375)/260);
        night[y][x]=c;
        light[y][x]=0;
    }
    for(unsigned i=1;i<950;i++){
        int x=noise(i)%1280,y=noise(i+1000)%490;
        halo(night,x,y,i%23?1:4,0xb7dcff,20+noise(i+3000)%115);
    }
    // Backlit buildings, roof beacons and quay lamps.
    for(int layer=0;layer<3;layer++){
        for(int x=0;x<1280;){
            unsigned h=noise(x+500*layer+27);
            int w=12+h%32, top=464+layer*42+(h>>8)%55;
            if(layer==1 && h%5==0)top-=65;
            int mast=(layer==1 && h%4==0)?28:0;
            uint32_t wall=layer==0?0x232441:layer==1?0x10162e:0x070b1e;
            for(int j=0;j<w && x+j<1280;j++){
                int edge=top+(j<4||j>=w-4?6:0);
                if(mast && j==w/2)edge-=mast;
                for(int y=edge;y<SHORE;y++){
                    uint32_t c=j>w*3/4?tint(wall,177):wall;
                    if(y>top+7 && j>1 && j<w-2 && j%5<2 && y%7<3){
                        unsigned bulb=noise((x+j/5)*301+y/7);
                        if(bulb%5<2)c=tint(h%3?0xffba70:0x78cdff,40+bulb%120);
                    }
                    night[y][x+j]=c;
                }
            }
            if(mast)halo(night,x+w/2,top-mast,4,0xff3950,166);
            x+=w;
        }
    }
    for(int x=12;x<1280;x+=27)halo(night,x,598,9,0xffbd66,254);
}
static void paint_night(uint32_t screen[][1280]){
    int time=(int)sky[0];
    if(time==1)init_night();
    for(int y=0;y<SHORE;y++)for(int x=0;x<1280;x++)
        light[y][x]=fade_rgb(light[y][x]);
    for(int i=16;i<SKYLEN;i+=8){
        if(sky[i+4]<=0)continue;
        int kind=(int)sky[i+6],x=(int)sky[i],y=(int)sky[i+1];
        uint32_t c=palette[(int)sky[i+7]];
        float life=sky[i+4]/sky[i+5];
        if(kind==7){
            halo(light,x,y,116,c,(int)(life*36));
            halo(light,x,y,21,0xfff5dd,(int)(life*250));
            continue;
        }
        int bright=(int)(life*216+24);
        if(kind>=10){bright=254;c=0xffdb94;}
        if(kind==4 || kind==5 || kind==2){
            unsigned flicker=noise(i+time/3);
            bright=(flicker%4==0)?bright:bright/4;
            if(flicker%19==0)c=0xfff7da;
        }
        if(kind==5)bright=96+bright/2;
        if(kind==1 || kind==2 || kind==3 || kind==6 || kind>=10){
            int steps=kind>=10?12:5;
            for(int j=1;j<steps;j++){
                int xx=(int)(sky[i]-sky[i+2]*j/steps),yy=(int)(sky[i+1]-sky[i+3]*j/steps);
                if((unsigned)xx<1280 && (unsigned)yy<SHORE)
                    light[yy][xx]=add_rgb(light[yy][xx],tint(c,bright/2));
            }
        }
        halo(light,x,y,kind>=10?9:kind==4?2:4,c,bright);
        if(bright>150)halo(light,x,y,2,0xfff4dc,bright/2);
    }
    for(int y=0;y<SHORE;y++)for(int x=0;x<1280;x++)
        screen[y][x]=add_rgb(night[y][x],light[y][x]);
    // Distort a compressed reflection in short, horizontally coherent ripples.
    for(int y=SHORE;y<720;y++){
        int d=y-SHORE;
        for(int x=0;x<1280;x++){
            unsigned h=noise(d*3791+(x+time/3)/(5+d/9));
            int row=599-d*4-(int)(h%17);
            int col=x+(int)((h>>8)%(13+d/2))-6-d/4;
            if(col<0)col=0;
            if(col>1279)col=1279;
            uint32_t c=screen[row][col];
            screen[y][x]=add_rgb(0x030916,tint(c,73+((h>>16)%170)));
        }
    }
}
#endif
