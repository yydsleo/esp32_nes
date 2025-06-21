#include <stdio.h>
#include <math.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/uart.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_rom_sys.h"
#include "esp_random.h"
#include "tft.h"
#include "sd.h"
#include "sound.h"
#include "touch.h"
// nes
#include "InfoNES.h"
#include "InfoNES_System.h"
#include "InfoNES_pAPU.h"
#include "InfoNES_Mapper.h"
static const char* TAG = "main";

void lv_tick_task(void *arg)
{
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(5));
        // lv_tick_inc(5);
        // lv_task_handler();
    }
}

int get_fps() {
    static int fps = 0;
    static uint64_t start_time = 0;
    fps++;
    uint64_t end_time = esp_timer_get_time();
    if (end_time - start_time >= 1000000) {
        printf("Detal Time: %d, FPS: %d\n",
                (int)(end_time - start_time), fps);
        fps = 0;
        start_time = end_time;
    }

    return fps;
}

char *nes_rom;
int nes_rom_size;
int rom_off = 0;

#define CC(x) (((x >> 1) & 15) | (((x >> 6) & 15) << 4) | (((x >> 11) & 15) << 8))

WORD NesPalette[64] = {
    CC(0x39ce), CC(0x1071), CC(0x0015), CC(0x2013), CC(0x440e), CC(0x5402), CC(0x5000), CC(0x3c20),
    CC(0x20a0), CC(0x0100), CC(0x0140), CC(0x00e2), CC(0x0ceb), CC(0x0000), CC(0x0000), CC(0x0000),
    CC(0x5ef7), CC(0x01dd), CC(0x10fd), CC(0x401e), CC(0x5c17), CC(0x700b), CC(0x6ca0), CC(0x6521),
    CC(0x45c0), CC(0x0240), CC(0x02a0), CC(0x0247), CC(0x0211), CC(0x0000), CC(0x0000), CC(0x0000),
    CC(0x7fff), CC(0x1eff), CC(0x2e5f), CC(0x223f), CC(0x79ff), CC(0x7dd6), CC(0x7dcc), CC(0x7e67),
    CC(0x7ae7), CC(0x4342), CC(0x2769), CC(0x2ff3), CC(0x03bb), CC(0x0000), CC(0x0000), CC(0x0000),
    CC(0x7fff), CC(0x579f), CC(0x635f), CC(0x6b3f), CC(0x7f1f), CC(0x7f1b), CC(0x7ef6), CC(0x7f75),
    CC(0x7f94), CC(0x73f4), CC(0x57d7), CC(0x5bf9), CC(0x4ffe), CC(0x0000), CC(0x0000), CC(0x0000),
};


void load_rom() {
    InfoNES_ReadRom(NULL);
}

