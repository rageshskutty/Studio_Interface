#ifndef CODECS_H
#define CODECS_H
#include "esp_err.h"
/* Configures 2x TLV320ADC6140 and the PCM5122 over I2C.
 * BLOCKED on T02/T07: the register tables must come from the datasheets
 * (SBAS992, SLAS764). Until then this only scans the bus and reports
 * which devices answer, so the bring-up wiring can be checked. */
esp_err_t codecs_init(void);
esp_err_t codecs_set_gain_db(int mic, int gain_db);   /* 0..42 */
#endif
