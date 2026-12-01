#pragma once
#include <NetworkClientSecure.h>
#include <esp_ota_ops.h>
#include <mbedtls/sha256.h>
#include <time.h>
#include "ota_ca.h"
#include "ota_policy.h"
#define DECK_RELEASE_BUILD deck_ota_version_build(UI_DECK_VER)
static const char *ota_site="https://oznlab.com/klipper-smartdeck/install/";
struct DeckOtaEvent {bool available,supported,busy;int progress;char version[48],message[192];};
static QueueHandle_t ota_events;
static std::atomic<int> ota_action{0};
static std::atomic<bool> ota_flash_window{false},ota_flash_ack{false};
static void ota_emit(DeckOtaEvent &e,const char *message,bool busy=false,int progress=-1){
 if(progress<0||progress%10==0)Serial.printf("[ota] %s progress=%d version=%s\n",message,progress,e.version);
 strlcpy(e.message,message,sizeof(e.message));e.busy=busy;e.progress=progress;xQueueOverwrite(ota_events,&e);
}
static bool ota_idle(){return deck_ota_idle(moon_online,moon_ready,moon_print_busy,millis(),moon_status_at);}
static void ota_worker(void*){
 const esp_partition_t *running=esp_ota_get_running_partition(),*target=esp_ota_get_next_update_partition(nullptr);
 DeckOtaEvent event={};event.supported=target&&running&&target->address!=running->address;
 ota_emit(event,"Connect to Wi-Fi to check for updates.");
 String base=String(ota_site)+"firmware/"+moon_encode(DECK_BOARD_ID)+"/",sha,path;
 size_t bytes=0;uint32_t build=0,last_check=0;bool attempted=false,ntp=false;
 for(;;){
  int action=ota_action.exchange(0);
  if(WiFi.status()!=WL_CONNECTED){if(action)ota_emit(event,"Connect to Wi-Fi, then check again.");vTaskDelay(pdMS_TO_TICKS(500));continue;}
  if(!ntp){configTime(0,0,"pool.ntp.org","time.cloudflare.com");ntp=true;}
  if(!action && (!attempted||millis()-last_check>6UL*60*60*1000))action=1;
  if(!action){vTaskDelay(pdMS_TO_TICKS(250));continue;}
  if(time(nullptr)<1735689600){ota_emit(event,"Waiting for secure network time. Check internet access if this continues.");vTaskDelay(pdMS_TO_TICKS(1000));continue;}
  if(action==1){
   attempted=true;last_check=millis();ota_emit(event,"Checking for updates...",true);
   NetworkClientSecure tls;tls.setCACert(ota_ca);tls.setHandshakeTimeout(8);HTTPClient http;
   http.setConnectTimeout(5000);http.setTimeout(5000);http.setReuse(false);
   String answer;int code=-1;
   if(http.begin(tls,base+"ota.json")){code=http.GET();if(code==200){MoonBody sink(answer,8192);if(http.getSize()>8192||http.writeToStream(&sink)<0||answer.length()>8192)code=-1;}}
   http.end();JsonDocument d;
   if(code!=200||deserializeJson(d,answer)){ota_emit(event,"Update check failed. Your installed firmware is unchanged.");last_check=millis()-5UL*60*60*1000-30UL*60*1000;continue;}
   uint32_t next=d["build"]|0u;size_t size=d["bytes"]|0u;String hash=d["sha256"]|"",file=d["file"]|"",version=d["version"]|"";
   if(next<=DECK_RELEASE_BUILD && String(d["board"]|"")==DECK_BOARD_ID && next>0){event.available=false;ota_emit(event,"Your screen is up to date.");continue;}
   if(!deck_ota_manifest_valid(d["board"]|"",DECK_BOARD_ID,next,DECK_RELEASE_BUILD,size,event.supported?target->size:0x300000,hash.c_str())||file!="ota-"+String(next)+".bin"||version.isEmpty()||version.length()>=sizeof(event.version)){
    ota_emit(event,"Update information is invalid for this screen.");continue;
   }
   build=next;bytes=size;sha=hash;path=base+file;strlcpy(event.version,version.c_str(),sizeof(event.version));event.available=true;
   ota_emit(event,event.supported?"A new version is available. Settings are kept. The screen briefly goes dark during installation, then restarts.":"USB update required. On your computer, go to:\noznlab.com/klipper-smartdeck/install/\nChoose your display and install the update.");continue;
  }
  if(!event.available||!event.supported){ota_emit(event,"Use the USB installer:\noznlab.com/klipper-smartdeck/install/");continue;}
  if(!ota_idle()){ota_emit(event,"Wait until the printer is idle and Moonraker is connected, then try again.");continue;}
  moon_updating=true;const uint32_t generation=++moon_generation;
  ota_emit(event,"Downloading update. Keep the screen powered.",true,0);
  bool ok=false;esp_ota_handle_t handle=0;bool started=false;
  // RGB scanout cannot remain reliable while the same flash bus is being written.
  // Download and verify in PSRAM first; hide only the short installation phase.
  uint8_t *download=(uint8_t*)heap_caps_malloc(bytes,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
  if(!download){moon_updating=false;ota_emit(event,"Not enough memory for OTA. Use the USB installer:\noznlab.com/klipper-smartdeck/install/");continue;}
  NetworkClientSecure tls;tls.setCACert(ota_ca);tls.setHandshakeTimeout(8);HTTPClient http;http.setConnectTimeout(5000);http.setTimeout(5000);http.setReuse(false);
  mbedtls_sha256_context hash;mbedtls_sha256_init(&hash);mbedtls_sha256_starts(&hash,0);
  size_t received=0;uint8_t block[2048];char hex[65]={};
  if(http.begin(tls,path)&&http.GET()==200&&http.getSize()==(int)bytes){
   auto *stream=http.getStreamPtr();uint32_t last_data=millis();int previous=-1;
   while(received<bytes&&ota_idle()&&generation==moon_generation.load()&&!moon_estop_pending){
    int available=stream->available();if(!available){if(!http.connected()||millis()-last_data>5000)break;vTaskDelay(pdMS_TO_TICKS(5));continue;}
    size_t count=std::min((size_t)available,std::min(sizeof(block),bytes-received));int got=stream->read(block,count);if(got<=0)break;
    memcpy(download+received,block,got);mbedtls_sha256_update(&hash,block,got);received+=got;last_data=millis();int pct=received*100/bytes;
    if(pct!=previous){previous=pct;ota_emit(event,"Downloading update. Keep the screen powered.",true,pct);}vTaskDelay(pdMS_TO_TICKS(1));
   }
   uint8_t digest[32];mbedtls_sha256_finish(&hash,digest);for(int i=0;i<32;i++)snprintf(hex+2*i,3,"%02x",digest[i]);
  }
  mbedtls_sha256_free(&hash);http.end();
  if(received==bytes&&sha==hex&&ota_idle()&&generation==moon_generation.load()&&!moon_estop_pending){
   ota_emit(event,"Download verified. Installing... The screen will briefly go dark.",true,100);
   vTaskDelay(pdMS_TO_TICKS(700));ota_flash_ack=false;ota_flash_window=true;uint32_t wait_at=millis();
   while(!ota_flash_ack&&millis()-wait_at<1500)vTaskDelay(pdMS_TO_TICKS(5));
   if(ota_flash_ack&&ota_idle()&&generation==moon_generation.load()&&!moon_estop_pending&&esp_ota_begin(target,OTA_WITH_SEQUENTIAL_WRITES,&handle)==ESP_OK){
    started=true;size_t written=0;
    while(written<bytes&&ota_idle()&&generation==moon_generation.load()&&!moon_estop_pending){
     size_t n=std::min(sizeof(block),bytes-written);memcpy(block,download+written,n);
     if(esp_ota_write(handle,block,n)!=ESP_OK)break;written+=n;vTaskDelay(pdMS_TO_TICKS(1));
    }
    if(written==bytes&&ota_idle()&&generation==moon_generation.load()&&!moon_estop_pending){
     esp_err_t ended=esp_ota_end(handle);started=false;
     if(ended==ESP_OK&&ota_idle()&&generation==moon_generation.load()&&!moon_estop_pending)ok=esp_ota_set_boot_partition(target)==ESP_OK;
    }
   }
  }
  if(started)esp_ota_abort(handle);free(download);
  if(ok){ota_emit(event,"Update verified. Restarting screen...",true,100);vTaskDelay(pdMS_TO_TICKS(1000));ESP.restart();}
  ota_flash_window=false;
  moon_updating=false;ota_emit(event,"Update stopped or verification failed. Current firmware and settings are unchanged. Try again when idle.");
 }
}
static void ota_start(){ota_events=xQueueCreate(1,sizeof(DeckOtaEvent));assert(ota_events);assert(xTaskCreatePinnedToCore(ota_worker,"deck_ota",12288,nullptr,1,nullptr,0)==pdPASS);}
static void ota_service(){static bool writing=false;if(writing&&!moon_updating)deck_rgb_restart();writing=moon_updating;DeckOtaEvent e;if(xQueueReceive(ota_events,&e,0)==pdTRUE)ui_ota_status(e.available,e.supported,e.busy,e.progress,e.version,e.message);}
