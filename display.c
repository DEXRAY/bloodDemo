// Browser adapter for the same software renderer used by windows.c.
#include "night.h"
static uint32_t image[720][1280];
float *buffer(void){return sky;}
uint32_t *draw(void){
    paint_night(image);
    for(int y=0;y<720;y++)for(int x=0;x<1280;x++){
        uint32_t c=image[y][x];
        image[y][x]=0xff000000u|((c&255)<<16)|(c&0xff00)|(c>>16);
    }
    return image[0];
}
