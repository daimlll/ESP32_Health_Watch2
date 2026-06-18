#include "StepUI.h"

#include "Config.h"
#include "DataModel.h"
#include "DrawUtils.h"

//======================================================
// 圆角边框进度条
//======================================================

static void drawStepBorder()
{
    int radius = 14;

    uint16_t bgColor =
    tft.color565(40,40,40);

    uint16_t fgColor =
    tft.color565(80,255,150);

    tft.drawRoundRect(
        4,
        4,
        232,
        232,
        radius,
        bgColor
    );

    float ratio = (stepTarget > 0) ? (float)stepCount / (float)stepTarget : 0.0f;

    if(ratio > 1.0f)
        ratio = 1.0f;

    int perimeter =
    (232 + 232) * 2;

    int progress =
    perimeter * ratio;

    int count = 0;

    // 上边

    for(int x=4;x<236;x++)
    {
        if(count>=progress)
            return;

        tft.drawPixel(
            x,
            4,
            fgColor
        );

        count++;
    }

    // 右边

    for(int y=4;y<236;y++)
    {
        if(count>=progress)
            return;

        tft.drawPixel(
            236,
            y,
            fgColor
        );

        count++;
    }

    // 下边

    for(int x=236;x>4;x--)
    {
        if(count>=progress)
            return;

        tft.drawPixel(
            x,
            236,
            fgColor
        );

        count++;
    }

    // 左边

    for(int y=236;y>4;y--)
    {
        if(count>=progress)
            return;

        tft.drawPixel(
            4,
            y,
            fgColor
        );

        count++;
    }
}

//======================================================
// 计步界面
//======================================================

void drawStepUI()
{
    tft.fillScreen(
        ST77XX_BLACK
    );

    drawStepBorder();

    // 标题

    u8g2.setFont(
        u8g2_font_wqy16_t_gb2312
    );

    u8g2.setCursor(
        88,
        35
    );

    u8g2.print("今日步数");

    // 步数

    u8g2.setFont(
        u8g2_font_logisoso46_tn
    );

    String stepTxt =
    String(stepCount);

    int x =
    (240 -
    u8g2.getUTF8Width(
    stepTxt.c_str())) / 2;

    u8g2.setCursor(
        x,
        110
    );

    u8g2.print(stepTxt);

    // 目标

    u8g2.setFont(
        u8g2_font_wqy12_t_gb2312
    );

    u8g2.setCursor(
        70,
        135
    );

    u8g2.print("目标");

    u8g2.setCursor(
        120,
        135
    );

    u8g2.print(stepTarget);

    // 卡路里

    drawCard(
        20,
        165,
        200,
        55
    );

    u8g2.setFont(
        u8g2_font_wqy16_t_gb2312
    );

    u8g2.setCursor(
        35,
        190
    );

    u8g2.print("消耗热量");

    u8g2.setCursor(
        150,
        190
    );

    u8g2.print(calories);

    u8g2.setCursor(
        190,
        190
    );

    u8g2.print("kcal");
}

//======================================================
// 增量刷新步数/进度/卡路里
//======================================================

void updateStepUI()
{
    static int lastCount = -1;
    static int lastCals  = -1;
    static float lastRatio = -1;

    if (stepCount == lastCount && calories == lastCals) return;

    float ratio = (stepTarget > 0) ? (float)stepCount / (float)stepTarget : 0.0f;
    if (ratio > 1.0f) ratio = 1.0f;

    // 步数
    if (stepCount != lastCount) {
        tft.fillRect(0, 55, 240, 65, ST77XX_BLACK);
        u8g2.setFont(u8g2_font_logisoso46_tn);
        String stepTxt = String(stepCount);
        int x = (240 - u8g2.getUTF8Width(stepTxt.c_str())) / 2;
        u8g2.setCursor(x, 110);
        u8g2.print(stepTxt);
        lastCount = stepCount;
    }

    // 进度边框
    if (abs(ratio - lastRatio) > 0.005f) {
        uint16_t bgColor = tft.color565(40, 40, 40);
        uint16_t fgColor = tft.color565(80, 255, 150);
        int radius = 14;
        tft.drawRoundRect(4, 4, 232, 232, radius, bgColor);

        int perimeter = (232 + 232) * 2;
        int progress = perimeter * ratio;
        int count = 0;
        for (int x = 4; x < 236 && count < progress; x++, count++)   tft.drawPixel(x, 4, fgColor);
        for (int y = 4; y < 236 && count < progress; y++, count++)   tft.drawPixel(236, y, fgColor);
        for (int x = 236; x > 4 && count < progress; x--, count++)   tft.drawPixel(x, 236, fgColor);
        for (int y = 236; y > 4 && count < progress; y--, count++)   tft.drawPixel(4, y, fgColor);
        lastRatio = ratio;
    }

    // 卡路里
    if (calories != lastCals) {
        tft.fillRect(140, 172, 80, 24, ST77XX_BLACK);
        u8g2.setFont(u8g2_font_wqy16_t_gb2312);
        u8g2.setCursor(150, 190);
        u8g2.print(calories);
        u8g2.setCursor(190, 190);
        u8g2.print("kcal");
        lastCals = calories;
    }
}