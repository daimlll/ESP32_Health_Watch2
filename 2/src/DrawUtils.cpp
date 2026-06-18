#include "DrawUtils.h"

#define COLOR_CLOUD      tft.color565(220,220,220)
#define COLOR_RAIN       tft.color565(100,180,220)
#define COLOR_SUN        tft.color565(255,220,0)
#define COLOR_LIGHTNING  tft.color565(255,220,0)

//======================================================
// 卡片
//======================================================

void drawCard(
    int x,
    int y,
    int w,
    int h
)
{
    uint16_t shadow =
    tft.color565(
        10,
        10,
        10
    );

    tft.drawRoundRect(
        x-2,
        y-2,
        w+4,
        h+4,
        18,
        shadow
    );

    tft.fillRoundRect(
        x,
        y,
        w,
        h,
        16,
        tft.color565(
            8,
            8,
            8
        )
    );

    tft.drawFastHLine(
        x+10,
        y+2,
        w-20,
        tft.color565(
            80,
            95,
            120
        )
    );

    tft.drawFastHLine(
        x+10,
        y+h-2,
        w-20,
        tft.color565(
            6,
            8,
            12
        )
    );

    tft.drawRoundRect(
        x,
        y,
        w,
        h,
        16,
        tft.color565(
            60,
            60,
            60
        )
    );
}

//======================================================
// 心形
//======================================================

void drawHeart(
    int cx,
    int cy,
    int size,
    uint16_t color
)
{
    int r = size / 2;

    tft.fillCircle(
        cx-r/2,
        cy-r/2,
        r,
        color
    );

    tft.fillCircle(
        cx+r/2,
        cy-r/2,
        r,
        color
    );

    tft.fillTriangle(
        cx-r-r/2,
        cy-r/2,
        cx+r+r/2,
        cy-r/2,
        cx,
        cy+r+r/2,
        color
    );
}

//======================================================
// 太阳
//======================================================

void drawSun(
    int cx,
    int cy,
    int r
)
{
    for(int i=0;i<8;i++)
    {
        float angle =
        i * 45 *
        PI / 180.0;

        int x1 =
        cx +
        cos(angle) *
        (r+6);

        int y1 =
        cy +
        sin(angle) *
        (r+6);

        int x2 =
        cx +
        cos(angle) *
        (r+14);

        int y2 =
        cy +
        sin(angle) *
        (r+14);

        tft.drawLine(
            x1,
            y1,
            x2,
            y2,
            COLOR_SUN
        );
    }

    tft.fillCircle(
        cx,
        cy,
        r,
        COLOR_SUN
    );
}

//======================================================
// 云
//======================================================

void drawCloud(
    int x,
    int y,
    int size,
    uint16_t color
)
{
    tft.fillCircle(
        x-size,
        y,
        size,
        color
    );

    tft.fillCircle(
        x,
        y-size/2,
        size+3,
        color
    );

    tft.fillCircle(
        x+size,
        y,
        size,
        color
    );

    tft.fillRoundRect(
        x-size-5,
        y,
        size*2+10,
        size,
        size/2,
        color
    );
}

//======================================================
// 雨滴
//======================================================

void drawRainDrop(
    int x,
    int y
)
{
    tft.fillTriangle(
        x-3,
        y,
        x+3,
        y,
        x,
        y+10,
        COLOR_RAIN
    );
}

//======================================================
// 雪花
//======================================================

void drawSnow(
    int x,
    int y
)
{
    tft.drawLine(
        x-5,
        y,
        x+5,
        y,
        COLOR_CLOUD
    );

    tft.drawLine(
        x,
        y-5,
        x,
        y+5,
        COLOR_CLOUD
    );

    tft.drawLine(
        x-4,
        y-4,
        x+4,
        y+4,
        COLOR_CLOUD
    );

    tft.drawLine(
        x+4,
        y-4,
        x-4,
        y+4,
        COLOR_CLOUD
    );
}

//======================================================
// 闪电
//======================================================

void drawLightning(
    int x,
    int y
)
{
    int x1=x;
    int y1=y;

    int x2=x+10;
    int y2=y+12;

    int x3=x+4;
    int y3=y+12;

    int x4=x+14;
    int y4=y+30;

    for(int i=-1;i<=1;i++)
    {
        tft.drawLine(
            x1+i,y1,
            x2+i,y2,
            COLOR_LIGHTNING
        );

        tft.drawLine(
            x2+i,y2,
            x3+i,y3,
            COLOR_LIGHTNING
        );

        tft.drawLine(
            x3+i,y3,
            x4+i,y4,
            COLOR_LIGHTNING
        );
    }
}

//======================================================
// 天气图标
//======================================================

void drawWeatherBigIcon(
    String type
)
{
    int cx = 55;
    int cy = 120;

    if(type=="晴")
    {
        drawSun(
            cx,
            cy,
            30
        );
    }

    else if(type=="多云")
    {
        drawCloud(
            cx,
            cy+6,
            26,
            COLOR_CLOUD
        );
    }

    else if(type=="阴")
    {
        drawCloud(
            cx,
            cy+8,
            28,
            COLOR_CLOUD
        );
    }

    else if(
        type=="小雨" ||
        type=="中雨" ||
        type=="大雨"
    )
    {
        drawCloud(
            cx,
            cy,
            26,
            COLOR_CLOUD
        );

        int count=2;

        if(type=="中雨")
            count=3;

        if(type=="大雨")
            count=4;

        for(int i=0;i<count;i++)
        {
            drawRainDrop(
                cx-20+i*13,
                cy+30
            );
        }
    }

    else if(
        type=="小雪" ||
        type=="中雪" ||
        type=="大雪"
    )
    {
        drawCloud(
            cx,
            cy,
            26,
            COLOR_CLOUD
        );

        int count=2;

        if(type=="中雪")
            count=3;

        if(type=="大雪")
            count=4;

        for(int i=0;i<count;i++)
        {
            drawSnow(
                cx-20+i*13,
                cy+34
            );
        }
    }

    else if(type=="雷暴")
    {
        drawCloud(
            cx,
            cy,
            26,
            COLOR_CLOUD
        );

        drawLightning(
            cx-4,
            cy+18
        );
    }

    else if(type=="雾")
    {
        for(int i=0;i<4;i++)
        {
            tft.drawFastHLine(
                75,
                cy-10+i*8,
                90,
                0xCE79
            );
        }
    }

    else if(type=="霾")
    {
        tft.drawCircle(
            cx-12,
            cy,
            10,
            0xCE79
        );

        tft.drawCircle(
            cx+12,
            cy,
            10,
            0xCE79
        );
    }
}

void drawProgressRing(
    int cx,
    int cy,
    int radius,
    float progress
)
{
    uint16_t bg =
    tft.color565(
        40,
        40,
        40
    );

    uint16_t fg =
    tft.color565(
        80,
        255,
        150
    );

    for(int a=0;a<360;a+=2)
    {
        float rad =
        a*PI/180.0;

        int x =
        cx +
        cos(rad)*radius;

        int y =
        cy +
        sin(rad)*radius;

        tft.drawPixel(
            x,
            y,
            bg
        );
    }

    int endAngle =
    progress*360;

    for(int a=0;a<endAngle;a+=2)
    {
        float rad =
        a*PI/180.0;

        int x =
        cx +
        cos(rad)*radius;

        int y =
        cy +
        sin(rad)*radius;

        tft.drawPixel(
            x,
            y,
            fg
        );

        tft.drawPixel(
            x+1,
            y,
            fg
        );
    }
}