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

#include "lv_port_disp_template.h"
#include "lv_port_indev_template.h"

// nes
#include "InfoNES.h"
#include "InfoNES_System.h"
#include "InfoNES_pAPU.h"
#include "InfoNES_Mapper.h"
static const char* TAG = "main";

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



// nes 显示相关
//# #define CC(x) (((x >> 1) & 15) | (((x >> 6) & 15) << 4) | (((x >> 11) & 15) << 8))

#define CC(x) (x&0xffff)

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

// nes rom相关
char nes_rom_path[256];
char *nes_rom;
int nes_rom_size;
int rom_off = 0;
struct sd_file *nes_files;
int nes_file_num;

// nes 按键
int nes_left, nes_right, nes_up, nes_down;
int nes_a, nes_b, nes_select, nes_start;
struct pad_rect {
    uint16_t x, y, w, h;
};
struct pad_rect pad_up = { 65, 300, 40, 40 };
struct pad_rect pad_down = { 65, 410, 40, 40 };
struct pad_rect pad_left = { 10, 355, 40, 40 };
struct pad_rect pad_right = { 120, 355, 40, 40 };
struct pad_rect pad_b = { 200, 355, 40, 40 };
struct pad_rect pad_a = { 270, 355, 40, 40 };
struct pad_rect pad_select = { 200, 300, 40, 40 };
struct pad_rect pad_start = { 270, 300, 40, 40 };

int in_pad_rect(uint16_t x, uint16_t y, struct pad_rect rect) {
    if (x >= rect.x && x < rect.x + rect.w && y >= rect.y && y < rect.y + rect.h) {
        return 1;
    }
    return 0;
}

