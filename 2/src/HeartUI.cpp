#include "HeartUI.h"
#include "DrawUtils.h"
#include "DataModel.h"

//====================================================
// 爱心图形
//====================================================

static void drawHeartShape(int x, int y, int size, uint16_t color) {
    int r = size / 3;
    tft.fillCircle(x - r,     y - r / 2, r, color);
    tft.fillCircle(x + r,     y - r / 2, r, color);
    tft.fillTriangle(x - r * 2, y, x, y + size, x, y, color);
    tft.fillTriangle(x + r * 2, y, x, y + size, x, y, color);
}

//====================================================
// 文本换行绘制
//====================================================

static void drawWrappedText(String text, int x, int y, int maxW, int maxH, int lineH) {
    u8g2.setFont(u8g2_font_wqy12_t_gb2312);

    int len = text.length();
    int pos = 0;
    int line = 0;

    while (pos < len && (line + 1) * lineH <= maxH) {
        int end = pos;
        int charCount = 0;
        int estChars = maxW / 12 + 2;

        while (end < len && charCount < estChars) {
            int clen = 1;
            if ((text[end] & 0x80) != 0) {
                if      ((text[end] & 0xE0) == 0xC0) clen = 2;
                else if ((text[end] & 0xF0) == 0xE0) clen = 3;
                else                                   clen = 4;
            }
            String trial = text.substring(pos, end + clen);
            if (u8g2.getUTF8Width(trial.c_str()) > maxW) break;
            end += clen;
            charCount++;
        }

        if (end == pos) break;

        String lineText = text.substring(pos, end);
        u8g2.setCursor(x, y + line * lineH);
        u8g2.print(lineText);

        pos = end;
        line++;
    }
}

//====================================================
// 待机界面
//====================================================

void drawHeartUI() {
    tft.fillScreen(ST77XX_BLACK);

    // 标题
    drawHeartShape(48, 14, 14, ST77XX_RED);
    u8g2.setFont(u8g2_font_wqy16_t_gb2312);
    u8g2.setCursor(68, 23);
    u8g2.print("健康监测");

    // 心率卡片（左上）
    drawCard(6, 30, 112, 62);
    u8g2.setFont(u8g2_font_wqy12_t_gb2312);
    u8g2.setCursor(38, 50);
    u8g2.print("心率");
    u8g2.setFont(u8g2_font_logisoso22_tn);
    u8g2.setCursor(36, 82);
    u8g2.print("--");
    u8g2.setFont(u8g2_font_helvB12_tf);
    u8g2.setCursor(80, 84);
    u8g2.print("BPM");

    // 血氧卡片（右上）
    drawCard(122, 30, 112, 62);
    u8g2.setFont(u8g2_font_wqy12_t_gb2312);
    u8g2.setCursor(158, 50);
    u8g2.print("血氧");
    u8g2.setFont(u8g2_font_logisoso22_tn);
    u8g2.setCursor(154, 82);
    u8g2.print("--");
    u8g2.setFont(u8g2_font_helvB12_tf);
    u8g2.setCursor(200, 84);
    u8g2.print("%");

    // 操作提示
    u8g2.setFont(u8g2_font_wqy12_t_gb2312);
    u8g2.setCursor(56, 108);
    u8g2.print("按下 IO5 开始测量");

    // AI建议卡片
    drawCard(6, 120, 228, 98);
    u8g2.setFont(u8g2_font_wqy12_t_gb2312);
    u8g2.setCursor(14, 136);
    u8g2.print("AI 建议:");
    if (aiAdvice.length() > 0 && aiAdvice != "等待测量...") {
        drawWrappedText(aiAdvice, 16, 148, 208, 64, 16);
    } else {
        u8g2.setCursor(16, 150);
        u8g2.print("等待测量...");
    }
}

//====================================================
// 测量界面
//====================================================

void drawMeasureFrame() {
    tft.fillScreen(ST77XX_BLACK);

    u8g2.setFont(u8g2_font_wqy16_t_gb2312);
    u8g2.setCursor(72, 30);
    u8g2.print("健康监测");

    drawHeartShape(120, 80, 32, ST77XX_RED);

    u8g2.setCursor(60, 148);
    u8g2.print("正在测量");

    tft.drawRoundRect(40, 180, 160, 12, 6, ST77XX_WHITE);
}

