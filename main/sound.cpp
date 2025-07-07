#include "sound.h"
#include "esp_log.h"
#include "esp_timer.h"
#include <driver/i2s.h>
#include <driver/i2s_std.h>
#include <math.h>
#include <string.h>

static const char* TAG = "main";

// #define SAMPLE_RATE 44100
#define SAMPLE_RATE 44100
#define SINE_FREQ 2000
#define AMPLITUDE 32767
#define DATA_BUF_LEN 735


const size_t SOUND_BUFFER_LEN = 2;
uint8_t *sound_buffers[SOUND_BUFFER_LEN];
size_t sound_buffers_len[SOUND_BUFFER_LEN];
size_t sound_buffers_flag[SOUND_BUFFER_LEN];
int sound_buffer_tail, sound_buffer_head;

int sound_enable = 0;

int FRAME_DATA_SIZE;

void play_wav_data(void *arg)
{
    uint64_t total_play = 0;
    while (1) {
        if (sound_buffers_flag[sound_buffer_tail] == 0) {
            vTaskDelay(pdMS_TO_TICKS(5));
            continue;
        }
        uint8_t *buffer = sound_buffers[sound_buffer_tail];
        size_t bytes_read = sound_buffers_len[sound_buffer_tail];
        total_play = total_play + bytes_read;

        SOUND_SD_HIGH();
        uint64_t time1 = esp_timer_get_time();
        sound_play(buffer, bytes_read);
        uint64_t time2 = esp_timer_get_time();
        // printf("byte: %d, time: %lld\n", bytes_read, time2 - time1);
        SOUND_SD_LOW();
        sound_buffers_len[sound_buffer_tail] = 0;
        sound_buffers_flag[sound_buffer_tail] = 0;
        sound_buffer_tail = (sound_buffer_tail + 1) % SOUND_BUFFER_LEN;
    }
}

void sound_spi_init() {
    i2s_config_t i2s_config = {
        .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX | I2S_MODE_RX),
        .sample_rate = SAMPLE_RATE,
        .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
        .channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT,
        .communication_format = I2S_COMM_FORMAT_I2S,
        .dma_buf_count = 2,
        .dma_buf_len = DATA_BUF_LEN,
        .use_apll = true,
    };

    i2s_pin_config_t pin_config = {
        .bck_io_num = SOUND_BCLK,
        .ws_io_num = SOUND_LRC,
        .data_out_num = SOUND_DIN,
        .data_in_num = -1
    };

    FRAME_DATA_SIZE = SAMPLE_RATE * 2 * 2;

    i2s_driver_install(I2S_NUM_1, &i2s_config, 0, NULL);
    i2s_set_pin(I2S_NUM_1, &pin_config);
    sound_enable = 1;
    gpio_set_direction((gpio_num_t)SOUND_SD, GPIO_MODE_OUTPUT);
    SOUND_SD_HIGH();
}

void sound_init() {
    sound_spi_init();
    // 启动定时任务来播放音频
    for (int i = 0; i < SOUND_BUFFER_LEN; i++) {
        sound_buffers[i] = (uint8_t*)heap_caps_malloc(FRAME_DATA_SIZE, MALLOC_CAP_8BIT |MALLOC_CAP_SPIRAM);
        sound_buffers_len[i] = 0;
        sound_buffers_flag[i] = 0;
    }
    sound_buffer_tail = sound_buffer_head = 0;
    xTaskCreatePinnedToCore(play_wav_data, "play_wav_data", 4096, NULL, 5, 0, 1);
}

void sound_play(uint8_t *data, size_t len) {
    size_t bytes_written;
    i2s_write(I2S_NUM_1, data, len, &bytes_written, portMAX_DELAY);
}

void sound_stop() {
    // i2s_stop(I2S_NUM_1);
    // i2s_zero_dma_buffer(I2S_NUM_1);
    SOUND_SD_LOW();
    vTaskDelay(pdMS_TO_TICKS(50));  // 等待 50ms
    sound_enable = 0;
}

