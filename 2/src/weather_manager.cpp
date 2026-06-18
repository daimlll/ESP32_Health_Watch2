#include "weather_manager.h"
#include "DataModel.h"

// ================== API 密钥 & WiFi 凭据 ==================
#define WEATHER_API_KEY "c49529ea4ef947f89bf93803261006"

const char* ssid        = "Cmmm";
const char* password    = "12345678";
const char* ntpServer   = "pool.ntp.org";
const long  gmtOffset_sec     = 8 * 3600;
const int   daylightOffset_sec = 0;

// ================== 全局实例 ==================
WeatherManager weather;

// ================== WeatherManager 实现 ==================

bool WeatherManager::begin() {
    return update();
}

bool WeatherManager::update() {
    if (!updateLocation()) return false;
    if (!updateWeather()) return false;
    return true;
}

// ---- WiFi 定位 (ipinfo.io) ----
bool WeatherManager::updateLocation() {
    WiFiClientSecure client;
    client.setInsecure();
    HTTPClient http;

    if (!http.begin(client, "https://ipinfo.io/json")) return false;

    int code = http.GET();
    if (code != HTTP_CODE_OK) { http.end(); return false; }

    String payload = http.getString();
    JsonDocument doc;
    if (deserializeJson(doc, payload)) { http.end(); return false; }

    String city = doc["city"].as<String>();
    info.city = translateCity(city);

    String loc = doc["loc"].as<String>();
    int comma = loc.indexOf(',');
    if (comma > 0) {
        info.latitude  = loc.substring(0, comma).toFloat();
        info.longitude = loc.substring(comma + 1).toFloat();
    }

    http.end();
    Serial.printf("定位: %s (%.4f, %.4f)\n", info.city.c_str(), info.latitude, info.longitude);
    return true;
}

// ---- 天气 API (weatherapi.com) ----
bool WeatherManager::updateWeather() {
    WiFiClientSecure client;
    client.setInsecure();
    HTTPClient http;

    String url = "https://api.weatherapi.com/v1/current.json?key="
                 + String(WEATHER_API_KEY)
                 + "&q=" + String(info.latitude, 6) + "," + String(info.longitude, 6)
                 + "&aqi=yes&lang=zh";

    if (!http.begin(client, url)) return false;

    int code = http.GET();
    if (code != HTTP_CODE_OK) { http.end(); return false; }

    String payload = http.getString();
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, payload);
    if (err) {
        Serial.println(err.c_str());
        http.end();
        return false;
    }

    JsonObject current = doc["current"];

    // 温度
    if (!current["temp_c"].isNull())
        info.temperature = current["temp_c"].as<float>();
    else
        info.temperature = -99;

    // 湿度
    info.humidity = current["humidity"].as<int>();

    // 天气状况
    String weatherText = current["condition"]["text"].as<String>();
    info.weatherText = translateWeather(weatherText);

    // 风向 / 风速
    String windDir = current["wind_dir"].as<String>();
    info.windDirection = translateWindDir(windDir);
    float windKph = current["wind_kph"].as<float>();
    info.windLevel = 0;
    if      (windKph <  1) info.windLevel = 0;
    else if (windKph <  6) info.windLevel = 1;
    else if (windKph < 12) info.windLevel = 2;
    else if (windKph < 20) info.windLevel = 3;
    else if (windKph < 29) info.windLevel = 4;
    else if (windKph < 39) info.windLevel = 5;
    else if (windKph < 50) info.windLevel = 6;
    else if (windKph < 62) info.windLevel = 7;
    else if (windKph < 75) info.windLevel = 8;
    else if (windKph < 89) info.windLevel = 9;
    else if (windKph < 103) info.windLevel = 10;
    else if (windKph < 118) info.windLevel = 11;
    else                    info.windLevel = 12;

    // 空气质量 — 中国 AQI (HJ 633-2012) 综合6项污染物
    float pm25  = current["air_quality"]["pm2_5"].as<float>();
    float pm10  = current["air_quality"]["pm10"].as<float>();
    float so2   = current["air_quality"]["so2"].as<float>();
    float no2   = current["air_quality"]["no2"].as<float>();
    float co    = current["air_quality"]["co"].as<float>();
    float o3    = current["air_quality"]["o3"].as<float>();

    int chinaAqi = 0;

    // 分指数计算函数
    float bpPM25[] = {0, 35, 75, 115, 150, 250, 350, 500};
    float bpPM10[] = {0, 50, 150, 250, 350, 420, 500, 600};
    float bpSO2[]  = {0, 150, 500, 650, 800, 1600, 2100, 2620};
    float bpNO2[]  = {0, 100, 200, 700, 1200, 2340, 3090, 3840};
    float bpCO[]   = {0, 5, 10, 35, 60, 90, 120, 150};
    float bpO3[]   = {0, 160, 200, 300, 400, 800, 1000, 1200};
    int   ilo[]    = {0, 50, 100, 150, 200, 300, 400};
    int   ihi[]    = {50, 100, 150, 200, 300, 400, 500};

    struct Pollutant { float value; float* bp; };
    Pollutant polls[] = {
        {pm25, bpPM25}, {pm10, bpPM10}, {so2, bpSO2},
        {no2, bpNO2},   {co, bpCO},     {o3, bpO3}
    };

    for (int p = 0; p < 6; p++) {
        float c = polls[p].value;
        if (c <= 0) continue;
        float* bp = polls[p].bp;
        int iaqi = 0;
        for (int i = 0; i < 7; i++) {
            if (c <= bp[i+1]) {
                iaqi = (ihi[i] - ilo[i]) * (c - bp[i]) / (bp[i+1] - bp[i]) + ilo[i];
                if (iaqi > chinaAqi) chinaAqi = iaqi;
                break;
            }
        }
    }

    info.aqi     = chinaAqi;
    info.aqiText = getAQIText(chinaAqi);

    Serial.printf("天气: %s %.1f°C %d%% %s%d级 AQI:%s\n",
                  info.weatherText.c_str(), info.temperature, info.humidity,
                  info.windDirection.c_str(), info.windLevel, info.aqiText.c_str());

    http.end();
    return true;
}