extern "C"
void app_main(void)
{
    sound_init();
    sound_data_init(0.01);

    open_sd();
    sd_init();
    // sd_list_dir();
    // play_wav_file("/sdcard/test4.wav");
    // sound_stop();

    nes_rom = sd_read_file("/sdcard/wuziqi.nes", &nes_rom_size);
    printf("read nes rom size: %d\n", nes_rom_size);

    sd_release();
    close_sd();

    tft_init();
    tft_clear_screen(-1);
    touch_init();
   
    /*
    lv_init();
    lv_port_disp_init();
    lv_port_indev_init();

    lv_obj_t *slider = lv_slider_create(lv_scr_act());
    lv_obj_set_size(slider, 200, 20);
    lv_obj_center(slider);

    xTaskCreatePinnedToCore(lv_tick_task, "lv_tick_task", 4096, NULL, 5, 0, 1);
    TickType_t cnt = xTaskGetTickCount();
    */

    // load_rom();
    // InfoNES_ReadRom(NULL);
    WorkFrame = (WORD*)heap_caps_malloc(NES_DISP_WIDTH * NES_DISP_HEIGHT * 2, MALLOC_CAP_8BIT |MALLOC_CAP_SPIRAM);
    RAM = (BYTE *)heap_caps_malloc(RAM_SIZE, MALLOC_CAP_8BIT |MALLOC_CAP_SPIRAM); 
    SRAM = (BYTE *)heap_caps_malloc(SRAM_SIZE, MALLOC_CAP_8BIT |MALLOC_CAP_SPIRAM);
    // SRAM = (BYTE *)malloc(SRAM_SIZE);
    PPURAM = (BYTE *)heap_caps_malloc(PPURAM_SIZE, MALLOC_CAP_8BIT |MALLOC_CAP_SPIRAM);
    SPRRAM = (BYTE *)heap_caps_malloc(SPRRAM_SIZE, MALLOC_CAP_8BIT |MALLOC_CAP_SPIRAM);
    ChrBuf = (BYTE *)heap_caps_malloc(CHRBUF_SIZE, MALLOC_CAP_8BIT |MALLOC_CAP_SPIRAM);
    DRAM = (BYTE *)heap_caps_malloc(DRAM_SIZE, MALLOC_CAP_8BIT |MALLOC_CAP_SPIRAM);
    InfoNES_Load(NULL);
    InfoNES_Main();
    while(1)
    {
        get_fps();
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}

int InfoNES_Menu(){
  // if(quit) return -1;
  return 0;
}


int InfoNES_ReadRom(const char *pszFileName) {
    printf("ReadRom\n");
    memcpy(&NesHeader, nes_rom + rom_off, sizeof(NesHeader));
    rom_off += sizeof(NesHeader);
    if (memcmp(NesHeader.byID, "NES\x1A", 4) != 0) {
        printf("Invalid NES file\n");
        return -1;
    }

    /* Clear SRAM */
    memset(SRAM, 0, SRAM_SIZE);
    if(NesHeader.byInfo1 & 4){
        memcpy(&SRAM[0x1000], nes_rom + rom_off, 512);
        rom_off += 512;
    }
    // printf("rom size: %d\n", NesHeader.byRomSize * 0x4000);
    ROM = (BYTE*)malloc(NesHeader.byRomSize * 0x4000);
    memcpy(ROM, nes_rom + rom_off, NesHeader.byRomSize * 0x4000);
    rom_off += NesHeader.byRomSize * 0x4000;
    if (NesHeader.byVRomSize > 0) {
        VROM = (BYTE *)malloc(NesHeader.byVRomSize * 0x2000);
        memcpy(VROM, nes_rom + rom_off, NesHeader.byVRomSize * 0x2000);
        rom_off += NesHeader.byVRomSize * 0x2000;
    }

    printf("rom size:%d, rom_off: %d\n", nes_rom_size, rom_off);
    return 0;
}

void InfoNES_ReleaseRom(){
  if(ROM){
    free(ROM);
    ROM=NULL;
  }

  if(VROM){
    free(VROM);
    VROM=NULL;
  }
}

void InfoNES_LoadFrame(){
    int	x, y;
    WORD *pw;	

    uint16_t *buf = get_screen_buf();
    pw = WorkFrame;

    for(y=0; y<NES_DISP_HEIGHT; y++){
        uint16_t *p = &buf[y * SCREEN_WIDTH];
        for(x=0; x<NES_DISP_WIDTH; x++){  
            *p = ((*pw) & 0x7fe0 << 1) | ((*pw) & 0x001f);
            p++;
            pw++;
        }
        // pw += 16;
    }
    tft_full_rectangle(0, 0, NES_DISP_WIDTH, NES_DISP_HEIGHT);
    get_fps();
}

void InfoNES_PadState( DWORD *pdwPad1, DWORD *pdwPad2, DWORD *pdwSystem )
{
}

void *InfoNES_MemoryCopy(void *dest, const void *src, int count){
  memcpy(dest, src, count);
  return dest;
}

void *InfoNES_MemorySet( void *dest, int c, int count ){
  memset( dest, c, count);  
  return dest;
}

void InfoNES_DebugPrint( char *pszMsg ) {
  fprintf(stderr,"%s\n", pszMsg);
}

void InfoNES_Wait(){}

void InfoNES_SoundInit( void ){}

int InfoNES_SoundOpen( int samples_per_sync, int sample_rate ){
  /* Successful */
  return 1;
}

void InfoNES_SoundClose( void ){
    sound_stop();
}

/* Sound Output 5 Waves - 2 Pulse, 1 Triangle, 1 Noise. 1 DPCM */
void InfoNES_SoundOutput(int samples, BYTE *wave1, BYTE *wave2, BYTE *wave3, BYTE *wave4, BYTE *wave5){
    uint8_t *buffer = (uint8_t*)malloc(samples);
    for (int i = 0; i < samples; i++) {
        int mixed = (wave1[i] + wave2[i] + wave3[i] + wave4[i] + wave5[i]) / 5;
        buffer[i] = (uint8_t)mixed * 0.05;
    }
    sound_play_async(buffer, samples);
    free(buffer);
}

void InfoNES_MessageBox(char *pszMsg, ...){}