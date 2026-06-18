#include <Wire.h>
#include "Config.h"
#include "DataModel.h"
#include "DrawUtils.h"
#include "HomeUI.h"
#include "WeatherUI.h"
#include "StepUI.h"
#include "HeartUI.h"
#include "weather_manager.h"
#include "health_monitor.h"
#include "pedometer.h"
#include "ai_assistant.h"

// ================== TFT 实例 ==================
Adafruit_ST7789 tft =
    Adafruit_ST7789(TFT_CS, TFT_DC, TFT_MOSI, TFT_SCLK, TFT_RST);

U8G2_FOR_ADAFRUIT_GFX u8g2;

// ================== 页面枚举 ==================
enum UIPage {
    PAGE_HOME = 0,
    PAGE_WEATHER,
    PAGE_STEP,
    PAGE_HEART
};

UIPage currentPage = PAGE_HOME;

// ================== 按键消抖 ==================
unsigned long lastFuncPress   = 0;
unsigned long lastSwitchPress = 0;

// ================== 显示当前页面 ==================
void showCurrentPage() {
    switch (currentPage) {
        case PAGE_HOME:    drawHomeUI();    break;
        case PAGE_WEATHER: drawWeatherUI(); break;
        case PAGE_STEP:    drawStepUI();    break;
        case PAGE_HEART:   drawHeartUI();   break;
    }
}

// ================== 功能键 GPIO4 ==================
void handleFuncButton() {
    if (digitalRead(BTN_FUNC) == LOW && millis() - lastFuncPress > DEBOUNCE_DELAY) {
        lastFuncPress = millis();

        switch (currentPage) {
            case PAGE_WEATHER:
                if (WiFi.status() == WL_CONNECTED && weather.update()) {
                    syncWeatherToDataModel();
                }
                drawWeatherUI();
                break;

            case PAGE_STEP:
                stepTarget += 1000;
                if (stepTarget > 20000) stepTarget = 0;
                drawStepUI();
                break;

            case PAGE_HEART:
                if (!isMeasuring) {
                    performHealthMeasurement();
                }
                break;

            default: break;
        }
    }
}

// ================== 切换键 GPIO5 ==================
void handleSwitchButton() {
    if (digitalRead(BTN_SWITCH) == LOW && millis() - lastSwitchPress > DEBOUNCE_DELAY) {
        lastSwitchPress = millis();

        isMeasuring = false;
        currentPage = (UIPage)(currentPage + 1);
        if (currentPage > PAGE_HEART) currentPage = PAGE_HOME;

        showCurrentPage();
    }
}

// ================== SETUP ==================
void setup() {
    Serial.begin(115200);
    delay(1000);

    // 屏幕初始化
    pinMode(TFT_BL, OUTPUT);
    digitalWrite(TFT_BL, HIGH);
    SPI.begin(TFT_SCLK, -1, TFT_MOSI, TFT_CS);
    tft.init(TFT_WIDTH, TFT_HEIGHT);
    tft.setRotation(2);

    u8g2.begin(tft);
    u8g2.setFontMode(1);
    u8g2.setForegroundColor(ST77XX_WHITE);
    u8g2.setBackgroundColor(0x0000);
    u8g2.setFont(u8g2_font_wqy16_t_gb2312);

    tft.fillScreen(ST77XX_BLACK);
    u8g2.setCursor(50, 100);
    u8g2.print("系统启动中...");

    // I2C 初始化
    Wire.begin(I2C_SDA, I2C_SCL);
    Wire.setClock(400000);
    delay(100);

    // MPU6050 初始化
    initPedometer();

    // MAX30102 初始化
    if (!initSensor()) {
        while (1);
    }

    // 按键初始化
    pinMode(BTN_FUNC,   INPUT_PULLUP);
    pinMode(BTN_SWITCH, INPUT_PULLUP);

    // WiFi 连接
    connectWiFi();

    // 初始化天气（WiFi定位 + WeatherAPI）
    if (weather.begin()) {
        syncWeatherToDataModel();
    }

    // 显示首页
    showCurrentPage();
}

// ================== LOOP ==================
void loop() {
    handleFuncButton();
    handleSwitchButton();

    // 始终更新计步
    updateStepCounter();

    // 各页面动态更新
    switch (currentPage) {
        case PAGE_HOME:
            updateHomeUI();
            break;

        case PAGE_WEATHER: {
            static unsigned long lastTimeUpdate = 0;
            if (millis() - lastTimeUpdate > 1000) {
                updateTime();
                updateWeatherUI();
                lastTimeUpdate = millis();
            }
            break;
        }

        case PAGE_STEP: {
            static unsigned long lastStepUpdate = 0;
            if (millis() - lastStepUpdate > 250) {
                updateStepUI();
                lastStepUpdate = millis();
            }
            break;
        }

        case PAGE_HEART:
            // 新布局为静态显示，无需动态刷新
            break;

        default: break;
    }

    // 软件时钟（每秒递增，NTP 每分钟校准一次）
    static unsigned long lastClockTick = 0;
    if (millis() - lastClockTick > 1000) {
        lastClockTick = millis();
        currentSecond++;
        if (currentSecond >= 60) { currentSecond = 0; currentMinute++; }
        if (currentMinute >= 60) { currentMinute = 0; currentHour++; }
        if (currentHour >= 24)   { currentHour = 0; }
    }

    // WiFi 重连
    checkWiFiReconnect();

    // NTP 时间校准（每分钟）
    static unsigned long lastTimeSync = 0;
    if (millis() - lastTimeSync > 60000) {
        updateTime();
        lastTimeSync = millis();
    }

    // 天气刷新（每小时）
    static unsigned long lastWeatherRefresh = 0;
    if (WiFi.status() == WL_CONNECTED &&
        (millis() - lastWeatherRefresh > 1800000 || lastWeatherRefresh == 0)) {
        if (lastWeatherRefresh != 0) {
            if (weather.update()) {
                syncWeatherToDataModel();
            }
        }
        lastWeatherRefresh = millis();
    }

    delay(10);
}
