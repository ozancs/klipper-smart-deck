#include "../KLIPPER_ESP32_SCREEN/src/thumbnail/thumbnail.h"
#include <cassert>
#include <cstdio>
#include <cstring>
int main(){
 assert(deck_thumbnail_path("part.gcode",".thumbs/part.png")=="/server/files/gcodes/.thumbs/part.png");
 assert(deck_thumbnail_path("folder/a.gcode",".thumbs/a #.png")=="/server/files/gcodes/folder/.thumbs/a%20%23.png");
 assert(deck_thumbnail_path("folder/a.gcode","../.thumbs/a.png")=="/server/files/gcodes/.thumbs/a.png");
 assert(deck_thumbnail_path("a.gcode","../secret").empty());
 assert(deck_thumbnail_path("a.gcode","/etc/passwd").empty());
 assert(deck_thumbnail_path("a.gcode","http://host/a.png").empty());
 assert(deck_thumbnail_path("a.gcode","bad\\file.png").empty());
 assert(deck_thumbnail_path("a.gcode","").empty());
 const unsigned char png[]={137,80,78,71,13,10,26,10,0,0,0,13,73,72,68,82,0,0,0,2,0,0,0,1,8,6,0,0,0,244,34,127,138,0,0,0,17,73,68,65,84,120,156,99,248,207,192,240,159,225,63,3,3,0,15,249,2,254,120,39,102,220,0,0,0,0,73,69,78,68,174,66,96,130};
 unsigned char pixels[96*96*2];memset(pixels,0xAA,sizeof pixels);
 assert(deck_thumbnail_decode(png,sizeof png,pixels));
 // Centered 2:1 image: red on the left, transparent on the right, dark letterbox.
 auto pixel=[&](int x,int y){int i=2*(y*96+x);return pixels[i]|pixels[i+1]<<8;};
 assert(pixel(0,24)==0xF800);assert(pixel(47,71)==0xF800);
 unsigned dark=((16>>3)<<11)|((25>>2)<<5)|(28>>3);
 assert(pixel(48,24)==dark);assert(pixel(95,95)==dark);assert(pixel(0,23)==dark);
 assert(!deck_thumbnail_decode(png,10,pixels));
 assert(!deck_thumbnail_decode(nullptr,0,pixels));
 assert(!deck_thumbnail_decode(png,512*1024+1,pixels));
 unsigned char corrupt[sizeof png];memcpy(corrupt,png,sizeof png);corrupt[sizeof png/2]^=0xFF;
 assert(!deck_thumbnail_decode(corrupt,sizeof corrupt,pixels));
 puts("Thumbnail path, PNG integrity, alpha, aspect and bounds checks passed");
}
