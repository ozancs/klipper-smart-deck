#include "../KLIPPER_ESP32_SCREEN/ota_policy.h"
#include <cassert>
#include <cstdio>
int main(){const char *sha="0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";
 assert(deck_ota_manifest_valid("A","A",14,13,2000000,3145728,sha));
 assert(!deck_ota_manifest_valid("B","A",14,13,2000000,3145728,sha));
 assert(!deck_ota_manifest_valid("A","A",13,13,2000000,3145728,sha));
 assert(!deck_ota_manifest_valid("A","A",12,13,2000000,3145728,sha));
 assert(!deck_ota_manifest_valid("A","A",14,13,4000000,3145728,sha));
 assert(!deck_ota_manifest_valid("A","A",14,13,50,3145728,sha));
 assert(!deck_ota_manifest_valid("A","A",14,13,2000000,3145728,"bad"));
 assert(!deck_ota_manifest_valid("A","A",14,13,2000000,3145728,"z123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef"));
 assert(deck_ota_idle(true,true,false,10000,9000));
 assert(!deck_ota_idle(false,true,false,10000,9000));
 assert(!deck_ota_idle(true,false,false,10000,9000));
 assert(!deck_ota_idle(true,true,true,10000,9000));
 assert(!deck_ota_idle(true,true,false,10000,6000));
 assert(!deck_ota_idle(true,true,false,10000,0));
 assert(deck_ota_idle(true,true,false,10,0xfffffff0u));
 puts("15 OTA model, version, size, hash and printer-state policy checks passed");
}
