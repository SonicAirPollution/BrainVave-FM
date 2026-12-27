/* GPL-3.0-only. Exercise the exact Felucca store, with simulated flash. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define _Static_assert(x,y) typedef char static_assertion[(x)?1:-1]
#include "../firmware/src/storage.c"
static uint8_t flash[1<<20];
static int st_read(uint32_t off,void*d,uint32_t n){if(off+n>sizeof flash)return -1;memcpy(d,flash+off,n);return 0;}
static int st_erase(uint32_t off){if(off+4096>sizeof flash||off%4096)return -1;memset(flash+off,255,4096);return 0;}
static int st_prog(uint32_t off,const void*s,uint32_t n){if(off+n>sizeof flash)return -1;for(unsigned i=0;i<n;i++)flash[off+i]&=((const uint8_t*)s)[i];return 0;}
#define OK(x) do{if(!(x)){printf("line %d failed: %s\n",__LINE__,#x);return 1;}}while(0)
static uint8_t snapshot[1<<20],payload[3840],out[3840];
int main(void){
 memset(flash,255,sizeof flash);
 for(int obj=0;obj<OBJ_TW_TAKE;obj++){
  if(obj==OBJ_FM6BANK)continue;
  memset(payload,0x44+obj,100);
  OK(st_save(obj,payload,100)==0);
 }
 memcpy(snapshot,flash,sizeof flash);
 for(int obj=OBJ_TW_TAKE;obj<=OBJ_TW_LFO;obj++){
   memset(payload,obj,3840);OK(st_save(obj,payload,3840)==0);
   memset(payload,obj+1,3840);OK(st_save(obj,payload,3840)==0);
   OK(st_load(obj,out,sizeof out)==3840&&!memcmp(payload,out,3840));
   st_hdr_t h;int current=st_current(obj,&h);OK(current>=0);
   flash[st_sector(obj,current)+ST_PAYLOAD_OFF]^=1;
   OK(st_load(obj,out,sizeof out)==3840&&out[0]==obj);
 }
 OK(!memcmp(flash,snapshot,0xe8000));
 OK(!memcmp(flash+0xf0000,snapshot+0xf0000,sizeof flash-0xf0000));
 puts("Four independent Twinwave A/B pairs preserve all native Felucca flash regions; redundant CRC recovery passed.");
 return 0;
}

