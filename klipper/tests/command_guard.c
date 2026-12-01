#include "command_guard.h"
#include <assert.h>
#include <stdio.h>
int main(void){
 const char* blocked[]={"G28","G91\nG1 X10 F600","BED_MESH_CALIBRATE","Z_TILT_ADJUST","M84","PID_CALIBRATE HEATER=extruder TARGET=220","SHUTDOWN_MACHINE","REBOOT_MACHINE","SDCARD_PRINT_FILE FILENAME=\"test.gcode\"","CUSTOM_MACRO","M104 S200\nG28","; comment\nG28","\t g28 \r\n"};
 for(unsigned i=0;i<sizeof(blocked)/sizeof(*blocked);i++)assert(deck_command_error(blocked[i],true));
 const char*allowed[]={"PAUSE","RESUME","CANCEL_PRINT","M112","M104 S220","M140 S60","M106 S128","M220 S100","M221 S100","SET_HEATER_TEMPERATURE HEATER=chamber TARGET=40","SET_FAN_SPEED FAN=aux SPEED=0.5","; comment\n m104 S200"};
 for(unsigned i=0;i<sizeof(allowed)/sizeof(*allowed);i++)assert(!deck_command_error(allowed[i],true));
 assert(deck_command_error("SET_KINEMATIC_POSITION X=0",false));assert(deck_command_error("FORCE_MOVE STEPPER=stepper_z DISTANCE=10 VELOCITY=5",false));
 assert(deck_command_error("G28\nforce_move STEPPER=stepper_x",false));
 assert(!deck_command_error("G91\nG1 X10 F600\nG90",false));assert(!deck_command_error("BED_MESH_CALIBRATE",false));
 assert(deck_command_error(NULL,false));assert(deck_command_error("",false));
 puts("32 command-policy assertions passed");return 0;
}
