#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_wifi.h"
#include "esp_now.h"
#include "driver/gpio.h"
#include "driver/ledc.h"
#include "nvs_flash.h"

#define IN1 25
#define IN2 27
#define ENA 26
#define IN3 14
#define IN4 33
#define ENB 32

#define SIGNAL_TIMEOUT_MS 500   // the remote sends every 50 ms, so this is about 10 missed messages

uint8_t myMac[] = {0xAA,0xBB,0xCC,0xDD,0xEE,0xFF};

typedef struct {
    int leftMotor;
    int rightMotor;
} struct_message;

static QueueHandle_t messages;   // holds only the newest message

static void set_motor(int speed, int in1, int in2, int channel) {
    if (speed > 0) {
        gpio_set_level(in1, 1);
        gpio_set_level(in2, 0);
    } else if (speed < 0) {
        gpio_set_level(in1, 0);
        gpio_set_level(in2, 1);
    } else {
        gpio_set_level(in1, 0);
        gpio_set_level(in2, 0);
    }
    ledc_set_duty(LEDC_HIGH_SPEED_MODE, channel, abs(speed));
    ledc_update_duty(LEDC_HIGH_SPEED_MODE, channel);
}

static void on_data_recv(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
    struct_message incoming;
    if (len != sizeof(incoming)) return;   // not one of our messages
    memcpy(&incoming, data, sizeof(incoming));
    xQueueOverwrite(messages, &incoming);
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
    messages = xQueueCreate(1, sizeof(struct_message));
    if (messages == NULL) abort();
    init_nvs();
    gpio_set_direction(IN1, GPIO_MODE_OUTPUT);
    gpio_set_direction(IN2, GPIO_MODE_OUTPUT);
    gpio_set_direction(IN3, GPIO_MODE_OUTPUT);
    gpio_set_direction(IN4, GPIO_MODE_OUTPUT);
    ledc_timer_config_t timer_conf = {
        .speed_mode = LEDC_HIGH_SPEED_MODE,
        .duty_resolution = LEDC_TIMER_8_BIT,
        .timer_num = LEDC_TIMER_0,
        .freq_hz = 1000,
        .clk_cfg = LEDC_AUTO_CLK
    };
    ESP_ERROR_CHECK(ledc_timer_config(&timer_conf));
    ledc_channel_config_t ch_left = {
        .gpio_num = ENA,
        .speed_mode = LEDC_HIGH_SPEED_MODE,
        .channel = 0,
        .timer_sel = LEDC_TIMER_0,
        .duty = 0,
        .hpoint = 0
    };
    ESP_ERROR_CHECK(ledc_channel_config(&ch_left));
    ledc_channel_config_t ch_right = {
        .gpio_num = ENB,
        .speed_mode = LEDC_HIGH_SPEED_MODE,
        .channel = 1,
        .timer_sel = LEDC_TIMER_0,
        .duty = 0,
        .hpoint = 0
    };
    ESP_ERROR_CHECK(ledc_channel_config(&ch_right));
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_mac(WIFI_IF_STA, myMac));
    ESP_ERROR_CHECK(esp_wifi_start());
    ESP_ERROR_CHECK(esp_now_init());
    ESP_ERROR_CHECK(esp_now_register_recv_cb(on_data_recv));

    while (1) {
        struct_message speeds = {0};   // stays 0 (stop) if nothing arrives in time
        xQueueReceive(messages, &speeds, pdMS_TO_TICKS(SIGNAL_TIMEOUT_MS));
        set_motor(speeds.leftMotor, IN1, IN2, 0);
        set_motor(speeds.rightMotor, IN3, IN4, 1);
    }
}
