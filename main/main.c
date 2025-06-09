#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/uart.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_rom_sys.h"
#include "esp_random.h"
#include "tft.h"
#include "touch.h"
#include "lv_port_disp_template.h"
#include "lv_port_indev_template.h"
#include "lv_demo_benchmark.h"
#include "lv_demo_music.h"
#include "lv_demo_stress.h"
#include "lv_demo_widgets.h"

static const char* TAG = "main";

void lv_tick_task(void *arg)
{
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(5));
        lv_tick_inc(5);
        // lv_task_handler();
    }
}

int get_fps() {
    static int fps = 0;
    static uint64_t start_time = 0;
    fps++;
    uint64_t end_time = esp_timer_get_time();
    if (end_time - start_time >= 1000000) {
        printf("Detal Time: %d, FPS: %d\n",
                (int)(end_time - start_time), fps);
        fps = 0;
        start_time = end_time;
    }

    return fps;
}

void app_main(void)
{
    tft_init();
    tft_clear_screen(-1);
    touch_init();
   
    lv_init();
    lv_port_disp_init();
    lv_port_indev_init();

    // lv_demo_benchmark();
    // lv_demo_stress();
    // lv_demo_widgets();
    // lv_demo_music();

    lv_obj_t *slider = lv_slider_create(lv_scr_act());
    lv_obj_set_size(slider, 200, 20);
    lv_obj_center(slider);

    // xTaskCreate(lv_tick_task, "lv_tick_task", 8192, NULL, 5, 0);
    xTaskCreatePinnedToCore(lv_tick_task, "lv_tick_task", 4096, NULL, 5, 0, 1);
    TickType_t cnt = xTaskGetTickCount();
    while(1)
    {
        get_fps();
        /*
        get_fps();
        int x = random() % 300 + 1;
        int y = random() % 460 + 1;
        lv_color_t color = lv_color_make(random() % 256, random() % 256, random() % 256);
        tft_full_rectangle_color(x, y, x + 20, y + 20, color.full);
        // tft_full_rectangle_color(x, y, x + 20, y + 20, colors[random() % len]);
        // tft_clear_screen(colors[random() % len]);
        */
       /*
        esp_rom_delay_us(5000);
        vTaskDelay(pdMS_TO_TICKS(5));
        lv_tick_inc(5);
        */

        lv_timer_handler();
        // vTaskDelayUntil(&cnt, 5);
        vTaskDelay(pdMS_TO_TICKS(5));
        // ESP_LOGI(TAG, "hello world!");
        // printf("cnt: %d\n", (int)cnt);

        // uint8_t res = touch_scan();
        // printf("res = %d\n", res);
    }
}