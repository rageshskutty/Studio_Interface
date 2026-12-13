#ifndef CONTROL_H
#define CONTROL_H
#include "esp_err.h"
/* WebSocket JSON control on http://<box>/ws and mDNS _p4net._tcp. See docs/control-protocol.md. */
esp_err_t control_start(void);
/* Exposed for host-side testing of the path parser. */
int control_apply_json(const char *json, char *reply, int reply_cap);
#endif