WeatherInfo WeatherManager::getInfo() {
    return info;
}

// ---- 天气状况 → 中国标准中文名称 ----
String WeatherManager::translateWeather(String w) {
    // ===== 英文匹配（兼容非中文 API 响应） =====
    if (w == "Sunny" || w == "Clear")                     return "晴";
    if (w == "Partly cloudy" || w == "Partly Cloudy")     return "多云";
    if (w == "Cloudy" || w == "Overcast")                  return "阴";
    if (w == "Mist" || w == "Fog" || w == "Foggy")        return "雾";
    if (w == "Patchy rain nearby" || w == "Light rain" ||
        w == "Light drizzle" || w == "Patchy light rain")  return "小雨";
    if (w == "Moderate rain" || w == "Moderate rain at times") return "中雨";
    if (w == "Heavy rain" || w == "Heavy rain at times" ||
        w == "Torrential rain")                            return "大雨";
    if (w == "Thundery outbreaks in nearby" ||
        w == "Thunderstorm" || w == "Thunder")             return "雷暴";
    if (w == "Light snow" || w == "Patchy light snow")     return "小雪";
    if (w == "Moderate snow" || w == "Patchy moderate snow") return "中雪";
    if (w == "Heavy snow" || w == "Blizzard")              return "大雪";
    if (w == "Freezing rain" || w == "Ice pellets" ||
        w == "Freezing drizzle")                           return "冻雨";
    if (w == "Hail")                                       return "冰雹";
    if (w == "Sleet" || w == "Light sleet" ||
        w == "Moderate or heavy sleet")                    return "雨夹雪";

    // ===== 中文关键词匹配（lang=zh API 响应） =====
    // 雪（先匹配，防止被"雨"误匹配）
    if (w.indexOf("暴雪") >= 0) return "大雪";
    if (w.indexOf("大雪") >= 0) return "大雪";
    if (w.indexOf("中雪") >= 0) return "中雪";
    if (w.indexOf("小雪") >= 0) return "小雪";
    if (w.indexOf("雨夹雪") >= 0 || w.indexOf("雨雪") >= 0) return "雨夹雪";
    if (w.indexOf("冻雨") >= 0 || w.indexOf("冰粒") >= 0) return "冻雨";
    if (w.indexOf("冰雹") >= 0) return "冰雹";

    // 雷
    if (w.indexOf("雷") >= 0) return "雷暴";

    // 雨（由重到轻）
    if (w.indexOf("大暴雨") >= 0 || w.indexOf("特大暴雨") >= 0) return "暴雨";
    if (w.indexOf("暴雨") >= 0) return "暴雨";
    if (w.indexOf("大雨") >= 0) return "大雨";
    if (w.indexOf("中雨") >= 0) return "中雨";
    if (w.indexOf("小雨") >= 0 || w.indexOf("毛毛雨") >= 0) return "小雨";
    if (w.indexOf("阵雨") >= 0 || w.indexOf("雷阵雨") >= 0) return "阵雨";
    if (w.indexOf("雨") >= 0) return "小雨";  // 泛用"雨"

    // 霾 / 沙尘
    if (w.indexOf("霾") >= 0 || w.indexOf("浮尘") >= 0 ||
        w.indexOf("沙尘") >= 0 || w.indexOf("扬沙") >= 0 ||
        w.indexOf("沙尘暴") >= 0) return "霾";

    // 雾
    if (w.indexOf("雾") >= 0 || w.indexOf("薄雾") >= 0) return "雾";

    // 阴 / 多云
    if (w.indexOf("多云") >= 0) return "多云";
    if (w.indexOf("阴") >= 0) return "阴";

    // 晴
    if (w.indexOf("晴") >= 0) return "晴";

    return w;
}

