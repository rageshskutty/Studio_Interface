#include "codecs.h"
#include "board_pins.h"
#include "driver/i2c_master.h"
#include "esp_log.h"

static const char *TAG = "codecs";
static i2c_master_bus_handle_t s_bus;

esp_err_t codecs_init(void)
{
    i2c_master_bus_config_t bc = {
        .i2c_port = I2C_NUM_0, .sda_io_num = PIN_I2C_SDA, .scl_io_num = PIN_I2C_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT, .glitch_ignore_cnt = 7, .flags.enable_internal_pullup = true,
    };
    ESP_ERROR_CHECK(i2c_new_master_bus(&bc, &s_bus));
    const struct { uint8_t addr; const char *name; } dev[] = {
        { I2C_ADDR_ADC1, "ADC6140 #1" }, { I2C_ADDR_ADC2, "ADC6140 #2" }, { I2C_ADDR_DAC, "PCM5122" },
    };
    for (int i = 0; i < 3; i++)
        ESP_LOGI(TAG, "%-10s @0x%02x: %s", dev[i].name, dev[i].addr,
                 i2c_master_probe(s_bus, dev[i].addr, 50) == ESP_OK ? "answers" : "NO ACK");
    ESP_LOGW(TAG, "codec register setup pending T02/T07 (needs SBAS992 / SLAS764 register tables)");
    return ESP_ERR_NOT_SUPPORTED;
}

esp_err_t codecs_set_gain_db(int mic, int gain_db)
{
    (void)mic; (void)gain_db;
    return ESP_ERR_NOT_SUPPORTED;   /* T02 */
}
