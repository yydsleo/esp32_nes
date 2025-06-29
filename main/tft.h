#ifdef __cplusplus
extern "C" {
#endif

#ifndef _TFT_H_
#include "driver/spi_master.h"
#include "driver/gpio.h"

#define DMA2D 1

#define _SPI_H_
#define SPI_HOST SPI2_HOST
#define TFT_MISO 13
#define TFT_MOSI 11
#define TFT_SCLK 12
#define TFT_CS   10  // Chip select control pin
#define TFT_DC    2  // Data Command control pin
#define TFT_RST  15  // Reset pin (could connect to RST pin)

#define CS_LOW() gpio_set_level((gpio_num_t)TFT_CS, 0)
#define CS_HIGH() gpio_set_level((gpio_num_t)TFT_CS, 1)
#define RST_LOW() gpio_set_level((gpio_num_t)TFT_RST, 0)
#define RST_HIGH() gpio_set_level((gpio_num_t)TFT_RST, 1)
#define DC_LOW() gpio_set_level((gpio_num_t)TFT_DC, 0)
#define DC_HIGH() gpio_set_level((gpio_num_t)TFT_DC, 1)

void spi_init();
void spi_write_8bit(uint8_t data);
void spi_write_16bit(uint16_t data);
void spi_write_data(uint8_t *data, uint32_t len);

// tft
#define WR_RAM_CMD 0x2C
#define RD_RAM_CMD 0x2E
#define SET_X_CMD  0x2A
#define SET_Y_CMD  0x2B
#define MADCTL_CMD 0x36

#define RED 0xF800
#define GREEN 0x07E0
#define BLUE 0x001F
#define WHITE 0xFFFF
#define BLACK 0x0

#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 480

// tft write spi function
void tft_write_reg(uint8_t val);
void tft_write_8bit(uint8_t val);
void tft_write_16bit(uint16_t val);

void tft_reset();
void tft_init();
void tft_release();
void tft_set_direction();
void tft_set_window(uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey);
void tft_clear_screen(uint64_t color);
void tft_full_screen();
void tft_full_rectangle(uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey);
void tft_full_rectangle_color(uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey, uint16_t color);
void tft_full_line(uint16_t sy, uint16_t ey);
uint16_t *get_screen_buf();
// two buffer
void tft_full_rectangle_buffer(uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey, uint16_t *buffer);
void tft_full_rectangle_batch_buffer(uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey, uint16_t *buffer);
uint16_t *get_avaiable_buf();
void render_async(int sx, int sy, int ex, int ey);

#endif


#ifdef __cplusplus
}
#endif