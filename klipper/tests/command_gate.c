#include "command_gate.h"
#include "command_guard.h"
#include <assert.h>
#include <stdio.h>

/* Transport regression: a slow background read aged the cached snapshot past
 * 2 s. A new tap must still reach preflight; only fresh ready/known state may
 * authorize it, and command lifetime is measured from that tap. */
static bool deliver(uint32_t created,uint32_t now,bool reply,const char *state,
                    const char *print,const char *command,bool stop,uint32_t generation) {
    return !deck_admission_error(true,true) &&
        !deck_pending_error(created,1,now,generation,stop) &&
        !deck_preflight_error(reply,state,print) &&
        !deck_command_error(command,!strcmp(print,"printing")||!strcmp(print,"paused"));
}
int main(void) {
    const char *z="SET_GCODE_OFFSET Z_ADJUST=-0.010 MOVE=1 MOVE_SPEED=5";
    assert(deliver(10000,10100,true,"ready","printing",z,false,1));
    assert(deliver(10000,10100,true,"ready","paused",z,false,1));
    assert(!deliver(10000,10100,false,"ready","printing",z,false,1));
    assert(!deliver(10000,10100,true,"shutdown","printing",z,false,1));
    assert(!deliver(10000,10100,true,"ready","unknown",z,false,1));
    assert(!deliver(10000,10100,true,"ready","",z,false,1));
    assert(!deliver(10000,12001,true,"ready","printing",z,false,1));
    assert(!deliver(10000,10100,true,"ready","printing",z,true,1));
    assert(!deliver(10000,10100,true,"ready","printing",z,false,2));
    assert(!deliver(10000,10100,true,"ready","printing","G28",false,1));
    assert(deliver(10000,10100,true,"ready","standby","G28",false,1));
    assert(deck_admission_error(false,true));
    assert(deck_admission_error(true,false));
    assert(!deck_pending_error(UINT32_MAX-100,1,50,1,false));
    assert(deck_preflight_error(true,NULL,"printing"));
    assert(deck_preflight_error(true,"ready",NULL));
    puts("16 command-gate regression assertions passed");
}
