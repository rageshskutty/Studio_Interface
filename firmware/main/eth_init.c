#include "eth_init.h"
#include "board_pins.h"
#include "esp_eth.h"
#include "esp_netif.h"
#include "esp_event.h"
#include "esp_log.h"
#include "lwip/ip4_addr.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"

static const char *TAG = "eth";
static EventGroupHandle_t s_ev;
#define LINK_UP BIT0

static void on_eth(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    if (id == ETHERNET_EVENT_CONNECTED) { ESP_LOGI(TAG, "link up"); xEventGroupSetBits(s_ev, LINK_UP); }
    else if (id == ETHERNET_EVENT_DISCONNECTED) { ESP_LOGW(TAG, "link down"); xEventGroupClearBits(s_ev, LINK_UP); }
}

esp_err_t eth_init(int link_timeout_ms)
{
    s_ev = xEventGroupCreate();
    ESP_ERROR_CHECK(esp_netif_init());
    esp_err_t e = esp_event_loop_create_default();
    if (e != ESP_OK && e != ESP_ERR_INVALID_STATE) return e;

    esp_netif_config_t ncfg = ESP_NETIF_DEFAULT_ETH();
    esp_netif_t *netif = esp_netif_new(&ncfg);

    eth_mac_config_t mac_cfg = ETH_MAC_DEFAULT_CONFIG();
    eth_esp32_emac_config_t emac_cfg = ETH_ESP32_EMAC_DEFAULT_CONFIG();
    emac_cfg.smi_gpio.mdc_num = PIN_ETH_MDC;
    emac_cfg.smi_gpio.mdio_num = PIN_ETH_MDIO;
    esp_eth_mac_t *mac = esp_eth_mac_new_esp32(&emac_cfg, &mac_cfg);

    eth_phy_config_t phy_cfg = ETH_PHY_DEFAULT_CONFIG();
    phy_cfg.phy_addr = ETH_PHY_ADDR;
    phy_cfg.reset_gpio_num = PIN_ETH_PHY_RST;
    esp_eth_phy_t *phy = esp_eth_phy_new_ip101(&phy_cfg);

    esp_eth_config_t cfg = ETH_DEFAULT_CONFIG(mac, phy);
    esp_eth_handle_t h = NULL;
    ESP_ERROR_CHECK(esp_eth_driver_install(&cfg, &h));
    ESP_ERROR_CHECK(esp_netif_attach(netif, esp_eth_new_netif_glue(h)));

    /* static IP: direct cable to the PC, no DHCP server on the link */
    esp_netif_dhcpc_stop(netif);
    esp_netif_ip_info_t ip = { 0 };
    ip.ip.addr = ipaddr_addr(NET_BOX_IP);
    ip.netmask.addr = ipaddr_addr(NET_NETMASK);
    ESP_ERROR_CHECK(esp_netif_set_ip_info(netif, &ip));

    ESP_ERROR_CHECK(esp_event_handler_register(ETH_EVENT, ESP_EVENT_ANY_ID, on_eth, NULL));
    ESP_ERROR_CHECK(esp_eth_start(h));
    EventBits_t b = xEventGroupWaitBits(s_ev, LINK_UP, pdFALSE, pdTRUE, pdMS_TO_TICKS(link_timeout_ms));
    ESP_LOGI(TAG, "ip %s, link %s", NET_BOX_IP, (b & LINK_UP) ? "up" : "not up yet");
    return ESP_OK;
}
