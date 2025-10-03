#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_wifi.h"
#include "esp_now.h"
#include "driver/adc.h"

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

void app_main(void) {
    esp_netif_init();
    esp_event_loop_create_default();
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&cfg);
    esp_wifi_set_mac(WIFI_IF_STA, myMac);
    esp_wifi_set_mode(WIFI_MODE_STA);
    esp_wifi_start();
    esp_now_init();
    esp_now_register_send_cb(on_data_sent);
    esp_now_peer_info_t peerInfo = {0};
    memcpy(peerInfo.peer_addr, receiverMac, 6);
    peerInfo.channel = 0;
    peerInfo.encrypt = false;
    esp_now_add_peer(&peerInfo);
    adc1_config_width(ADC_WIDTH_BIT_12);
    adc1_config_channel_atten(ADC1_CHANNEL_6, ADC_ATTEN_DB_11);
    adc1_config_channel_atten(ADC1_CHANNEL_7, ADC_ATTEN_DB_11);
    while (1) {
        int leftVal = adc1_get_raw(ADC1_CHANNEL_6);
        int rightVal = adc1_get_raw(ADC1_CHANNEL_7);
        motorData.leftMotor = map_value(leftVal, 0, 4095, -255, 255);
        motorData.rightMotor = map_value(rightVal, 0, 4095, -255, 255);
        esp_now_send(receiverMac, (uint8_t *)&motorData, sizeof(motorData));
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}
