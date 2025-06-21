extern "C" {
#include "touch.h"
#include "tft.h"
#include "driver/i2c.h"
#include "esp_err.h"
#include <esp_log.h>
#include <stdio.h>

void i2c_init() {
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = TOUCH_CTP_SDA,
        .scl_io_num = TOUCH_CTP_SCL,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
    };
    conf.master.clk_speed = 400*1000;
    esp_err_t ret = i2c_param_config(I2C_USE_NUM, &conf);
    if (ret != ESP_OK) {
        ESP_LOGE("i2c_init", "i2c_param_config failed: %s", esp_err_to_name(ret));
        return;
    }

    ret = i2c_driver_install(I2C_USE_NUM, conf.mode, 0, 0, 0);
    if (ret != ESP_OK) {
        ESP_LOGE("i2c_init", "i2c_driver_install failed: %s", esp_err_to_name(ret));
        return;
    }

    // gpio_set_direction(TOUCH_CTP_SCL, GPIO_MODE_OUTPUT);
    // gpio_set_direction(TOUCH_CTP_SDA, GPIO_MODE_OUTPUT);
    // gpio_set_direction(TOUCH_CTP_RST, GPIO_MODE_OUTPUT);

    CTP_SDA_HIGH();
    CTP_SCL_HIGH();
    printf("iic init success\n");
}

esp_err_t i2c_write_reg(uint8_t reg, uint8_t value) {
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (FT_ADDRESS << 1) | I2C_MASTER_WRITE, 1);
    i2c_master_write_byte(cmd, reg, 1);
    i2c_master_write_byte(cmd, value, 1);
    i2c_master_stop(cmd);

    esp_err_t ret = i2c_master_cmd_begin(I2C_USE_NUM, cmd, 1000 / portTICK_PERIOD_MS);
    i2c_cmd_link_delete(cmd);

    return ret;
}

// 写入多个字节
esp_err_t i2c_write_bytes(uint8_t reg, uint8_t *data, size_t length) {
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (FT_ADDRESS << 1) | I2C_MASTER_WRITE, 1);
    i2c_master_write_byte(cmd, reg, 1);    // 起始寄存器地址
    
    for (uint8_t i = 0; i < length; i++) {
        i2c_master_write_byte(cmd, data[i], true);
    }
    
    i2c_master_stop(cmd);
    
    esp_err_t ret = i2c_master_cmd_begin(I2C_USE_NUM, cmd, 1000 / portTICK_PERIOD_MS);
    i2c_cmd_link_delete(cmd);
    
    return ret;
}

esp_err_t i2c_read_reg(uint8_t reg, uint8_t *data)
{
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    
    // 先写入要读取的寄存器地址
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (FT_ADDRESS << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(cmd, reg, true);
    
    // 重复起始条件，改为读取模式
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (FT_ADDRESS << 1) | I2C_MASTER_READ, true);
    
    // 读取1字节数据，最后发送NACK
    i2c_master_read_byte(cmd, data, I2C_MASTER_NACK);
    i2c_master_stop(cmd);
    
    esp_err_t ret = i2c_master_cmd_begin(I2C_USE_NUM, cmd, 1000 / portTICK_PERIOD_MS);
    i2c_cmd_link_delete(cmd);
    
    return ret;
}

esp_err_t i2c_read_bytes(uint8_t reg, uint8_t *data, size_t len)
{
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    
    // 先写入要读取的起始寄存器地址
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (FT_ADDRESS << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(cmd, reg, true);
    
    // 重复起始条件，改为读取模式
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (FT_ADDRESS << 1) | I2C_MASTER_READ, true);
    
    // 读取多个字节数据
    if (len > 1) {
        i2c_master_read(cmd, data, len - 1, I2C_MASTER_ACK);
    }
    // 最后一个字节发送NACK
    i2c_master_read_byte(cmd, data + len - 1, I2C_MASTER_NACK);
    i2c_master_stop(cmd);
    
    esp_err_t ret = i2c_master_cmd_begin(I2C_USE_NUM, cmd, 1000 / portTICK_PERIOD_MS);
    i2c_cmd_link_delete(cmd);
    
    return ret;
}

// 扫描I2C总线上的设备
void i2c_scanner() {
    printf("\nI2C Scanner\n");
    for(uint8_t addr = 0x01; addr < 0x7F; addr++) {
        i2c_cmd_handle_t cmd = i2c_cmd_link_create();
        i2c_master_start(cmd);
        i2c_master_write_byte(cmd, (addr << 1) | I2C_MASTER_WRITE, true);
        i2c_master_stop(cmd);
        
        esp_err_t ret = i2c_master_cmd_begin(I2C_USE_NUM, cmd, 500 / portTICK_PERIOD_MS);
        i2c_cmd_link_delete(cmd);
        
        if(ret == ESP_OK) {
            printf("Found device at 0x%02X\n", addr);
        }
    }
}

