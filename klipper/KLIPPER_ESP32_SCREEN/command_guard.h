#pragma once
#include <ctype.h>
#include <string.h>
#include <stdbool.h>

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
            for(unsigned i=0;i<sizeof(allowed)/sizeof(allowed[0]);++i) if(!strcmp(token,allowed[i]))ok=true;
            if(!ok)return "Manual motion, maintenance and macros are disabled during a print";
        }
        while (*script && *script!='\n') ++script;
    }
    return NULL;
}
