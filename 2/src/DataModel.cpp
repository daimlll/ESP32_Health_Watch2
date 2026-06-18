#include "DataModel.h"

// 天气
String weatherTypes[] = {
    "晴","多云","阴","小雨","中雨","大雨","雷暴","小雪","中雪","大雪","雾","霾"
};
int weatherCount = 12;
int currentIndex = 0;
String weatherCondition = "--";

int temperature = 0;
int humidity = 0;
int windLevel = 0;
String windDirection = "--";
String airText = "--";

// 计步
int stepCount = 0;
int stepTarget = 6000;
int calories = 0;

// 心率/血氧
int heartRate = 0;
int spo2 = 0;
bool isMeasuring = false;
unsigned long measureStart = 0;

// AI 建议
String aiAdvice = "等待测量...";

// 首页动态数据
int currentHour = 0;
int currentMinute = 0;
int currentSecond = 0;
int batteryPercent = 100;
String currentDate = "--/--/--";
String locationText = "--";
