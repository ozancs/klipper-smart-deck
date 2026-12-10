/* Browser-only simulator. No network or printer transport is linked. */
#include "ui_deck.h"
#include "command_guard.h"
#include <emscripten.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int px,py,down;static uint32_t pressed;static bool printing=true,paused=false;
static char last_command[160];
EMSCRIPTEN_KEEPALIVE const char *demo_last_command(void){return last_command;}
static uint16_t pixels[800*40];
EM_JS(void,paint,(int x,int y,int w,int h,const uint16_t *p),{
 const c=document.getElementById('screen').getContext('2d');const d=c.createImageData(w,h);
 for(let i=0;i<w*h;i++){const v=HEAPU16[(p>>1)+i];d.data[4*i]=((v>>11)&31)*255/31;d.data[4*i+1]=((v>>5)&63)*255/63;d.data[4*i+2]=(v&31)*255/31;d.data[4*i+3]=255;}c.putImageData(d,x,y);
});
static void flush(lv_display_t*d,const lv_area_t*a,uint8_t*p){paint(a->x1,a->y1,lv_area_get_width(a),lv_area_get_height(a),(uint16_t*)p);lv_display_flush_ready(d);}
static uint32_t ticks(void){return (uint32_t)emscripten_get_now();}
static void read_touch(lv_indev_t*i,lv_indev_data_t*d){(void)i;d->point.x=px;d->point.y=py;d->state=down?LV_INDEV_STATE_PRESSED:LV_INDEV_STATE_RELEASED;}
void demo_pointer(int x,int y,int d){px=x;py=y;if(d&&!down)pressed=ticks();down=d;}
bool deck_input_press_after(uint32_t when){return (int32_t)(pressed-when)>0;}
void deck_gcode(const char*g){
 const char*error=deck_command_error(g,printing||paused);ui_console_line(UI_CON_CMD,g);
 if(error){ui_console_line(UI_CON_ERR,error);ui_toast(error);return;}
 snprintf(last_command,sizeof(last_command),"%s",g);
 if(!strcmp(g,"PAUSE")){printing=false;paused=true;}
 if(!strcmp(g,"RESUME")){printing=true;paused=false;}
 if(!strcmp(g,"CANCEL_PRINT")){printing=false;paused=false;}
 ui_set_state(paused?"paused":printing?"printing":"standby",printing,paused,true);
 ui_console_line(UI_CON_INFO,"Simulated command. No printer is connected.");
}
bool deck_estop(void){printing=paused=false;ui_set_state("error",false,false,true);ui_console_line(UI_CON_ERR,"Simulated emergency stop");return true;}
static const char*macros[]={"BED_MESH_CALIBRATE","Z_TILT_ADJUST","CLEAN_NOZZLE","LOAD_FILAMENT","UNLOAD_FILAMENT","PARK","HEAT_SOAK","LIGHTS_ON","LIGHTS_OFF","PRINT_START","PRINT_END","QUERY_PROBE"};
void deck_request(const char*w){
 if(!strcmp(w,"macros")){ui_macros_begin(12);for(int i=0;i<12;i++)ui_macros_add(macros[i]);ui_macros_end();}
 else if(!strcmp(w,"files")){ui_files_begin(18);for(int i=0;i<18;i++){char s[80];snprintf(s,sizeof(s),"%s_%02d.gcode",i%3==0?"enclosure_panel":i%3==1?"toolhead_mount":"filament_guide",i+1);ui_files_add(s);}ui_files_end();}
 else if(!strcmp(w,"objs")){ui_objs_begin(3);ui_objs_add(2,"panel_left");ui_objs_add(0,"panel_right");ui_objs_add(0,"bracket");ui_objs_bed(300,300);ui_objs_end();}
 else if(!strcmp(w,"sys")){ui_sys_host("demo.local");ui_sys_set(0,0,"42 C");ui_sys_set(0,1,"12%");ui_sys_set(1,0,"Ready");ui_sys_set(2,0,"Browser simulator");ui_sys_end();}
 else if(!strcmp(w,"es")){for(int i=0;i<6;i++)ui_endstop_set(i,"open");ui_endstop_end("Just now (simulated)");}
 else if(!strcmp(w,"queue")){ui_queue_begin(1);ui_queue_add("toolhead_mount.gcode","1h 20m");ui_queue_end(1,"Demo queue paused");}
 else if(!strncmp(w,"meta:",5)){ui_preprint_name(w+5);ui_preprint_set(0,"1h 20m");ui_preprint_set(1,"42 g");ui_preprint_set(2,"300");ui_preprint_set(3,"220 / 60 C");ui_preprint_set(4,"84 x 96 x 60 mm");ui_preprint_end();}
 else ui_toast("Preview only - no printer connected");
}
void demo_reset(void){printing=true;paused=false;ui_set_link(true);ui_set_bridge(true);ui_set_rssi(-48,true);ui_set_printer_name("SmartDeck Demo");ui_set_state("printing",true,false,true);ui_set_filename("enclosure_panel.gcode");ui_set_progress(42);ui_set_layer(126,300);ui_set_timeleft("1h 24m");ui_set_heat(0,220,220,true);ui_set_heat(1,60,60,true);ui_set_heat(2,42,45,true);ui_set_heat(3,46,0,false);ui_set_heat(4,38,0,false);ui_xtra_begin();ui_xtra_add("EBB",46);ui_xtra_end();ui_set_fan_name(2,"Power");ui_set_fan_name(3,"Driver");ui_set_fan(0,65);ui_set_fan(1,30);ui_set_fan(2,40);ui_set_fan(3,25);ui_set_pos(148,92,25.2);ui_set_clock("17:24");ui_set_speed(100);ui_set_flow(100);ui_lock_pref(1);ui_saver_show();}
void deck_brightness(int p){(void)p;}
void deck_screen_off_idx(uint16_t p){(void)p;}
void deck_deep_sleep_idx(uint16_t p){(void)p;}
void deck_theme(int p){(void)p;}
void deck_saver(int p){(void)p;}
void deck_conn(int p){(void)p;}
void deck_approval(int p){(void)p;}
void deck_dashboard(unsigned p){(void)p;}
void deck_preset_save(int i,int n,int b){(void)i;(void)n;(void)b;}
void deck_lock(int p){(void)p;}
void deck_invz(int p){(void)p;}
void deck_chartmask_save(uint32_t p){(void)p;}
void deck_macflags_save(const uint32_t*f,int n,const uint32_t*h,int m){(void)f;(void)n;(void)h;(void)m;}
void deck_wifi_save(const char*s,const char*p,const char*h,int port){(void)s;(void)p;(void)h;(void)port;ui_toast("Demo settings stay in this tab");}
void deck_wifi_api_save(const char*p){(void)p;}
void deck_wifi_scan(void){ui_wifi_nets_begin(2);ui_wifi_nets_add("Demo Wi-Fi",-48,1);ui_wifi_nets_add("Workshop",-65,1);ui_wifi_nets_end();}
void deck_wifi_test(void){ui_wifi_test_line("Demo only: no network request was sent.");}
void deck_ota_start(void){ui_ota_status(false,false,false,-1,"","Demo only. No firmware is downloaded.");}
void deck_ota_check(void){ui_ota_status(false,false,false,-1,"","Demo only. Install screen firmware at:\noznlab.com/klipper-smartdeck/install/");}
static void loop(void){lv_timer_handler();}
int main(void){lv_init();lv_tick_set_cb(ticks);lv_display_t*d=lv_display_create(800,480);lv_display_set_color_format(d,LV_COLOR_FORMAT_RGB565);lv_display_set_buffers(d,pixels,NULL,sizeof(pixels),LV_DISPLAY_RENDER_MODE_PARTIAL);lv_display_set_flush_cb(d,flush);lv_indev_t*i=lv_indev_create();lv_indev_set_type(i,LV_INDEV_TYPE_POINTER);lv_indev_set_read_cb(i,read_touch);lv_timer_set_period(lv_indev_get_read_timer(i),5);ui_deck_prefs(100,0,0,16,1);ui_wifi_prefs(1,"Demo Wi-Fi","","demo.local",7125);uint32_t fav[6];for(int j=0;j<6;j++){uint32_t h=2166136261u;for(const char*s=macros[j];*s;s++){h^=(uint8_t)*s;h*=16777619u;}fav[j]=h;}ui_macflags_prefs(fav,6,NULL,0);ui_deck_init();demo_reset();ui_console_line(UI_CON_INFO,"Interactive preview. All printer actions are simulated.");emscripten_set_main_loop(loop,0,1);return 0;}

EMSCRIPTEN_KEEPALIVE void demo_update_preview(int supported){ui_ota_status(true,supported!=0,false,-1,"Demo update",supported?"Preview only. The screen would restart after verification.":"USB update required. On your computer, go to:\noznlab.com/klipper-smartdeck/install/\nChoose your display and install the update.");}