void nes_pad(void *arg)
{
    while (1) {
        nes_up = nes_down = nes_a = nes_b = nes_left = nes_right = nes_start = nes_select = 0;
        if (ft6336_read_finger()) {
            uint16_t rx, ry;
            ft6336_read_xy(&rx, &ry);
            if (in_pad_rect(rx, ry, pad_up)) {
                nes_up = 1;
                // printf("nes up\n");
            }
            if (in_pad_rect(rx, ry, pad_down)) {
                nes_down = 1;
                // printf("nes down\n");
            }
            if (in_pad_rect(rx, ry, pad_left)) {
                nes_left = 1;
                // printf("nes left\n");
            }
            if (in_pad_rect(rx, ry, pad_right)) {
                nes_right = 1;
                // printf("nes right\n");
            }
            if (in_pad_rect(rx, ry, pad_a)) {
                nes_a = 1;
                // printf("nes a\n");
            }
            if (in_pad_rect(rx, ry, pad_b)) {
                nes_b = 1;
                // printf("nes b\n");
            }
            if (in_pad_rect(rx, ry, pad_select)) {
                nes_select = 1;
                // printf("nes select\n");
            }
            if (in_pad_rect(rx, ry, pad_start)) {
                nes_start = 1;
                // printf("nes start\n");
            }
        }
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}

// nes 模拟器相关
void nes_startup() {
    WorkFrame = (WORD*)heap_caps_malloc(NES_DISP_WIDTH * NES_DISP_HEIGHT * 2, MALLOC_CAP_8BIT |MALLOC_CAP_SPIRAM);
    RAM = (BYTE *)heap_caps_malloc(RAM_SIZE, MALLOC_CAP_8BIT |MALLOC_CAP_SPIRAM); 
    SRAM = (BYTE *)heap_caps_malloc(SRAM_SIZE, MALLOC_CAP_8BIT |MALLOC_CAP_SPIRAM);
    PPURAM = (BYTE *)heap_caps_malloc(PPURAM_SIZE, MALLOC_CAP_8BIT |MALLOC_CAP_SPIRAM);
    SPRRAM = (BYTE *)heap_caps_malloc(SPRRAM_SIZE, MALLOC_CAP_8BIT |MALLOC_CAP_SPIRAM);
    ChrBuf = (BYTE *)heap_caps_malloc(CHRBUF_SIZE, MALLOC_CAP_8BIT |MALLOC_CAP_SPIRAM);
    DRAM = (BYTE *)heap_caps_malloc(DRAM_SIZE, MALLOC_CAP_8BIT |MALLOC_CAP_SPIRAM);

    // RAM = (BYTE *)malloc(RAM_SIZE);
    // SRAM = (BYTE *)malloc(SRAM_SIZE);
    // PPURAM = (BYTE *)malloc(PPURAM_SIZE);
    // SPRRAM = (BYTE *)malloc(SPRRAM_SIZE);
    // ChrBuf = (BYTE *)malloc(CHRBUF_SIZE);
    // DRAM = (BYTE *)malloc(DRAM_SIZE);


    // 画四个几个按钮
    tft_full_rectangle_color(pad_left.x, pad_left.y, pad_left.x + pad_left.w, pad_left.y + pad_left.h, BLACK);
    tft_full_rectangle_color(pad_right.x, pad_right.y, pad_right.x + pad_right.w, pad_right.y + pad_right.h, BLACK);
    tft_full_rectangle_color(pad_up.x, pad_up.y, pad_up.x + pad_up.w, pad_up.y + pad_up.h, BLACK);
    tft_full_rectangle_color(pad_down.x, pad_down.y, pad_down.x + pad_down.w, pad_down.y + pad_down.h, BLACK);
    tft_full_rectangle_color(pad_a.x, pad_a.y, pad_a.x + pad_a.w, pad_a.y + pad_a.h, BLACK);
    tft_full_rectangle_color(pad_b.x, pad_b.y, pad_b.x + pad_b.w, pad_b.y + pad_b.h, BLACK);
    tft_full_rectangle_color(pad_select.x, pad_select.y, pad_select.x + pad_select.w, pad_select.y + pad_select.h, BLACK);
    tft_full_rectangle_color(pad_start.x, pad_start.y, pad_start.x + pad_start.w, pad_start.y + pad_start.h, BLACK);
    xTaskCreatePinnedToCore(nes_pad, "nes_pad", 4096, NULL, 5, 0, 1);
    InfoNES_Load(NULL);
    InfoNES_Main();
}

// lvgl 展示前端控制台

int lvgl_exit = 0;
void lv_tick_task(void *arg)
{
    while (lvgl_exit == 0) {
        vTaskDelay(pdMS_TO_TICKS(5));
        lv_tick_inc(5);
        // lv_task_handler();
    }
    vTaskDelete(NULL); // 终止当前任务
}

static void btn_event_handler(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t * btn = lv_event_get_target(e);

    if(code == LV_EVENT_CLICKED)  {
        lv_obj_t *label = lv_obj_get_child(btn, 1);
        if (label != NULL) {
            const char *text = lv_label_get_text(label);
            printf("text: %s, context: %s\n", text, (char *)e->user_data);
            memset(nes_rom_path, 0, sizeof(nes_rom_path));
            sprintf(nes_rom_path, "/sdcard/%s", (char*)e->user_data);
            lvgl_exit = 1;
        }
        LV_LOG_USER("Clicked: %s", lv_list_get_btn_text(list, btn));
    }
}

void lvgl_delete_all_children(lv_obj_t * parent) {
    lv_obj_t * child;
    while((child = lv_obj_get_child(parent, 0))) {
        lvgl_delete_all_children(child);  // 先递归删除子对象
        lv_obj_del(child);          // 然后删除当前对象
    }
}

void lvgl_startup() {
    // lvgl相关
    lvgl_exit = 0;
    lv_init();
    lv_port_disp_init();
    lv_port_indev_init();
    // 创建lvgl列表
    /* 设置列表样式 */
    /* 创建一个列表 */
    lv_obj_t * list = lv_list_create(lv_scr_act());  // 在活动屏幕上创建列表
    lv_obj_set_style_text_font(list, &lv_font_montserrat_16, 0);
    lv_obj_set_size(list, SCREEN_WIDTH, SCREEN_HEIGHT);                 // 设置列表大小
    lv_obj_center(list);                             // 居中列表

    static lv_style_t list_style;
    lv_style_init(&list_style);
    lv_style_set_bg_color(&list_style, lv_color_hex(0xf0f0f0));
    lv_style_set_border_width(&list_style, 2);
    lv_style_set_border_color(&list_style, lv_color_hex(0x333333));
    lv_style_set_radius(&list_style, 5);
    lv_obj_add_style(list, &list_style, 0);
    /* 设置滚动条模式 */
    lv_obj_set_scrollbar_mode(list, LV_SCROLLBAR_MODE_AUTO);
    /* 设置列表动画 */
    lv_obj_set_style_anim_time(list, 300, LV_STATE_DEFAULT);
    // for (int i = 0; i < nes_file_num / 10; i++) {
    for (int i = 0; i < 100; i++) {
        char buf[64];
        memset(buf, 0, sizeof(buf));
        sprintf(buf, "%-10d %20dKiB", i, nes_files[i].file_size / 1024);
        lv_obj_t *list_btn = lv_list_add_btn(list, LV_SYMBOL_FILE, buf);
        lv_obj_add_event_cb(list_btn, btn_event_handler, LV_EVENT_CLICKED, nes_files[i].name);
        lv_obj_add_style(list_btn, &list_style, 0);
    }

    xTaskCreatePinnedToCore(lv_tick_task, "lv_tick_task", 4096, NULL, 5, 0, 1);
    TickType_t cnt = xTaskGetTickCount();

    while(lvgl_exit == 0)
    {
        get_fps();
        lv_timer_handler();
        vTaskDelay(pdMS_TO_TICKS(5));
    }
    lvgl_delete_all_children(lv_scr_act());
}

extern "C"
void app_main(void)
{
    sound_init();
    sound_data_init(0.01);

    open_sd();
    sd_init();
    nes_files = sd_list_dir("/sdcard/", &nes_file_num);
    printf("file num: %d\n", nes_file_num);
    // play_wav_file("/sdcard/test4.wav");
    // sound_stop();

    sd_release();
    close_sd();

    tft_init();
    tft_clear_screen(-1);
    touch_init();

    /*
    uint8_t color = 0;
    while (true) {
        uint16_t *buf = get_avaiable_buf();
        memset(buf, color, SCREEN_HEIGHT * SCREEN_WIDTH * 2);
        if (color >= 0x0ff) {
            color = 0;
        } else {
            color++;
        }
        render_async(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
        get_fps();
    }
        */
    printf("lvgl start\n");
    lvgl_startup();

    printf("nes start\n");
    tft_release();
    open_sd();
    sd_init();
    // nes_rom = sd_read_file("/sdcard/超级马里奥3.nes", &nes_rom_size);
    nes_rom = sd_read_file(nes_rom_path, &nes_rom_size);
    printf("read nes rom size: %d\n", nes_rom_size);
    sd_release();
    close_sd();
    tft_init();
    tft_clear_screen(-1);
    // touch_init();
    nes_startup();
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

void InfoNES_ReleaseRom() {
  if(ROM){
    free(ROM);
    ROM=NULL;
  }

  if(VROM){
    free(VROM);
    VROM=NULL;
  }
}

void InfoNES_LoadFrame() {
    int	x, y;
    WORD *pw;	

    get_fps();
    uint16_t *buf = get_avaiable_buf();
    if (buf == NULL) {
        return;
    }
    pw = WorkFrame;

    for(y=0; y<NES_DISP_HEIGHT; y++){
        uint16_t *p = &buf[y * SCREEN_WIDTH];
        for(x=0; x<NES_DISP_WIDTH; x++){  
            *p = ((*pw) & 0x7fe0 << 1) | ((*pw) & 0x001f);
            // *p = *pw;
            p++;
            pw++;
        }
    }

    render_async(0, 0, NES_DISP_WIDTH, NES_DISP_HEIGHT);

    vTaskDelay(pdMS_TO_TICKS(1));
}

void InfoNES_PadState(DWORD *pdwPad1, DWORD *pdwPad2, DWORD *pdwSystem)
{
  DWORD pad1 = 0;
  if (nes_start) {
      pad1 |= (1 << 3); // start
  }
  if (nes_select) {
      pad1 |= (1 << 2); // select
  }
  if (nes_b) {
      pad1 |= (1 << 1);
  }
  if (nes_a) {
      pad1 |= (1 << 0); // A
  }
  if (nes_right) {
      pad1 |= (1 << 7);
  }
  if (nes_left) {
      pad1 |= (1 << 6);
  }
  if (nes_down) {
      pad1 |= (1 << 5);
  }
  if (nes_up) {
      pad1 |= (1 << 4);
  }

  *pdwPad1 = pad1;
  *pdwPad2 = 0;
  *pdwSystem = PAD_SYS_OK;
}

void *InfoNES_MemoryCopy(void *dest, const void *src, int count) {
  memcpy(dest, src, count);
  return dest;
}

void *InfoNES_MemorySet(void *dest, int c, int count) {
  memset( dest, c, count);  
  return dest;
}

void InfoNES_DebugPrint(char *pszMsg) {
  fprintf(stderr,"%s\n", pszMsg);
}

void InfoNES_Wait(){}

void InfoNES_SoundInit(void){}

int InfoNES_SoundOpen(int samples_per_sync, int sample_rate) {
  /* Successful */
  return 1;
}

void InfoNES_SoundClose(void) {
    sound_stop();
}

#define SOUND_BUFFER_SIZE 735 * 4
uint8_t nes_sound_buffer[SOUND_BUFFER_SIZE];
/* Sound Output 5 Waves - 2 Pulse, 1 Triangle, 1 Noise. 1 DPCM */
void InfoNES_SoundOutput(int samples, BYTE *wave1, BYTE *wave2, BYTE *wave3, BYTE *wave4, BYTE *wave5) {
    for (int i = 0; i < samples; i++) {
        int mixed = ((int)wave1[i] + (int)wave2[i] + (int)wave3[i] + (int)wave4[i] + (int)wave5[i]) / 5;
        mixed = (mixed - 128) * 256;
        mixed = mixed * 0.1; // 调整音量

        nes_sound_buffer[i * 4] = (uint8_t)(mixed & 0xff);
        nes_sound_buffer[i * 4 + 1] = (uint8_t)((mixed >> 8) & 0xff);
        nes_sound_buffer[i * 4 + 2] = (uint8_t)(mixed & 0xff);
        nes_sound_buffer[i * 4 + 3] = (uint8_t)((mixed >> 8) & 0xff);
    }
    sound_play_async(nes_sound_buffer, samples * 4);
}

void InfoNES_MessageBox(char *pszMsg, ...){}