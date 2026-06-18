#include "WeatherUI.h"
#include "Config.h"
#include "DataModel.h"
#include "DrawUtils.h"

// 动态刷新时间
static String lastWeatherTime = "";

String getWeatherTime()
{
    char buf[8];
    sprintf(buf, "%02d:%02d", currentHour, currentMinute);
    return String(buf);
}

//======================================================
// 天气主界面
//======================================================
void drawWeatherUI()
{
    tft.fillScreen(ST77XX_BLACK);

    String type = weatherTypes[currentIndex];

    //==================================================
    // 时间显示（动态刷新）
    //==================================================
    String timeStr = getWeatherTime();
    u8g2.setFont(u8g2_font_logisoso32_tn); // 时钟字体
    int16_t timeX = (240 - u8g2.getUTF8Width(timeStr.c_str())) / 2;
    u8g2.setCursor(timeX, 50);
    u8g2.print(timeStr);
    lastWeatherTime = timeStr;

    //==================================================
    // 城市名称
    //==================================================
    u8g2.setFont(u8g2_font_wqy12_t_gb2312);
    int16_t cityX = (240 - u8g2.getUTF8Width(locationText.c_str())) / 2;
    u8g2.setCursor(cityX, 75);
    u8g2.print(locationText);

    //==================================================
    // 天气图标
    //==================================================
    drawWeatherBigIcon(type); // 可以在 drawWeatherBigIcon 内调小太阳/云图尺寸

    //==================================================
    // 温度显示
    //==================================================
    u8g2.setFont(u8g2_font_logisoso32_tn);
    u8g2.setCursor(170, 120);
    u8g2.print(temperature);

    // 摄氏度圆点
    tft.fillCircle(224, 95, 2, ST77XX_WHITE);
    u8g2.setFont(u8g2_font_helvB12_tf);
    u8g2.setCursor(228, 110);
    u8g2.print("C");

    //==================================================
    // 天气类型文字放在温度下方
    //==================================================
    u8g2.setFont(u8g2_font_wqy16_t_gb2312);
    u8g2.setCursor(170, 155); // 放在温度下方
    u8g2.print(weatherCondition);

    //==================================================
    // 底部三卡片调大
    //==================================================
    drawCard(10, 185, 68, 50);
    drawCard(86, 185, 68, 50);
    drawCard(162, 185, 68, 50);

    //==================================================
    // 湿度（标签在上，值在下）
    //==================================================
    u8g2.setFont(u8g2_font_wqy12_t_gb2312);
    u8g2.setCursor(24, 200);
    u8g2.print("湿度");
    tft.fillCircle(26, 218, 5, ST77XX_CYAN);
    u8g2.setCursor(36, 224);
    u8g2.print(String(humidity) + "%");

    //==================================================
    // 风向（标签在上，值在下）
    //==================================================
    u8g2.setCursor(100, 200);
    u8g2.print(windDirection);
    tft.drawLine(104, 228, 104, 212, ST77XX_WHITE);
    tft.fillTriangle(100, 212, 104, 204, 108, 212, ST77XX_WHITE);
    u8g2.setCursor(110, 224);
    u8g2.print(String(windLevel) + "级");

    //==================================================
    // 空气质量（标签在上，值在下）
    //==================================================
    u8g2.setCursor(175, 200);
    u8g2.print("空气质量");
    uint16_t airColor = ST77XX_GREEN;
    if (airText == "良")          airColor = tft.color565(255, 220, 0);
    else if (airText == "轻度污染") airColor = tft.color565(255, 160, 0);
    else if (airText.indexOf("污染") >= 0) airColor = ST77XX_RED;
    tft.fillCircle(178, 218, 5, airColor);
    u8g2.setFont(u8g2_font_wqy12_t_gb2312);
    u8g2.setCursor(186, 224);
    u8g2.print(airText);
}

//======================================================
// 动态刷新时间
//======================================================
void updateWeatherUI()
{
    String timeStr = getWeatherTime();
    if(timeStr != lastWeatherTime)
    {
        // 清除原时间区域
        tft.fillRect(0, 0, 240, 55, ST77XX_BLACK);
        u8g2.setFont(u8g2_font_logisoso32_tn);
        int16_t timeX = (240 - u8g2.getUTF8Width(timeStr.c_str())) / 2;
        u8g2.setCursor(timeX, 50);
        u8g2.print(timeStr);
        lastWeatherTime = timeStr;
    }
}