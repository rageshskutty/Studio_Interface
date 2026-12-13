#ifndef ETH_INIT_H
#define ETH_INIT_H
#include "esp_err.h"
/* Brings up the P4 EMAC + IP101 with a static IP (board_pins.h). Blocks until link up or timeout. */
esp_err_t eth_init(int link_timeout_ms);
#endif
