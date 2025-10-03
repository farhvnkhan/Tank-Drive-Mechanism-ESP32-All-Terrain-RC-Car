#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_wifi.h"
#include "esp_now.h"
#include "driver/gpio.h"
#include "driver/ledc.h"

#define IN1 25
#define IN2 27
#define ENA 26
#define IN3 14
#define IN4 33
#define ENB 32

uint8_t myMac[] = {0xAA,0xBB,0xCC,0xDD,0xEE,0xFF};

typedef struct {
    int leftMotor;
    int rightMotor;
} struct_message;

struct_message incomingData;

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
    memcpy(&incomingData, data, sizeof(incomingData));
    set_motor(incomingData.leftMotor, IN1, IN2, 0);
    set_motor(incomingData.rightMotor, IN3, IN4, 1);
}

void app_main(void) {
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
    ledc_timer_config(&timer_conf);
    ledc_channel_config_t ch_left = {
        .gpio_num = ENA,
        .speed_mode = LEDC_HIGH_SPEED_MODE,
        .channel = 0,
        .timer_sel = LEDC_TIMER_0,
        .duty = 0,
        .hpoint = 0
    };
    ledc_channel_config(&ch_left);
    ledc_channel_config_t ch_right = {
        .gpio_num = ENB,
        .speed_mode = LEDC_HIGH_SPEED_MODE,
        .channel = 1,
        .timer_sel = LEDC_TIMER_0,
        .duty = 0,
        .hpoint = 0
    };
    ledc_channel_config(&ch_right);
    esp_netif_init();
    esp_event_loop_create_default();
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&cfg);
    esp_wifi_set_mac(WIFI_IF_STA, myMac);
    esp_wifi_set_mode(WIFI_MODE_STA);
    esp_wifi_start();
    esp_now_init();
    esp_now_register_recv_cb(on_data_recv);
}
