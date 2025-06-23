#ifndef _SOUND_H_
#define _SOUND_H_ 
#include <stdio.h>
#include "driver/gpio.h"

#define SOUND_SD 16
#define SOUND_BCLK 17
#define SOUND_LRC 18
// #define SOUND_DOUT 19
#define SOUND_DIN 20
// #define SOUND_MCLK 21

#define SOUND_SD_LOW() gpio_set_level((gpio_num_t)SOUND_SD, 0)
#define SOUND_SD_HIGH() gpio_set_level((gpio_num_t)SOUND_SD, 1)

void sound_init();
void sound_data_init(float volume);
void sound_play(uint8_t *data, size_t size);
void sound_stop();
void sound_play_async(uint8_t *data, size_t size);
void sound_test_play();

void play_wav_file(const char *filename);
#endif