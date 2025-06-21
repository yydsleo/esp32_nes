#ifdef __cplusplus
extern "C" {
#endif

#ifndef __TOUCH_H_
#define __TOUCH_H_
#include "driver/gpio.h"

#define I2C_USE_NUM I2C_NUM_1
#define TOUCH_CTP_SCL 6
#define TOUCH_CTP_SDA 5
#define TOUCH_CTP_RST 4

#define CTP_SDA_LOW() gpio_set_level((gpio_num_t)TOUCH_CTP_SDA, 0)
#define CTP_SDA_HIGH() gpio_set_level((gpio_num_t)TOUCH_CTP_SDA, 1)
#define CTP_SCL_LOW() gpio_set_level((gpio_num_t)TOUCH_CTP_SCL, 0)
#define CTP_SCL_HIGH() gpio_set_level((gpio_num_t)TOUCH_CTP_SCL, 1)
#define CTP_RST_LOW() gpio_set_level((gpio_num_t)TOUCH_CTP_RST, 0)
#define CTP_RST_HIGH() gpio_set_level((gpio_num_t)TOUCH_CTP_RST, 1)

#define CTP_MAX_TOUCH 2

// #define FT_CMD_WR 0X70
// #define FT_CMD_RD 0X71

#define FT_ADDRESS 0x38

#define FT_DEVIDE_MODE        0x00
#define FT_REG_NUM_FINGER     0x02

#define FT_TP1_REG            0X03
#define FT_TP2_REG            0X09
#define FT_ID_G_CIPHER_MID    0x9F
#define FT_ID_G_CIPHER_LOW    0xA0
#define	FT_ID_G_LIB_VERSION   0xA1
#define FT_ID_G_CIPHER_HIGH   0xA3
#define FT_ID_G_MODE          0xA4
#define FT_ID_G_FOCALTECH_ID  0xA8
#define FT_ID_G_THGROUP	      0x80
#define FT_ID_G_PERIODACTIVE  0x88

#define TP_PRES_DOWN 0x80
#define TP_CATH_PRES 0x40
// iic
void i2c_init();
esp_err_t i2c_write_reg(uint8_t reg, uint8_t value);
esp_err_t i2c_write_bytes(uint8_t reg, uint8_t *data, size_t length);
esp_err_t i2c_read_reg(uint8_t reg, uint8_t *value);
esp_err_t i2c_read_bytes(uint8_t reg, uint8_t *data, size_t length);

// ic
void ft6336_reset();
void ft6336_init();
uint8_t ft6336_scan();
int ft6336_read_finger();
void ft6336_read_xy(uint16_t *rx, uint16_t *ry);

// touch init
void touch_init();
uint8_t touch_scan();
#endif


#ifdef __cplusplus
}
#endif