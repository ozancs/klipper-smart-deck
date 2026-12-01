#include "thumbnail.h"
#include "lodepng.h"
#include <stdlib.h>
#include <string.h>
#include <vector>
std::string deck_thumbnail_path(const std::string &file,const std::string &relative) {
  if(file.empty()||relative.empty()||file.size()>511||relative.size()>511||file[0]=='/'||relative[0]=='/')return {};
  std::string joined=file.substr(0,file.find_last_of('/')==std::string::npos?0:file.find_last_of('/')+1)+relative;
  std::vector<std::string> parts;size_t start=0;
  for(size_t i=0;i<=joined.size();++i)if(i==joined.size()||joined[i]=='/') {
    std::string part=joined.substr(start,i-start);start=i+1;
    if(part.empty()||part==".")continue;
    if(part=="..") {if(parts.empty())return {};parts.pop_back();continue;}
    for(unsigned char c:part)if(c<32||c==127||c==':'||c=='\\')return {};
    parts.push_back(part);
  }
  if(parts.empty())return {};
  std::string result="/server/files/gcodes/";const char *hex="0123456789ABCDEF";
  for(size_t i=0;i<parts.size();++i){if(i)result+='/';for(unsigned char c:parts[i]){
    if((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_'||c=='.'||c=='~')result+=c;
    else {result+='%';result+=hex[c>>4];result+=hex[c&15];}
  }}return result;
}
bool deck_thumbnail_decode(const uint8_t *png,size_t size,uint8_t *out) {
  if(!png||!out||size>512*1024)return false;
  LodePNGState state;lodepng_state_init(&state);unsigned w=0,h=0;
  unsigned error=lodepng_inspect(&w,&h,&state,png,size);
  if(error||!w||!h||w>512||h>512){lodepng_state_cleanup(&state);return false;}
  unsigned char *rgba=nullptr;
  error=lodepng_decode(&rgba,&w,&h,&state,png,size);lodepng_state_cleanup(&state);
  if(error||!rgba){free(rgba);return false;}
  // Fit without stretching. Composite transparency on the dashboard background.
  unsigned dw=w>=h?96:(w*96/h),dh=h>=w?96:(h*96/w);if(!dw)dw=1;if(!dh)dh=1;
  for(unsigned y=0;y<96;++y)for(unsigned x=0;x<96;++x){
    unsigned red=16,green=25,blue=28;
    unsigned left=(96-dw)/2,top=(96-dh)/2;
    if(x>=left&&x<left+dw&&y>=top&&y<top+dh){
      const unsigned char *p=rgba+4*((y-top)*h/dh*w+(x-left)*w/dw);unsigned a=p[3];
      red=(p[0]*a+red*(255-a)+127)/255;green=(p[1]*a+green*(255-a)+127)/255;blue=(p[2]*a+blue*(255-a)+127)/255;
    }
    uint16_t v=((red>>3)<<11)|((green>>2)<<5)|(blue>>3);size_t i=2*(y*96+x);out[i]=v&255;out[i+1]=v>>8;
  }free(rgba);return true;
}
