#ifndef WEATHER_MANAGER_H
#define WEATHER_MANAGER_H

#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include <time.h>
#include "Config.h"

// ================== 天气数据结构 ==================
struct WeatherInfo {
    String city;
    String weatherText;
    float temperature;
    int humidity;
    int aqi;
    String aqiText;
    String windDirection;
    int windLevel;
    float latitude;
    float longitude;
};

// ================== WeatherManager 类 ==================
class WeatherManager {
public:
    bool begin();
    bool update();
    WeatherInfo getInfo();

private:
    bool updateLocation();
    bool updateWeather();
    String translateWeather(String weather);
    String translateCity(String city);
    String translateWindDir(String dir);
    String getAQIText(int aqi);

    WeatherInfo info;
};

// ================== 全局实例 ==================
extern WeatherManager weather;

// ================== 同步到 DataModel ==================
void syncWeatherToDataModel();

// ================== WiFi / NTP 工具函数 ==================
bool connectWiFi();
void updateTime();
void checkWiFiReconnect();

#endif