void ft6336_reset() {
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << TOUCH_CTP_RST),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&io_conf);
    CTP_RST_LOW();
    vTaskDelay(pdMS_TO_TICKS(10));
    CTP_RST_HIGH();
    vTaskDelay(pdMS_TO_TICKS(500));
}

void ft6336_init() {
    i2c_init();
    ft6336_reset();
    i2c_scanner();

    esp_err_t ret;

    uint8_t temp[2];
    ret = i2c_read_bytes(FT_ID_G_FOCALTECH_ID, &temp[0], 1);
    if (ret != ESP_OK) {
        printf("i2c_read_bytes error: %s\n", esp_err_to_name(ret));
        return;
    }
    if (temp[0] != 0x11) {
        printf("FT6336 IC error, 1\n");
        return;
    }
    i2c_read_bytes(FT_ID_G_CIPHER_MID, temp, 2);
    if (temp[0] != 0x26) {
        printf("FT6336 IC error, 2\n");
        return;
    }
    if (temp[1] != 0x00 && temp[1] != 0x01 && temp[1] != 0x02) {
        printf("FT6336 IC error, 3\n");
        return;
    }
    i2c_read_bytes(FT_ID_G_CIPHER_HIGH, &temp[0], 1);
    if (temp[0] != 0x64) {
        printf("FT6336 IC error, 4\n");
        return;
    }

    uint8_t work_mode = 0;
    ret = i2c_write_bytes(FT_DEVIDE_MODE, &work_mode, 1);
    if (ret != ESP_OK) {
        printf("FT6336 IC error, 5\n");
        return;
    }

    printf("FT6336 init success\n");
}

uint8_t ft6336_scan() {
    const uint16_t FT6336_TPX_TBL[2] = {FT_TP1_REG,FT_TP2_REG};
	uint8_t buf[4];
	uint8_t i=0;
	uint8_t res=0;
	uint8_t temp;
	uint8_t mode;
    uint8_t sta = 0;
    uint16_t x[CTP_MAX_TOUCH], y[CTP_MAX_TOUCH];
    uint8_t dir = 0;
	{
        esp_err_t ret = i2c_read_bytes(FT_ID_G_MODE, &mode, 1);
        if (ret != ESP_OK) {
            printf("i2c_read_bytes error: %s\n", esp_err_to_name(ret));
            return 0;
        }

		if(mode&&(mode<3))
		{
			temp=0XFF<<mode;
			sta=(~temp)|TP_PRES_DOWN|TP_CATH_PRES; 
			for(i=0;i<CTP_MAX_TOUCH;i++)
			{
                i2c_read_bytes(FT6336_TPX_TBL[i], buf, 4);
				if(sta&(1<<i))
				{
					switch(dir)
					{
						case 0:
							x[i]=((uint16_t)(buf[0]&0X0F)<<8)+buf[1];
							y[i]=((uint16_t)(buf[2]&0X0F)<<8)+buf[3];						
							break;
						case 1:
							y[i]=SCREEN_HEIGHT-(((uint16_t)(buf[0]&0X0F)<<8)+buf[1]);
							x[i]=((uint16_t)(buf[2]&0X0F)<<8)+buf[3];						
							break;
						case 2:
							x[i]=SCREEN_WIDTH-(((uint16_t)(buf[0]&0X0F)<<8)+buf[1]);
							y[i]=SCREEN_HEIGHT-(((uint16_t)(buf[2]&0X0F)<<8)+buf[3]);								
							break;
						case 3:
							y[i]=((uint16_t)(buf[0]&0X0F)<<8)+buf[1];
							x[i]=SCREEN_WIDTH-(((uint16_t)(buf[2]&0X0F)<<8)+buf[3]);	
							break;
					}
				}
			}
			res=1;
			if(x[0]==0 && y[0]==0)mode=0;
		}
	}
	if(mode==0)
	{ 
		if(sta&TP_PRES_DOWN)
		{
			sta&=~(1<<7);
		}else
		{ 
			x[0]=0xffff;
			y[0]=0xffff;
			sta&=0XE0;
		}	 
	}

	return res;
}

int ft6336_read_finger() {
    uint8_t finger = 0;
    esp_err_t ret = i2c_read_bytes(FT_REG_NUM_FINGER, &finger, 1);
    if (ret != ESP_OK) {
        printf("i2c_read_bytes error: %s\n", esp_err_to_name(ret));
        return 0;
    }
    return (int)finger;
}

void ft6336_read_xy(uint16_t *rx, uint16_t *ry) {
    uint8_t buf[4];
    esp_err_t ret = i2c_read_bytes(FT_TP1_REG, buf, 4);
    if (ret != ESP_OK) {
        printf("i2c_read_bytes error: %s\n", esp_err_to_name(ret));
        return;
    }
    if (rx != NULL) {
        *rx =((uint16_t)(buf[0]&0X0F)<<8)+buf[1];
    }
    if (ry != NULL) {
        *ry =((uint16_t)(buf[2]&0X0F)<<8)+buf[3];
    }
}

void touch_init() {
    ft6336_init();
}

uint8_t touch_scan() {
    return ft6336_scan();
}
}