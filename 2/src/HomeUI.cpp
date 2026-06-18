#include "HomeUI.h"
#include "Config.h"
#include "DataModel.h"
#include "DrawUtils.h"

static String lastTime = "";
static int lastBattery = -1;
static int lastStep = -1;

// 获取当前时间字符串 HH:MM:SS
String getTimeString()
{
    char buf[16];
    sprintf(buf, "%02d:%02d:%02d", currentHour, currentMinute, currentSecond);
    return String(buf);
}

// 绘制首页静态UI
void drawHomeUI()
{
    tft.fillScreen(ST77XX_BLACK);

    //------------------------------------------------
    // 顶部状态栏：电量
    //------------------------------------------------
    tft.drawRoundRect(175, 8, 28, 12, 3, ST77XX_WHITE);
    tft.fillRect(204, 11, 2, 6, ST77XX_WHITE);
    int w = map(batteryPercent, 0, 100, 0, 24);
    tft.fillRect(177, 10, w, 10, ST77XX_GREEN);

    u8g2.setFont(u8g2_font_6x12_tf);
    u8g2.setCursor(210, 18);
    u8g2.print(batteryPercent);
    u8g2.print("%");

    //------------------------------------------------
    // 时间居中显示（logisoso32_tn）
    //------------------------------------------------
    String timeStr = getTimeString();
    u8g2.setFont(u8g2_font_logisoso32_tn);
    int16_t x = (240 - u8g2.getUTF8Width(timeStr.c_str())) / 2;
    u8g2.setCursor(x, 70);
    u8g2.print(timeStr);

    //------------------------------------------------
    // 日期显示（下移）
    //------------------------------------------------
    u8g2.setFont(u8g2_font_wqy14_t_gb2312);
    int16_t dateX = (240 - u8g2.getUTF8Width(currentDate.c_str())) / 2;
    u8g2.setCursor(dateX, 115);
    u8g2.print(currentDate);

    //------------------------------------------------
    // 天气卡片（缩小版天气UI）
    //------------------------------------------------
    drawCard(10, 125, 220, 50);

    String wType = weatherTypes[currentIndex];
    int iconX = 30;
    int iconY = 148;

    if (wType == "晴") {
        drawSun(iconX, iconY, 7);
    } else if (wType == "多云") {
        drawCloud(iconX, iconY, 12, ST77XX_WHITE);
        drawSun(iconX - 10, iconY - 6, 5);
    } else if (wType == "阴") {
        drawCloud(iconX, iconY, 12, ST77XX_WHITE);
    } else if (wType == "小雨" || wType == "中雨" || wType == "大雨") {
        drawCloud(iconX, iconY - 4, 10, ST77XX_WHITE);
        int n = (wType == "小雨") ? 2 : (wType == "中雨") ? 3 : 4;
        for (int i = 0; i < n; i++)
            drawRainDrop(iconX - 12 + i * 10, iconY + 8);
    } else if (wType == "小雪" || wType == "中雪" || wType == "大雪") {
        drawCloud(iconX, iconY - 4, 10, ST77XX_WHITE);
        int n = (wType == "小雪") ? 2 : (wType == "中雪") ? 3 : 4;
        for (int i = 0; i < n; i++)
            drawSnow(iconX - 12 + i * 10, iconY + 10);
    } else if (wType == "雷暴") {
        drawCloud(iconX, iconY - 4, 10, ST77XX_WHITE);
        drawLightning(iconX - 2, iconY + 4);
    } else if (wType == "雾") {
        for (int i = 0; i < 3; i++)
            tft.drawFastHLine(iconX - 12, iconY - 4 + i * 6, 24, 0xCE79);
    } else if (wType == "霾") {
        tft.drawCircle(iconX - 7, iconY, 5, 0xCE79);
        tft.drawCircle(iconX + 7, iconY, 5, 0xCE79);
    } else {
        drawSun(iconX, iconY, 7);
    }

    // 温度数值（水平居中） + 天气类型（同行，温度左侧）
    u8g2.setFont(u8g2_font_logisoso20_tn);
    String tempStr = String(temperature);
    int tempW = u8g2.getUTF8Width(tempStr.c_str());

    // °C 宽度
    u8g2.setFont(u8g2_font_wqy12_t_gb2312);
    int degW = u8g2.getUTF8Width("°C");

    int totalW = tempW + 4 + degW;
    int tempX = (240 - totalW) / 2;  // 整体居中

    u8g2.setFont(u8g2_font_logisoso20_tn);
    u8g2.setCursor(tempX, 152);
    u8g2.print(tempStr);

    u8g2.setFont(u8g2_font_wqy12_t_gb2312);
    u8g2.setCursor(tempX + tempW + 4, 149);
    u8g2.print("°C");

    // 天气类型文字（同行，温度左侧）
    u8g2.setFont(u8g2_font_wqy14_t_gb2312);
    u8g2.setCursor(60, 158);
    u8g2.print(weatherCondition);

    //------------------------------------------------
    // 步数卡片（高度减小）
    //------------------------------------------------
    drawCard(10, 180, 105, 50);
    u8g2.setFont(u8g2_font_wqy12_t_gb2312);
    u8g2.setCursor(20, 198);
    u8g2.print("步数");

    u8g2.setFont(u8g2_font_logisoso20_tn);
    u8g2.setCursor(20, 223);
    u8g2.print(stepCount);

    //------------------------------------------------
    // 心率卡片（高度减小，数值右移）
    //------------------------------------------------
    drawCard(125, 180, 105, 50);
    drawHeart(145, 200, 10, ST77XX_RED);
    u8g2.setFont(u8g2_font_logisoso20_tn);
    u8g2.setCursor(165, 223);
    u8g2.print(heartRate);

    //------------------------------------------------
    // 保存当前值
    //------------------------------------------------
    lastTime = timeStr;
    lastBattery = batteryPercent;
    lastStep = stepCount;
}

// 动态刷新时间、电量、步数
void updateHomeUI()
{
    // 更新时间
    String timeStr = getTimeString();
    if(timeStr != lastTime)
    {
        // 清空大数字区域，顶部留白足够
        tft.fillRect(0, 20, 240, 60, ST77XX_BLACK);
        u8g2.setFont(u8g2_font_logisoso32_tn);
        int16_t x = (240 - u8g2.getUTF8Width(timeStr.c_str())) / 2;
        u8g2.setCursor(x, 70);
        u8g2.print(timeStr);
        lastTime = timeStr;
    }

    // 更新电量
    if(batteryPercent != lastBattery)
    {
        tft.fillRect(177, 10, 24, 10, ST77XX_BLACK);
        int w = map(batteryPercent, 0, 100, 0, 24);
        tft.fillRect(177, 10, w, 10, ST77XX_GREEN);
        tft.fillRect(210, 10, 30, 16, ST77XX_BLACK);
        u8g2.setFont(u8g2_font_6x12_tf);
        u8g2.setCursor(210, 18);
        u8g2.print(batteryPercent);
        u8g2.print("%");
        lastBattery = batteryPercent;
    }

    // 更新步数
    if(stepCount != lastStep)
    {
        tft.fillRect(18, 205, 95, 25, ST77XX_BLACK);
        u8g2.setFont(u8g2_font_logisoso20_tn);
        u8g2.setCursor(20, 223);
        u8g2.print(stepCount);
        lastStep = stepCount;
    }
}