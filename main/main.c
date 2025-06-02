#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/uart.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_rom_sys.h"
#include "esp_random.h"
#include "tft.h"
#include "lv_port_disp_template.h"
#include "lv_demo_benchmark.h"

static const char* TAG = "main";

void lv_tick_task(void *arg)
{
    while (1) {
        lv_timer_handler();
        vTaskDelay(pdMS_TO_TICKS(5));
        lv_tick_inc(5);
        lv_task_handler();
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
   
    lv_init();
    lv_port_disp_init();

    lv_color_t color = lv_color_make(0, 255, 0);
    lv_obj_set_style_bg_color(lv_scr_act(), color, LV_PART_MAIN);
    lv_refr_now(NULL);
    // lv_demo_benchmark();
    // lv_demo_stress();
    lv_demo_widgets();

 /*
    uint16_t *tft_buf = get_screen_buf();
    for (int i = 0; i < SCREEN_WIDTH * SCREEN_HEIGHT; i++) {
        tft_buf[i] = BLUE;
    }
    tft_full_rectangle(0, 0, 320, 10);
    tft_full_rectangle(0, 100, 320, 110);
    tft_full_rectangle(0, 200, 320, 210);
    tft_full_rectangle(0, 300, 320, 310);
    tft_full_rectangle(200, 300, 320, 410);
    */
 
 
    // xTaskCreate(lv_tick_task, "lv_tick_task", 8192, NULL, 5, 0);
    // vTaskDelay(pdMS_TO_TICKS(10000));
    TickType_t cnt = xTaskGetTickCount();
    while(1)
    {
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
        lv_tick_inc(5);
        lv_task_handler();
        vTaskDelayUntil(&cnt, 5);
        // vTaskDelay(pdMS_TO_TICKS(2));
        // ESP_LOGI(TAG, "hello world!");
        // printf("cnt: %d\n", (int)cnt);
    }
}