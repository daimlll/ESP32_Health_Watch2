#ifndef DATA_MODEL_H
#define DATA_MODEL_H

#include <Arduino.h>

// ================== 天气 ==================
extern String weatherTypes[];
extern int weatherCount;
extern int currentIndex;
extern String weatherCondition;

extern int temperature;
extern int humidity;
extern int windLevel;
extern String windDirection;
extern String airText;

// ================== 计步 ==================
extern int stepCount;
extern int stepTarget;
extern int calories;

// ================== 心率/血氧 ==================
extern int heartRate;
extern int spo2;
extern bool isMeasuring;
extern unsigned long measureStart;

// ================== AI 建议 ==================
extern String aiAdvice;

// ================== 首页动态数据 ==================
extern int currentHour;
extern int currentMinute;
extern int currentSecond;
extern int batteryPercent;
extern String currentDate;
extern String locationText;

#endif
