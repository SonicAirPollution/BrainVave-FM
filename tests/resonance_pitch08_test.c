#include <stdio.h>
#include <string.h>
#include "../firmware/twinwave/pitch_hint.h"
#define OK(x) do{if(!(x)){printf("line %d %s\n",__LINE__,#x);return 1;}}while(0)
int main(void){
 char b[8];uint8_t g,prev;
 OK(pitch_hint(440000,b,&g)==69&&!strcmp(b,"A4")&&g==255);
 OK(pitch_hint(220000,b,&g)==57&&!strcmp(b,"A3")&&g==255);
 OK(pitch_hint(110000,b,&g)==45&&!strcmp(b,"A2")&&g==255);
 OK(pitch_hint(27500,b,&g)==21&&!strcmp(b,"A0")&&g==255);
 pitch_hint(0,b,&g);OK(!b[0]&&!g);
 pitch_hint(447000,b,&g);prev=g;pitch_hint(442000,b,&g);OK(g>prev&&g<255);
 pitch_hint(438000,b,&g);prev=g;pitch_hint(440000,b,&g);OK(g>prev&&g==255);
 pitch_hint(261626,b,&g);OK(!strcmp(b,"C4")&&g>=254);
 pitch_hint(7830,b,&g);OK(!strcmp(b,"B-2")&&g>72&&g<255);
 for(unsigned f=10;f<=640000;f+=1){pitch_hint(f,b,&g);OK(g>=72&&b[0]);}
 OK(pitch_ink(0,0xffff,255)==0xffff);OK(pitch_ink(0x1234,0xffff,0)==0x1234);
 puts("Pitch classes, subaudio octaves, fade, zero and full-brightness exact A440: PASS");return 0;
}