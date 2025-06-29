#ifndef _SD_H_
#define _SD_H_ 

extern "C" {

struct sd_file {
    char name[256];
    int len;
    int file_size;
};
#define SD_CS 7
#define SD_SPI_MISO 13
#define SD_SPI_MOSI 11
#define SD_SPI_CLK  12
#define SD_SPI_CS   10

#define SD_CS_LOW() gpio_set_level((gpio_num_t)SD_CS, 0)
#define SD_CS_HIGH() gpio_set_level((gpio_num_t)SD_CS, 1)

void sd_init();
struct sd_file *sd_list_dir(char *path, int *count);
void sd_release();
void open_sd();
void close_sd();

char* sd_read_file(const char *filename, int *size);

}

#endif