#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
static inline bool deck_ota_manifest_valid(const char *board,const char *expected,uint32_t build,uint32_t current,size_t bytes,size_t capacity,const char *sha){
 if(!board||!expected||strcmp(board,expected)||build<=current||bytes<1024||bytes>capacity||!sha||strlen(sha)!=64)return false;
 for(int i=0;i<64;i++)if(!((sha[i]>='0'&&sha[i]<='9')||(sha[i]>='a'&&sha[i]<='f')))return false;
 return true;
}
static inline bool deck_ota_idle(bool online,bool ready,bool busy,uint32_t now,uint32_t status){return online&&ready&&!busy&&status&&(uint32_t)(now-status)<3000;}