void sound_play_async(uint8_t *data, size_t len) {
    while (true) {
        if (sound_buffers_flag[sound_buffer_head] == 1) {
            vTaskDelay(pdMS_TO_TICKS(1));
            continue;
        }
        if (len > FRAME_DATA_SIZE) {
            perror("sound buffer too small");
            return;
        }
        // printf("len: %d\n", sound_buffers_len[sound_buffer_head]);
        int old_len = sound_buffers_len[sound_buffer_head];
        int remain_len = 0;
        if (old_len + len <= FRAME_DATA_SIZE) {
            memcpy(sound_buffers[sound_buffer_head] + old_len, data, len);
            old_len += len;
            sound_buffers_len[sound_buffer_head] = old_len;
        } else {
            remain_len = old_len + len - FRAME_DATA_SIZE;
            memcpy(sound_buffers[sound_buffer_head] + old_len, data, FRAME_DATA_SIZE - old_len);
            old_len = FRAME_DATA_SIZE;
        }

        // 填充完1s的数据了，可以播放了
        if (old_len == FRAME_DATA_SIZE) {
            sound_buffers_flag[sound_buffer_head] = 1;
            sound_buffers_len[sound_buffer_head] = FRAME_DATA_SIZE;
            sound_buffer_head = (sound_buffer_head + 1) % SOUND_BUFFER_LEN;
        }
        // 此时拷贝多出来的数据要填充到下一个位置
        if (remain_len > 0) {
            memcpy(sound_buffers[sound_buffer_head], data + len - remain_len, remain_len);
            sound_buffers_len[sound_buffer_head] = remain_len;
        }
        break;
    }
}

uint8_t *pcm_data;
void sound_data_init(float volume) {
    pcm_data = (uint8_t*)heap_caps_malloc(SAMPLE_RATE * 2, MALLOC_CAP_8BIT |MALLOC_CAP_SPIRAM);
    for (int i = 0; i < SAMPLE_RATE; i++) {
        pcm_data[2 * i] = AMPLITUDE * sin(2 * M_PI * SINE_FREQ * i / SAMPLE_RATE);
        // pcm_data[2 * i] = AMPLITUDE;
        pcm_data[2 * i + 1] = pcm_data[2 * i];

        pcm_data[2 * i] = pcm_data[2 * i] * volume;
        pcm_data[2 * i + 1] = pcm_data[2 * i + 1] * volume;
    }
}

void sound_test_play() {
    sound_play(pcm_data, SAMPLE_RATE);
    sound_play_async(pcm_data, SAMPLE_RATE);
}


// WAV 文件头结构体
typedef struct {
    char chunk_id[4];
    uint32_t chunk_size;
    char format[4];
    char subchunk1_id[4];
    uint32_t subchunk1_size;
    uint16_t audio_format;
    uint16_t num_channels;
    uint32_t sample_rate;
    uint32_t byte_rate;
    uint16_t block_align;
    uint16_t bits_per_sample;
    char subchunk2_id[4];
    uint32_t subchunk2_size;
} wav_header_t;

void play_wav_file(const char* filename) {
    // 读取音频数据并播放
    FILE* file = fopen(filename, "rb");
    if (!file) {
        printf("Failed to open file: %s\n", filename);
        return;
    }
    
    // 读取 WAV 文件头
    wav_header_t header;
    fread(&header, sizeof(wav_header_t), 1, file);
    
    // 验证 WAV 文件格式
    if (memcmp(header.chunk_id, "RIFF", 4) != 0 || 
        memcmp(header.format, "WAVE", 4) != 0) {
        printf("Invalid WAV file\n");
        fclose(file);
        return;
    }

    printf("Audio format: %d\n", header.audio_format);
    printf("Channels: %d\n", header.num_channels);
    printf("Sample rate: %ld\n", header.sample_rate);
    printf("Bits per sample: %d\n", header.bits_per_sample);
    printf("Data size: %ld\n", header.subchunk2_size);

    // 设置 I2S 采样率
    i2s_set_sample_rates(I2S_NUM_1, header.sample_rate);

    uint8_t buffer[1024];
    while (true) {
        size_t bytes_read = fread(buffer, 1, 1024, file);
        if (bytes_read == 0) {
            ESP_LOGI(TAG, "play end");
            break;
        }
        for (size_t i = 0; i < bytes_read; i++) {
            buffer[i] = buffer[i];
        }
        sound_play_async(buffer, 1024);
    }
    fclose(file);
}