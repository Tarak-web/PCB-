#ifndef _BOARD_CONFIG_H_
#define _BOARD_CONFIG_H_

#include <driver/gpio.h>

// ========== 音频配置 ==========
#define AUDIO_INPUT_SAMPLE_RATE  16000
#define AUDIO_OUTPUT_SAMPLE_RATE 16000

// I2S 引脚
#define AUDIO_I2S_GPIO_MCLK GPIO_NUM_45
#define AUDIO_I2S_GPIO_BCLK GPIO_NUM_39
#define AUDIO_I2S_GPIO_WS   GPIO_NUM_41  // LRCK
#define AUDIO_I2S_GPIO_DOUT GPIO_NUM_42  // ESP->Codec
#define AUDIO_I2S_GPIO_DIN  GPIO_NUM_40  // Codec->ESP

// ES8311 Codec I2C
#define AUDIO_CODEC_I2C_SDA_PIN GPIO_NUM_4
#define AUDIO_CODEC_I2C_SCL_PIN GPIO_NUM_5
#define AUDIO_CODEC_ES8311_ADDR 0x18  // 7-bit地址

// 功放控制 (与LCD背光共用 GPIO46)
// 由于硬件上 PA_CTRL 与 LCD_BLK 连接在一起，为了避免 AudioCodec 和 Backlight 同时控制同一个引脚产生冲突，
// 这里将 PA_PIN 设置为 NC，功放的使能将完全跟随屏幕背光状态。
// 屏幕亮 -> 功放开；屏幕灭 -> 功放关。
#define AUDIO_CODEC_PA_PIN GPIO_NUM_NC

// ========== 显示屏配置 (ST7789) ==========
#define DISPLAY_SPI_SCK_PIN  GPIO_NUM_21
#define DISPLAY_SPI_MOSI_PIN GPIO_NUM_47
#define DISPLAY_SPI_CS_PIN   GPIO_NUM_44
#define DISPLAY_DC_PIN       GPIO_NUM_43
#define DISPLAY_RST_PIN      GPIO_NUM_NC  // 未连接

#define DISPLAY_WIDTH   240
#define DISPLAY_HEIGHT  240
#define DISPLAY_MIRROR_X false
#define DISPLAY_MIRROR_Y false
#define DISPLAY_SWAP_XY false

#define DISPLAY_OFFSET_X 0
#define DISPLAY_OFFSET_Y 0

#define DISPLAY_BACKLIGHT_PIN GPIO_NUM_46
#define DISPLAY_BACKLIGHT_OUTPUT_INVERT false

// ========== 摄像头配置 (OV2640 DVP) ==========
#define CAMERA_XCLK_PIN  GPIO_NUM_15
#define CAMERA_PCLK_PIN  GPIO_NUM_13
#define CAMERA_VSYNC_PIN GPIO_NUM_6
#define CAMERA_HREF_PIN  GPIO_NUM_7

#define CAMERA_D0_PIN GPIO_NUM_11
#define CAMERA_D1_PIN GPIO_NUM_9
#define CAMERA_D2_PIN GPIO_NUM_8
#define CAMERA_D3_PIN GPIO_NUM_10
#define CAMERA_D4_PIN GPIO_NUM_12
#define CAMERA_D5_PIN GPIO_NUM_18
#define CAMERA_D6_PIN GPIO_NUM_17
#define CAMERA_D7_PIN GPIO_NUM_16

// ========== IMU 配置 (BMI270) ==========
#define IMU_I2C_SDA_PIN GPIO_NUM_4
#define IMU_I2C_SCL_PIN GPIO_NUM_5
// GPIO14 is also used for Battery ADC. 
// R24 is OPEN (disconnected) on the PCB, so IMU INT is not connected to GPIO14.
// Disabling IMU INT to avoid conflict and reflect hardware state.
#define IMU_INT_PIN     GPIO_NUM_NC 
#define BMI270_I2C_ADDR 0x68

// ========== 电池电量检测 ==========
#define BATTERY_ADC_CHANNEL ADC_CHANNEL_3  // GPIO14
#define BATTERY_ADC_ATTEN   ADC_ATTEN_DB_12
#define BATTERY_VOLTAGE_DIVIDER 2.0  // 100k/100k分压

// ========== 按钮配置 ==========
#define BOOT_BUTTON_GPIO GPIO_NUM_0 

// ========== 触摸按键配置 ==========
#define TOUCH_BUTTON_1_GPIO GPIO_NUM_1
#define TOUCH_BUTTON_2_GPIO GPIO_NUM_2
#define TOUCH_BUTTON_3_GPIO GPIO_NUM_3

#endif // _BOARD_CONFIG_H_
