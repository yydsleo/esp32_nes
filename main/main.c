#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/uart.h"
#include "esp_log.h"
#include "tft.h"

static const char* TAG = "main";

void taskA(void *pram) {
    while (1) {
        ESP_LOGI( TAG, "taskA");
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void taskB(void *pram) {
    while (1) {
        ESP_LOGI( TAG, "taskB");
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void taskC(void *parm) {
    uint16_t colors[] = {WHITE, BLUE, RED, GREEN, BLACK};
    int len = 5;
    int i = 0;
    uint16_t color = colors[i];
    while (1) {
        // ESP_LOGI(TAG, "update screen");
        vTaskDelay(pdMS_TO_TICKS(10));
        tft_clear_screen(color);
        i++;
        if (i >= len) {
            i = 0;
        }
        color = colors[i];
    }
}

void app_main(void)
{
    tft_init();
    tft_clear_screen();
    xTaskCreate(taskA, "taskA", 2048, NULL, 5, 0);
    xTaskCreate(taskB, "taskB", 2048, NULL, 5, 0);
    // xTaskCreate(taskC, "taskC", 2048, NULL, 5, 0);
    xTaskCreatePinnedToCore(taskC, "taskC", 2048, NULL, 5, 0, 1);
    TickType_t cnt = xTaskGetTickCount();
    while(1)
    {
        // ESP_LOGI(TAG,"Hello world!, cnt: %d", cnt);
        ESP_LOGI(TAG, "hello world!");
        printf("cnt: %d\n", (int)cnt);
        // vTaskDelay(pdMS_TO_TICKS(1000));
        vTaskDelayUntil(&cnt, 100);
    }
}