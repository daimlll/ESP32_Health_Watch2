#ifndef DRAW_UTILS_H
#define DRAW_UTILS_H

#include "Config.h"

void drawCard(int x, int y, int w, int h);
void drawHeart(int cx, int cy, int size, uint16_t color);
void drawSun(int cx, int cy, int r);
void drawCloud(int x, int y, int size, uint16_t color);
void drawRainDrop(int x, int y);
void drawSnow(int x, int y);
void drawLightning(int x, int y);
void drawWeatherBigIcon(String type);
void drawProgressRing(int cx, int cy, int radius, float progress);

#endif