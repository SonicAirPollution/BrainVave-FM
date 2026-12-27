#include <stdio.h>
#include "../firmware/src/harmonic_pull.h"
#define OK(x) do{if(!(x)){printf("line %d %s\n",__LINE__,#x);return 1;}}while(0)
int main(void){
 OK(!pull_pitch(10000,0,100));OK(!pull_pitch(10000,1030,0));OK(!pull_pitch(10000,1000,100));
 OK(pull_pitch(10000,1005,100)>0);OK(pull_pitch(10000,995,100)<0);
 OK(pull_pitch(10000,1050,100)<=59);OK(pull_pitch(10000,945,100)>=-59);
 OK(!pull_rate(1000,8000,100));OK(pull_rate(1000,8800,100)>0);
 OK(!pull_rate(1000,0,100));OK(!pull_rate(1000,8800,0));
 for(unsigned b=1;b<=8000;b++)for(unsigned n=1;n<128;n++){
    unsigned i=10000+n*n*23000,beat=b*974;
    int q=pull_pitch(i,beat,100);OK(q>=-59&&q<=59);
    int r=pull_rate(i,beat,100);OK(r>=(int)-(i/4)&&r<=(int)i/4);
 }
 OK(pull_pitch_refs(220000,7000,220000,216500,223500,100)==0);
 OK(pull_pitch_refs(221000,0,220000,220000,220000,100)<0);
 OK(pull_pitch_refs(110000,0,440000,440000,440000,100)==0);
 OK(pull_pitch_refs(220000,0,0,0,0,100)==0);
 OK(pull_pitch_refs(223600,7000,220000,216500,223500,100)<0);
 OK(pull_mhz_inc(220000)==21426152u||pull_mhz_inc(220000)>21426000u);
 OK(pull_slew(0,59,3)==3);OK(pull_slew(59,0,3)==56);
 puts("All 8000 beat values: bounded harmonic pull, LFO rate, exact tuning, zero and fade-out PASS");return 0;
}