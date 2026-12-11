#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

/* A cached timestamp is not authorization to execute and must not prevent the
 * worker from obtaining fresh authorization. All writes still run preflight. */
static const char *deck_admission_error(bool online, bool ready) {
    if (!online) return "Moonraker disconnected; command not sent";
    if (!ready) return "Klipper is not ready; command not sent";
    return NULL;
}
static const char *deck_pending_error(uint32_t created, uint32_t generation,
                                      uint32_t now, uint32_t current, bool stopped) {
    if (stopped || generation!=current) return "Command cancelled by stop or reconnect; not sent";
    if ((uint32_t)(now-created)>2000) return "Command waited too long; tap again";
    return NULL;
}
static const char *deck_preflight_error(bool response_ok, const char *ready, const char *print) {
    if (!response_ok) return "Cannot read printer status; command not sent";
    if (!ready || strcmp(ready,"ready")) return "Klipper is not ready; command not sent";
    if (!print || (strcmp(print,"printing") && strcmp(print,"paused") &&
        strcmp(print,"standby") && strcmp(print,"complete") && strcmp(print,"cancelled") && strcmp(print,"error")))
        return "Print state unavailable; command not sent";
    return NULL;
}
