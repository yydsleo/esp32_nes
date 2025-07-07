extern "C" {
#include <string.h>
#include "tft.h"
#include "esp_log.h"
#include "esp_timer.h"
#include <stdio.h>
#define DMA_BLOCK_SIZE 1024*32

spi_device_handle_t spi_handle;
void spi_init() {
    spi_bus_config_t buscfg = {
        .mosi_io_num = TFT_MOSI,
        .miso_io_num = TFT_MISO,
        .sclk_io_num = TFT_SCLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = DMA_BLOCK_SIZE,
        .flags = SPICOMMON_BUSFLAG_MASTER,
    };
    esp_err_t ret = spi_bus_initialize(SPI_HOST, &buscfg, SPI_DMA_CH_AUTO);
    if (ret != ESP_OK) {
        printf("SPI init failed");
        return;
    }
    spi_device_interface_config_t devcfg = {
        .mode = 0,
        .clock_speed_hz = 1000*1000*80,
        // .spics_io_num = TFT_CS,
        .spics_io_num = -1,
        .queue_size = 7,
    };

    ret = spi_bus_add_device(SPI_HOST, &devcfg, &spi_handle);
    if (ret != ESP_OK) {
        ESP_LOGI("SPI", "add spi device failed\n");
    }
}

void spi_write_8bit(uint8_t data) {
    spi_transaction_t t = {
        .length = 8,
        .tx_buffer = &data,
    };
    esp_err_t ret = spi_device_transmit(spi_handle, &t);
    if (ret != ESP_OK) {
        ESP_LOGI("SPI", "write spi data failed");
    }
}

void spi_write_16bit(uint16_t data) {
    spi_transaction_t t = {
        .length = 16,
        .tx_buffer = &data,
    };
    esp_err_t ret = spi_device_transmit(spi_handle, &t);
    if (ret != ESP_OK) {
        ESP_LOGI("SPI", "write spi data failed");
    }
}

void spi_write_data(uint8_t *data, uint32_t len) {
    spi_transaction_t t = {
        .flags = 0,
        .length = len * 8,
        .tx_buffer = data,
    };
    esp_err_t ret = spi_device_transmit(spi_handle, &t);
    // esp_err_t ret = spi_device_polling_transmit(spi_handle, &t);
    if (ret != ESP_OK) {
         ESP_LOGI("SPI", "write spi data failed");
    }
}


// ---------------------------- tft function -----------
void tft_write_reg(uint8_t val) {
    CS_LOW();
    DC_LOW();
    spi_write_8bit(val);
    CS_HIGH();
}

void tft_write_8bit(uint8_t val) {
    CS_LOW();
    DC_HIGH();
    spi_write_8bit(val);
    CS_HIGH();
}

void tft_write_16bit(uint16_t val) {
    CS_LOW();
    DC_HIGH();
    val = (val >> 8) | ((val & 0xFF) << 8);
    spi_write_16bit(val);
    CS_HIGH();
}

void tft_reset() {
    RST_LOW();
    vTaskDelay(pdMS_TO_TICKS(100));
    RST_HIGH();
    vTaskDelay(pdMS_TO_TICKS(50));
}

struct tft_coordinate {
    uint16_t x;
    uint16_t y;
    uint16_t ex;
    uint16_t ey;
};
const int TFT_BUFFER_COUNT = 2;
uint16_t *tft_buffers[TFT_BUFFER_COUNT];
struct tft_coordinate tft_coordinates[TFT_BUFFER_COUNT];
int tft_buffers_flag[TFT_BUFFER_COUNT];
int tft_buffer_tail, tft_buffer_head;
int tft_render_task_exit;

void tft_render_task(void *param) {
    while (tft_render_task_exit == 0) {
        if (tft_buffers_flag[tft_buffer_tail] == 0) {
            vTaskDelay(pdMS_TO_TICKS(5));
            continue;
        }
        struct tft_coordinate *coordinate = &tft_coordinates[tft_buffer_tail];
        // tft_full_rectangle_buffer(coordinate->x, coordinate->y, coordinate->ex, coordinate->ey, tft_buffers[tft_buffer_tail]);
        tft_full_rectangle_batch_buffer(coordinate->x, coordinate->y, coordinate->ex, coordinate->ey, tft_buffers[tft_buffer_tail]);
        tft_buffers_flag[tft_buffer_tail] = 0;
        tft_buffer_tail = (tft_buffer_tail + 1) % TFT_BUFFER_COUNT;
    }
    vTaskDelete(NULL); // 终止当前任务
}

void tft_init() {
    spi_init();
    gpio_set_direction((gpio_num_t)TFT_CS, GPIO_MODE_OUTPUT);
    gpio_set_direction((gpio_num_t)TFT_DC, GPIO_MODE_OUTPUT);
    gpio_set_direction((gpio_num_t)TFT_RST, GPIO_MODE_OUTPUT);

    tft_reset();

    tft_write_reg(0x11);

    vTaskDelay(pdMS_TO_TICKS(120));

    tft_write_reg(0x36);     // Memory Data Access Control MY,MX~~
    tft_write_8bit(0x48);

    tft_write_reg(0x3A);
    tft_write_8bit(0x55);

    tft_write_reg(0xF0);     // Command Set Control
    tft_write_8bit(0xC3);

    tft_write_reg(0xF0);
    tft_write_8bit(0x96);

    tft_write_reg(0xB4);
    tft_write_8bit(0x02);

    tft_write_reg(0xB7);
    tft_write_8bit(0xC6);

    tft_write_reg(0xC0);
    tft_write_8bit(0xC0);
    tft_write_8bit(0x00);

    tft_write_reg(0xC1);
    tft_write_8bit(0x13);

    tft_write_reg(0xC2);
    tft_write_8bit(0xA7);

    tft_write_reg(0xC5);
    tft_write_8bit(0x21);

    tft_write_reg(0xE8);
    tft_write_8bit(0x40);
    tft_write_8bit(0x8A);
    tft_write_8bit(0x1B);
    tft_write_8bit(0x1B);
    tft_write_8bit(0x23);
    tft_write_8bit(0x0A);
    tft_write_8bit(0xAC);
    tft_write_8bit(0x33);

    tft_write_reg(0xE0);
    tft_write_8bit(0xD2);
    tft_write_8bit(0x05);
    tft_write_8bit(0x08);
    tft_write_8bit(0x06);
    tft_write_8bit(0x05);
    tft_write_8bit(0x02);
    tft_write_8bit(0x2A);
    tft_write_8bit(0x44);
    tft_write_8bit(0x46);
    tft_write_8bit(0x39);
    tft_write_8bit(0x15);
    tft_write_8bit(0x15);
    tft_write_8bit(0x2D);
    tft_write_8bit(0x32);

    tft_write_reg(0xE1);
    tft_write_8bit(0x96);
    tft_write_8bit(0x08);
    tft_write_8bit(0x0C);
    tft_write_8bit(0x09);
    tft_write_8bit(0x09);
    tft_write_8bit(0x25);
    tft_write_8bit(0x2E);
    tft_write_8bit(0x43);
    tft_write_8bit(0x42);
    tft_write_8bit(0x35);
    tft_write_8bit(0x11);
    tft_write_8bit(0x11);
    tft_write_8bit(0x28);
    tft_write_8bit(0x2E);

    tft_write_reg(0xF0);
    tft_write_8bit(0x3C);
    tft_write_reg(0xF0);
    tft_write_8bit(0x69);  

    vTaskDelay(pdMS_TO_TICKS(120));
    tft_write_reg(0x21);
    tft_write_reg(0x29);

    tft_set_direction();
    // 启动定时任务来播放音频
    for (int i = 0; i < TFT_BUFFER_COUNT; i++) {
        tft_buffers[i] = (uint16_t*)heap_caps_malloc(SCREEN_WIDTH * SCREEN_HEIGHT * 2, MALLOC_CAP_8BIT | MALLOC_CAP_SPIRAM | MALLOC_CAP_DMA);
        memset(tft_buffers[i], 0xff, SCREEN_WIDTH * SCREEN_HEIGHT * 2);
        tft_buffers_flag[i] = 0;
    }
    tft_buffer_tail = tft_buffer_head = 0;
    tft_render_task_exit = 0;

    xTaskCreatePinnedToCore(tft_render_task, "tft_render_task", 4096, NULL, 5, 0, 1);
}

void tft_release() {
    tft_render_task_exit = 1;
    spi_bus_remove_device(spi_handle);
    spi_bus_free(SPI_HOST);
}

void tft_set_direction() {
    tft_write_reg(MADCTL_CMD);
    tft_write_8bit(0x48);
}

void tft_set_windows(uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey) {
    tft_write_reg(SET_X_CMD);
    tft_write_16bit(sx);
    tft_write_16bit(ex);
    tft_write_reg(SET_Y_CMD);
    tft_write_16bit(sy);
    tft_write_16bit(ey);
    tft_write_reg(WR_RAM_CMD);
}

uint16_t *tft_buf = NULL;
void tft_clear_screen(uint64_t color) {
    if (tft_buf == NULL)
        tft_buf = (uint16_t*)heap_caps_malloc(SCREEN_WIDTH * SCREEN_HEIGHT * 2, MALLOC_CAP_8BIT |MALLOC_CAP_SPIRAM | MALLOC_CAP_DMA);

    tft_set_windows(0, 0, SCREEN_WIDTH - 1, SCREEN_HEIGHT - 1);
    CS_LOW();
    DC_HIGH();
    color = (color >> 8) | ((color & 0xFF) << 8);
    for (int i = 0; i < SCREEN_WIDTH * SCREEN_HEIGHT; i++) {
        tft_buf[i] = color;
    }
    for (int i = 0; i < SCREEN_WIDTH * SCREEN_HEIGHT * 2; i += DMA_BLOCK_SIZE) {
        spi_write_data((uint8_t*)tft_buf + i, DMA_BLOCK_SIZE);
    }
    CS_HIGH();
}

void tft_full_screen() {
    if (tft_buf == NULL)
        tft_buf = (uint16_t*)heap_caps_malloc(SCREEN_WIDTH * SCREEN_HEIGHT * 2, MALLOC_CAP_8BIT |MALLOC_CAP_SPIRAM | MALLOC_CAP_DMA);
    tft_set_windows(0, 0, SCREEN_WIDTH - 1, SCREEN_HEIGHT - 1);
    CS_LOW();
    DC_HIGH();
    for (int i = 0; i < SCREEN_WIDTH * SCREEN_HEIGHT * 2; i += DMA_BLOCK_SIZE) {
        spi_write_data((uint8_t*)tft_buf + i, DMA_BLOCK_SIZE);
    }
    CS_HIGH();
}

void tft_full_line(uint16_t sy, uint16_t ey) {

    if (tft_buf == NULL) {
        ESP_LOGI("tft", "tft_buf is null");
        return;
    }

    tft_set_windows(0, sy, SCREEN_WIDTH - 1, ey - 1);
    CS_LOW();
    DC_HIGH();
    int h = ey - sy;

    for (int y = 0; y < h; y++) {
        int addr = (sy + y) * SCREEN_WIDTH;
        spi_write_data((uint8_t*)&tft_buf[addr], SCREEN_WIDTH * 2);
    }
    CS_HIGH();
}

void tft_full_rectangle(uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey) {

    if (tft_buf == NULL) {
        ESP_LOGI("tft", "tft_buf is null");
        return;
    }

    tft_set_windows(sx, sy, ex - 1, ey - 1);
    CS_LOW();
    DC_HIGH();

    int w = ex - sx;
    for (int y = sy; y < ey; y++) {
        int addr = y * SCREEN_WIDTH + sx;
        spi_write_data((uint8_t*)&tft_buf[addr], w * 2);
    }
    CS_HIGH();
}

void tft_full_rectangle_color(uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey, uint16_t color) {

    if (tft_buf == NULL) {
        ESP_LOGI("tft", "tft_buf is null");
        return;
    }

    for (int y = sy; y < ey; y++) {
        for (int x = sx; x < ex; x++) {
            tft_buf[y * SCREEN_WIDTH + x] = color;
        }
    }
    tft_set_windows(sx, sy, ex - 1, ey - 1);
    CS_LOW();
    DC_HIGH();

    int w = ex - sx;
    for (int y = sy; y < ey; y++) {
        int addr = y * SCREEN_WIDTH + sx;
        spi_write_data((uint8_t*)&tft_buf[addr], w * 2);
    }
    CS_HIGH();
}


uint16_t *get_screen_buf() {
    return tft_buf;
}

// 异步渲染的函数, 针对nes做了特殊优化，渲染时满宽度渲染
void tft_full_rectangle_buffer(uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey, uint16_t *buffer) { 
    tft_set_windows(sx, sy, ex - 1, ey - 1);
    CS_LOW();
    DC_HIGH();

    int w = ex - sx;
    for (int y = sy; y < ey; y++) {
        int addr = y * SCREEN_WIDTH + sx;
        spi_write_data((uint8_t*)&buffer[addr], w * 2);
    }

    CS_HIGH();
}

void tft_full_rectangle_batch_buffer(uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey, uint16_t *buffer) { 
    tft_set_windows(sx, sy, SCREEN_WIDTH - 1, SCREEN_HEIGHT - 1);
    CS_LOW();
    DC_HIGH();

    int skip = 40;
    int y;
    for (y = sy; y < ey; y += skip) {
        int addr = y * SCREEN_WIDTH + sx;
        spi_write_data((uint8_t*)&buffer[addr], SCREEN_WIDTH * 2 * skip);
    }

    CS_HIGH();
}

uint16_t *get_avaiable_buf() {
    while (true) {
        if (tft_buffers_flag[tft_buffer_head] == 1) {
            // vTaskDelay(pdMS_TO_TICKS(5));
            // continue;
            return NULL;
        }
        return tft_buffers[tft_buffer_head];
    }
    return NULL;
}

void render_async(int sx, int sy, int ex, int ey) {
    while (true) {
        if (tft_buffers_flag[tft_buffer_head] == 1) {
            vTaskDelay(pdMS_TO_TICKS(5));
            continue;
        }
        struct tft_coordinate *coordinate = &tft_coordinates[tft_buffer_head];
        coordinate->x = sx;
        coordinate->y = sy;
        coordinate->ex = ex;
        coordinate->ey = ey;
        tft_buffers_flag[tft_buffer_head] = 1;
        tft_buffer_head = (tft_buffer_head + 1) % TFT_BUFFER_COUNT;
        break;
    }
}

}