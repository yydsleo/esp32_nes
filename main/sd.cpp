#include "sd.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "sdmmc_cmd.h"
#include "esp_vfs_fat.h"
#include <string.h>
#include <stdio.h>
#include <sys/unistd.h>
#include <sys/stat.h>
#include <dirent.h>
#include <unistd.h>

#define MAX_FILE_NUM 1000
#define FILE_NAME_LEN 256

static const char *TAG = "SD";
static sdmmc_card_t* card;
static const char mount_point[] = "/sdcard";
void sd_init() {
    esp_err_t ret;
    esp_vfs_fat_sdmmc_mount_config_t mount_config = {
        .format_if_mount_failed = false,
        .max_files = 5,
        .allocation_unit_size = 16 * 1024,
    };

    spi_bus_config_t bus_cfg = {
        .mosi_io_num = SD_SPI_MOSI,
        .miso_io_num = SD_SPI_MISO,
        .sclk_io_num = SD_SPI_CLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 16 * 1024,
    };

    ret = spi_bus_initialize(SPI2_HOST, &bus_cfg, SPI_DMA_CH_AUTO);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "SPI bus init failed");
        return;
    }

    sdspi_device_config_t slot_config = SDSPI_DEVICE_CONFIG_DEFAULT();
    slot_config.gpio_cs = (gpio_num_t)SD_SPI_CS;
    slot_config.host_id = SPI2_HOST;

    sdmmc_host_t host = SDSPI_HOST_DEFAULT();
    host.slot = SPI2_HOST;
    // host.max_freq_khz = SDMMC_FREQ_PROBING;
    host.max_freq_khz = 10*1000;
    
    ret = esp_vfs_fat_sdspi_mount(mount_point, &host, &slot_config, &mount_config, &card);
    
    if (ret != ESP_OK) {
        if (ret == ESP_FAIL) {
            ESP_LOGE("SD", "Failed to mount filesystem");
        } else {
            ESP_LOGE("SD", "Failed to initialize the card (%s)", esp_err_to_name(ret));
        }
        return;
    }
    sdmmc_card_print_info(stdout, card);
    ESP_LOGI(TAG, "sd init success");
}

struct sd_file *sd_list_dir(char *path, int *count) {
    DIR *dir = opendir(path);
    if (!dir) {
        ESP_LOGE(TAG, "Failed to open directory");
        return NULL;
    }
    struct dirent *entry;
    struct stat st;
    char full_path[300];

    // 最大1000个文件
    struct sd_file *files = (struct sd_file*)heap_caps_malloc(MAX_FILE_NUM * sizeof(struct sd_file), MALLOC_CAP_8BIT |MALLOC_CAP_SPIRAM);
    if (files == NULL) {
        printf("malloc failed\n");
        return NULL;
    }
    *count = 0;
    while ((entry = readdir(dir)) != NULL) {
        snprintf(full_path, sizeof(full_path), "%s/%s", mount_point, entry->d_name);
        
        if (stat(full_path, &st) == -1) {
            printf("无法获取文件信息: %s\n", full_path);
            continue;
        }

        if (S_ISDIR(st.st_mode)) {
            printf("[DIR] %-30s\t%10ld bytes\n", entry->d_name, st.st_size);
        } else {
            // printf("[FILE] %-28s\t%10ld bytes\n", entry->d_name, st.st_size);
            files[*count].len = strlen(entry->d_name);
            files[*count].file_size = st.st_size;
            files[*count].name[files[*count].len] = 0;
            memcpy(files[*count].name, entry->d_name, files[*count].len);
            *count = *count + 1;
        }
    }
    closedir(dir);
    return files;
}

void sd_release() {
    esp_vfs_fat_sdcard_unmount(mount_point, card);
    spi_bus_free(SPI2_HOST);
}

void open_sd() {
    gpio_set_direction((gpio_num_t)SD_CS, GPIO_MODE_OUTPUT);
    gpio_set_direction((gpio_num_t)SD_SPI_MISO, GPIO_MODE_OUTPUT);
    gpio_set_direction((gpio_num_t)SD_SPI_MOSI, GPIO_MODE_OUTPUT);
    gpio_set_direction((gpio_num_t)SD_SPI_CLK, GPIO_MODE_OUTPUT);
    gpio_set_direction((gpio_num_t)SD_SPI_CS, GPIO_MODE_OUTPUT);
    SD_CS_LOW();
}

void close_sd() {
    SD_CS_HIGH();
}

char *sd_read_file(const char *filename, int *size) { 
    FILE* file = fopen(filename, "rb");
    if (!file) {
        printf("Failed to open file: %s\n", filename);
        return NULL;
    }
    // get file size
    fseek(file, 0, SEEK_END);
    *size = ftell(file);
    rewind(file);

    // char *buffer = malloc_heap(*size);
    char *buffer = (char *)heap_caps_malloc(*size, MALLOC_CAP_8BIT |MALLOC_CAP_SPIRAM);
    size_t read_len = fread(buffer, 1, *size, file);
    if (read_len != *size) {
        printf("Failed to read file: %s\n", filename);
        free(buffer);
        return NULL;
    }
    return buffer;
}