//====================================================
// 心跳动画
//====================================================

void updateHeartAnim() {
    static bool pulse = false;
    static unsigned long lastBeat = 0;

    if (millis() - lastBeat < 400) return;
    lastBeat = millis();

    tft.fillRect(70, 35, 100, 95, ST77XX_BLACK);

    if (pulse) drawHeartShape(120, 80, 42, ST77XX_RED);
    else       drawHeartShape(120, 80, 32, ST77XX_RED);

    pulse = !pulse;
}

//====================================================
// 进度条
//====================================================

void updateProgressBar() {
    static int lastProgress = -1;

    int progress = ((millis() - measureStart) * 160) / 10000;
    if (progress > 160) progress = 160;
    if (progress == lastProgress) return;
    lastProgress = progress;

    tft.fillRect(41, 181, 158, 10, ST77XX_BLACK);
    tft.fillRoundRect(41, 181, progress, 10, 5, ST77XX_RED);
}

//====================================================
// 测量结果（新布局）
//   左上：心率  右上：血氧  中下方：AI建议完整显示
//====================================================

void drawHeartResultUI() {
    tft.fillScreen(ST77XX_BLACK);

    // ========= 标题 =========
    drawHeartShape(48, 14, 14, ST77XX_RED);
    u8g2.setFont(u8g2_font_wqy16_t_gb2312);
    u8g2.setCursor(68, 23);
    u8g2.print("健康监测");

    // ========= 心率卡片（左上）=========
    drawCard(6, 30, 112, 62);

    drawHeartShape(26, 42, 8, ST77XX_RED);
    u8g2.setFont(u8g2_font_wqy12_t_gb2312);
    u8g2.setCursor(38, 50);
    u8g2.print("心率");

    u8g2.setFont(u8g2_font_logisoso22_tn);
    if (heartRate > 0) {
        String hrStr = String(heartRate);
        int numW = u8g2.getUTF8Width(hrStr.c_str());
        u8g2.setCursor(50 - numW / 2, 82);
        u8g2.print(heartRate);
    } else {
        u8g2.setCursor(36, 82);
        u8g2.print("--");
    }

    u8g2.setFont(u8g2_font_helvB12_tf);
    u8g2.setCursor(78, 84);
    u8g2.print("BPM");

    // ========= 血氧卡片（右上）=========
    drawCard(122, 30, 112, 62);

    u8g2.setFont(u8g2_font_wqy12_t_gb2312);
    u8g2.setCursor(158, 50);
    u8g2.print("血氧");

    u8g2.setFont(u8g2_font_logisoso22_tn);
    if (spo2 > 0) {
        String spStr = String(spo2);
        int numW = u8g2.getUTF8Width(spStr.c_str());
        u8g2.setCursor(170 - numW / 2, 82);
        u8g2.print(spo2);
    } else {
        u8g2.setCursor(156, 82);
        u8g2.print("--");
    }

    u8g2.setFont(u8g2_font_helvB12_tf);
    u8g2.setCursor(198, 84);
    u8g2.print("%");

    // ========= 分隔线 =========
    tft.drawFastHLine(15, 100, 210, tft.color565(50, 50, 50));

    // ========= AI 建议区域 =========
    u8g2.setFont(u8g2_font_wqy12_t_gb2312);
    u8g2.setCursor(14, 118);
    u8g2.print("AI 智能建议");

    drawCard(6, 124, 228, 94);

    if (aiAdvice.length() > 0) {
        drawWrappedText(aiAdvice, 16, 136, 208, 76, 16);
    }

    // ========= 底部操作提示 =========
    u8g2.setFont(u8g2_font_wqy12_t_gb2312);
    u8g2.setCursor(56, 235);
    u8g2.print("按 IO5 重新测量");
}

//====================================================
// AI 建议滚动（新布局不再需要滚动，保留空函数）
//====================================================

void updateHeartScroll() {
    // 新布局中 AI 建议完整静态显示，不再滚动
}
