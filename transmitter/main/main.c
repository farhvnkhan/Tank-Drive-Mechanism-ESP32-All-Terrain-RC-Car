#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_wifi.h"
#include "esp_now.h"
#include "driver/adc.h"
#include "esp_log.h"
#include "nvs_flash.h"

#define DEAD_ZONE 25   // speeds smaller than this count as stopped

uint8_t myMac[] = {0xAA,0xBB,0xCC,0xDD,0xEE,0x01};
uint8_t receiverMac[] = {0xAA,0xBB,0xCC,0xDD,0xEE,0xFF};

typedef struct {
    int leftMotor;
    int rightMotor;
} struct_message;

struct_message motorData;

static void on_data_sent(const uint8_t *mac_addr, esp_now_send_status_t status) {}

static int map_value(int x, int in_min, int in_max, int out_min, int out_max) {
    return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}

static int stick_to_speed(int raw) {
    int speed = map_value(raw, 0, 4095, -255, 255);
    return (speed > -DEAD_ZONE && speed < DEAD_ZONE) ? 0 : speed;
}

static void init_nvs(void) {
    // wifi keeps its settings in flash (nvs), so it won't start without this
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);
}

void app_main(void) {
    init_nvs();
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_mac(WIFI_IF_STA, myMac));
    ESP_ERROR_CHECK(esp_wifi_start());
    ESP_ERROR_CHECK(esp_now_init());
    ESP_ERROR_CHECK(esp_now_register_send_cb(on_data_sent));
    esp_now_peer_info_t peerInfo = {0};
    memcpy(peerInfo.peer_addr, receiverMac, 6);
    peerInfo.channel = 0;
    peerInfo.encrypt = false;
    ESP_ERROR_CHECK(esp_now_add_peer(&peerInfo));
    ESP_ERROR_CHECK(adc1_config_width(ADC_WIDTH_BIT_12));
    ESP_ERROR_CHECK(adc1_config_channel_atten(ADC1_CHANNEL_6, ADC_ATTEN_DB_11));
    ESP_ERROR_CHECK(adc1_config_channel_atten(ADC1_CHANNEL_7, ADC_ATTEN_DB_11));
    while (1) {
        int leftVal = adc1_get_raw(ADC1_CHANNEL_6);
        int rightVal = adc1_get_raw(ADC1_CHANNEL_7);
        motorData.leftMotor = stick_to_speed(leftVal);
        motorData.rightMotor = stick_to_speed(rightVal);
        esp_err_t err = esp_now_send(receiverMac, (uint8_t *)&motorData, sizeof(motorData));
        if (err != ESP_OK) ESP_LOGW("remote", "send failed: %s", esp_err_to_name(err));
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}
