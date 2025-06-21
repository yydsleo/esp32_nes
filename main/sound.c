#include "sound.h"
#include "esp_timer.h"
#include <driver/i2s.h>
#include <math.h>
#include <string.h>

void sound_init() {
    i2s_config_t i2s_config = {
        .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX | I2S_MODE_RX),
        .sample_rate = 44100,
        .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
        .channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT,
        .communication_format = I2S_COMM_FORMAT_I2S,
        .dma_buf_count = 8,
        .dma_buf_len = 1024,
        .use_apll = true,
    };

    i2s_pin_config_t pin_config = {
        .bck_io_num = SOUND_BCLK,
        .ws_io_num = SOUND_LRC,
        .data_out_num = SOUND_DIN,
        .data_in_num = -1
    };

    i2s_driver_install(I2S_NUM_1, &i2s_config, 0, NULL);
    i2s_set_pin(I2S_NUM_1, &pin_config);
}

uint8_t *pcm_data;
#define SAMPLE_RATE 44100
#define SINE_FREQ 20000
#define AMPLITUDE 32767
void sound_data_init(float volume) {
    pcm_data = heap_caps_malloc(SAMPLE_RATE * 2, MALLOC_CAP_8BIT |MALLOC_CAP_SPIRAM);
    for (int i = 0; i < SAMPLE_RATE; i++) {
        pcm_data[2 * i] = AMPLITUDE * sin(2 * M_PI * SINE_FREQ * i / SAMPLE_RATE);
        // pcm_data[2 * i] = AMPLITUDE;
        pcm_data[2 * i + 1] = pcm_data[2 * i];

        pcm_data[2 * i] = pcm_data[2 * i] * volume;
        pcm_data[2 * i + 1] = pcm_data[2 * i + 1] * volume;
    }
}

void sound_play(uint8_t *data, size_t len) {
    size_t bytes_written;
    i2s_write(I2S_NUM_1, data, len, &bytes_written, portMAX_DELAY);
}

void sound_direct_play() {
    sound_play(pcm_data, SAMPLE_RATE);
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

uint8_t *buffer1, *buffer2;
uint8_t *buffers[2];
size_t buffers_len[2];
size_t buffer_count = 2;
int buffer_tail = 0, buffer_head = 0;

void read_wav_data(void *arg)
{
    const char *filename = (const char *)arg;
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

    buffer1 = heap_caps_malloc(header.sample_rate * header.num_channels/2, MALLOC_CAP_8BIT |MALLOC_CAP_SPIRAM);
    buffer2 = heap_caps_malloc(header.sample_rate * header.num_channels/2, MALLOC_CAP_8BIT |MALLOC_CAP_SPIRAM);
    buffers[0] = buffer1;
    buffers[1] = buffer2;
    // 设置 I2S 采样率
    i2s_set_sample_rates(I2S_NUM_1, header.sample_rate);

    while (1) {
        if (buffers_len[buffer_head] != 0) {
            vTaskDelay(pdMS_TO_TICKS(1));
            continue;
        }
        uint8_t *buffer = buffers[buffer_head];
        uint64_t time1 = esp_timer_get_time();
        size_t bytes_read = fread(buffer, 1, header.sample_rate * header.num_channels/2, file);
        uint64_t time2 = esp_timer_get_time();
        for (size_t i = 0; i < bytes_read; i++) {
            buffer[i] = buffer[i];
        }
        // printf("read wav data: %lld us\n", (time2 - time1));
        // printf("file read data: %u\n", bytes_read);
        buffers_len[buffer_head] = bytes_read;
        buffer_head = (buffer_head + 1) % (buffer_count);
    }
    fclose(file);
}

void play_wav_file(const char* filename) {
    // 读取音频数据并播放
    size_t bytes_read;
    size_t total_read = 0;
    memset(buffers_len, 0, sizeof(buffers_len));

    xTaskCreatePinnedToCore(read_wav_data, "read_wav_data", 4096, (void*)filename, 5, 0, 0);

    while (true) {
        if (buffer_tail == buffer_head) {
            vTaskDelay(pdMS_TO_TICKS(1));
            continue;
        }
        uint8_t *buffer = buffers[buffer_tail];
        bytes_read = buffers_len[buffer_tail];
        total_read = total_read + bytes_read;

        // printf("total_read: %u\n", total_read);
        uint64_t time1 = esp_timer_get_time();
        sound_play(buffer, bytes_read);
        uint64_t time2 = esp_timer_get_time();
        // printf("soudn play spend time: %lld us\n", (time2 - time1));
        buffers_len[buffer_tail] = 0;
        buffer_tail = (buffer_tail + 1) % buffer_count;
    }

}