// ---- 城市英文 → 中文 ----
String WeatherManager::translateCity(String city) {
    if (city == "Tianjin")   return "天津";
    if (city == "Beijing")   return "北京";
    if (city == "Shanghai")  return "上海";
    if (city == "Shenzhen")  return "深圳";
    if (city == "Guangzhou") return "广州";
    if (city == "Chengdu")   return "成都";
    if (city == "Wuhan")     return "武汉";
    if (city == "Nanjing")   return "南京";
    if (city == "Hangzhou")  return "杭州";
    if (city == "Xiamen")    return "厦门";
    if (city == "Qingdao")   return "青岛";
    if (city == "Dalian")    return "大连";
    if (city == "Suzhou")    return "苏州";
    if (city == "Changsha")  return "长沙";
    if (city == "Zhengzhou") return "郑州";
    if (city == "Kunming")   return "昆明";
    return city;
}

// ---- 风向英文 → 中文 ----
String WeatherManager::translateWindDir(String dir) {
    if (dir == "N")  return "北风";
    if (dir == "S")  return "南风";
    if (dir == "E")  return "东风";
    if (dir == "W")  return "西风";
    if (dir == "NE") return "东北风";
    if (dir == "NW") return "西北风";
    if (dir == "SE") return "东南风";
    if (dir == "SW") return "西南风";
    if (dir == "NNE") return "东北偏北";
    if (dir == "ENE") return "东北偏东";
    if (dir == "ESE") return "东南偏东";
    if (dir == "SSE") return "东南偏南";
    if (dir == "SSW") return "西南偏南";
    if (dir == "WSW") return "西南偏西";
    if (dir == "WNW") return "西北偏西";
    if (dir == "NNW") return "西北偏北";
    return dir;
}

// ---- 中国 AQI → 中文标签 ----
String WeatherManager::getAQIText(int aqi) {
    if (aqi <= 0)   return "--";
    if (aqi <= 50)  return "优";
    if (aqi <= 100) return "良";
    if (aqi <= 150) return "轻度污染";
    if (aqi <= 200) return "中度污染";
    if (aqi <= 300) return "重度污染";
    return "严重污染";
}

// ================== 同步到 DataModel ==================

static int mapWeatherToIndex(const String& w) {
    if (w.indexOf("晴") >= 0) return 0;
    if (w.indexOf("多云") >= 0) return 1;
    if (w.indexOf("阴") >= 0) return 2;
    if (w.indexOf("小雨") >= 0 || w.indexOf("毛毛雨") >= 0) return 3;
    if (w.indexOf("阵雨") >= 0) return 3;
    if (w.indexOf("冻雨") >= 0) return 3;
    if (w.indexOf("雨夹雪") >= 0) return 7;  // 小雪图标
    if (w.indexOf("中雨") >= 0) return 4;
    if (w.indexOf("大雨") >= 0) return 5;
    if (w.indexOf("暴雨") >= 0) return 5;    // 大雨图标
    if (w.indexOf("雷") >= 0) return 6;
    if (w.indexOf("冰雹") >= 0) return 6;    // 雷暴图标
    if (w.indexOf("小雪") >= 0) return 7;
    if (w.indexOf("中雪") >= 0) return 8;
    if (w.indexOf("大雪") >= 0 || w.indexOf("暴雪") >= 0) return 9;
    if (w.indexOf("雾") >= 0) return 10;
    if (w.indexOf("霾") >= 0 || w.indexOf("沙尘") >= 0 || w.indexOf("浮尘") >= 0) return 11;
    return 0;
}

void syncWeatherToDataModel() {
    WeatherInfo info = weather.getInfo();

    currentIndex  = mapWeatherToIndex(info.weatherText);
    weatherCondition = info.weatherText;
    temperature   = (int)round(info.temperature);
    humidity      = info.humidity;
    windDirection = info.windDirection;
    windLevel     = info.windLevel;
    airText       = info.aqiText;
    locationText  = info.city;
}

// ================== WiFi 连接 ==================
bool connectWiFi() {
    WiFi.begin(ssid, password);
    Serial.print("正在连接 WiFi");
    tft.fillScreen(ST77XX_BLACK);
    u8g2.setCursor(30, 100);
    u8g2.print("连接 WiFi...");

    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 40) {
        delay(500);
        Serial.print(".");
        attempts++;
    }

    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("\nWiFi 连接成功！");
        configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
        updateTime();
        return true;
    } else {
        Serial.println("\nWiFi 连接失败");
        return false;
    }
}

// ================== NTP 时间同步 ==================
void updateTime() {
    struct tm timeinfo;
    if (getLocalTime(&timeinfo)) {
        currentHour   = timeinfo.tm_hour;
        currentMinute = timeinfo.tm_min;
        currentSecond = timeinfo.tm_sec;

        char dateBuf[32];
        strftime(dateBuf, sizeof(dateBuf), "%Y年%m月%d日", &timeinfo);
        currentDate = String(dateBuf);
    }
}

// ================== WiFi 重连 ==================
void checkWiFiReconnect() {
    static unsigned long lastCheck = 0;
    if (millis() - lastCheck < 10000) return;
    lastCheck = millis();

    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("WiFi 断开，尝试重连...");
        WiFi.disconnect();
        delay(100);
        WiFi.begin(ssid, password);
    }
}
