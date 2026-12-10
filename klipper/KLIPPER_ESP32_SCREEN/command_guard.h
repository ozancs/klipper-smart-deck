#pragma once
#include <ctype.h>
#include <string.h>
#include <stdbool.h>
#include <stdlib.h>
#include <math.h>

/* During a print, permit only small relative Z adjustments. Never widen this
 * to arbitrary SET_GCODE_OFFSET: absolute offsets and X/Y moves are different
 * operations. Shared by enqueue, fresh-state dispatch and the simulator. */
static bool deck_live_z_args(const char *p) {
    unsigned seen=0;
    while (*p && *p!='\n' && *p!='\r' && *p!=';') {
        while (*p==' ' || *p=='\t') ++p;
        if (!*p || *p=='\n' || *p=='\r' || *p==';') break;
        char key[16]; unsigned n=0;
        while (*p && (isalpha((unsigned char)*p) || *p=='_')) {
            if(n+1>=sizeof(key)) return false;
            key[n++]=(char)toupper((unsigned char)*p++);
        }
        key[n]=0;
        if (*p++!='=') return false;
        char *end; double v=strtod(p,&end);
        if (p==end || !isfinite(v)) return false;
        if (*end && *end!=' ' && *end!='\t' && *end!='\r' && *end!='\n' && *end!=';') return false;
        unsigned bit;
        if (!strcmp(key,"Z_ADJUST")) {bit=1;if (fabs(v)>0.1) return false;}
        else if (!strcmp(key,"MOVE")) {bit=2;if (v!=1) return false;}
        else if (!strcmp(key,"MOVE_SPEED")) {bit=4;if (v<=0 || v>5) return false;}
        else return false;
        if (seen&bit) return false;
        seen|=bit;p=end;
    }
    return (seen&3)==3;
}

/* Also compiled in host tests and the browser demo. Unknown macros are
 * intentionally blocked while printing/paused: their effects are unknowable. */
static const char *deck_command_error(const char *script, bool busy) {
    if (!script || !*script) return "Empty command";
    while (*script) {
        while (*script == ' ' || *script == '\t' || *script == '\r' || *script == '\n') ++script;
        if (!*script) break;
        char token[64]; unsigned n=0;
        while (*script && !isspace((unsigned char)*script) && *script!=';') {
            if(n+1>=sizeof(token)) return "Command name too long";
            token[n++]=(char)toupper((unsigned char)*script++);
        }
        token[n]=0;
        if (!strcmp(token,"SET_KINEMATIC_POSITION") || !strcmp(token,"FORCE_MOVE"))
            return "Unsafe position override is disabled; home the printer instead";
        if (busy && n) {
            const char *allowed[]={"M112","PAUSE","RESUME","CANCEL_PRINT","M104","M140","M141","M106","M107","M220","M221","DECK_LIGHT","SET_HEATER_TEMPERATURE","SET_FAN_SPEED"};
            bool ok=false;
            if(!strcmp(token,"SET_GCODE_OFFSET")) {
                if(!deck_live_z_args(script)) return "During a print use Live Z steps up to 0.1 mm; reset/save after printing";
                ok=true;
            }
            for(unsigned i=0;i<sizeof(allowed)/sizeof(allowed[0]);++i) if(!strcmp(token,allowed[i]))ok=true;
            if(!ok)return "Manual motion, maintenance and macros are disabled during a print";
        }
        while (*script && *script!='\n') ++script;
    }
    return NULL;
}
