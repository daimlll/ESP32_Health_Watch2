#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>
#include <SPI.h>
#include <math.h>

#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <U8g2_for_Adafruit_GFX.h>

// ================== 硬件引脚 ==================
#define TFT_CS      10
#define TFT_DC      14
#define TFT_RST     8
#define TFT_MOSI    11
#define TFT_SCLK    13
#define TFT_BL      21

#define BTN_FUNC    4
#define BTN_SWITCH  5

#define I2C_SDA     18
#define I2C_SCL     17

#define TFT_WIDTH   240
#define TFT_HEIGHT  240

// ================== 健康监测常量 ==================
#define BUFFER_SIZE    400
#define SMOOTH_WINDOW  10

// ================== 计步常量 ==================
#define STEP_DELAY       250UL
#define FILTER_ALPHA     0.5f

// ================== 按键消抖 ==================
#define DEBOUNCE_DELAY   250UL

// ================== WiFi / NTP / API 配置 ==================
extern const char* ssid;
extern const char* password;
extern const char* apiKey;
extern const char* model;
extern const char* apiUrl;
extern const char* ntpServer;
extern const long  gmtOffset_sec;
extern const int   daylightOffset_sec;

// ================== 显示硬件对象 ==================
extern Adafruit_ST7789 tft;
extern U8G2_FOR_ADAFRUIT_GFX u8g2;

// ================== 界面状态枚举 ==================
enum DisplayMode {
  MODE_HEALTH,
  MODE_WEATHER,
  MODE_STEP
};

#endif
