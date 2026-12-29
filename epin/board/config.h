#pragma once
#include <driver/gpio.h>

// Seeed Studio XIAO ESP32-S3. Mic dan speaker berbagi BCLK/WS, sample rate harus sama
#define AUDIO_INPUT_SAMPLE_RATE  24000
#define AUDIO_OUTPUT_SAMPLE_RATE 24000
#define AUDIO_I2S_GPIO_BCLK GPIO_NUM_7    // D8: BCLK amp + SCK mic
#define AUDIO_I2S_GPIO_WS   GPIO_NUM_4    // D3: LRC amp + WS mic
#define AUDIO_I2S_GPIO_DIN  GPIO_NUM_1    // D0: SD mic
#define AUDIO_I2S_GPIO_DOUT GPIO_NUM_2    // D1: DIN amp

#define BOOT_BUTTON_GPIO   GPIO_NUM_44    // D7: tombol 1 (menu)
#define TOUCH_BUTTON_GPIO  GPIO_NUM_9     // D10: tombol 2 (bicara)
#define ASR_BUTTON_GPIO    GPIO_NUM_NC
#define BUILTIN_LED_GPIO   GPIO_NUM_21    // LED bawaan XIAO

// LCD GC9A01: BLK disambung ke 3V3
#define LCD_SCLK GPIO_NUM_6     // D5
#define LCD_MOSI GPIO_NUM_8     // D9
#define LCD_RST  GPIO_NUM_3     // D2
#define LCD_DC   GPIO_NUM_5     // D4
#define LCD_CS   GPIO_NUM_43    // D6
#define DISPLAY_WIDTH  240
#define DISPLAY_HEIGHT 240
