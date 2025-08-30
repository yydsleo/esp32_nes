#include "button.h"
#include <driver/gpio.h>

#define BUTTON_UP 1

void button_init() {
    // 配置为输入模式（较安全的使用方式）
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << BUTTON_UP),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&io_conf);
    gpio_set_direction((gpio_num_t)BUTTON_UP, GPIO_MODE_INPUT);
}

int button_up_state() {
    return gpio_get_level((gpio_num_t)BUTTON_UP);
}