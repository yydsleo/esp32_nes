#ifndef _SD_H_
#define _SD_H_ 

extern "C" {

#define SD_CS 7
#define SD_SPI_MISO 13
#define SD_SPI_MOSI 11
#define SD_SPI_CLK  12
#define SD_SPI_CS   10

#define SD_CS_LOW() gpio_set_level((gpio_num_t)SD_CS, 0)
#define SD_CS_HIGH() gpio_set_level((gpio_num_t)SD_CS, 1)

void sd_init();
void sd_list_dir();
void sd_release();
void open_sd();
void close_sd();

char* sd_read_file(const char *filename, int *size);

}

#endif