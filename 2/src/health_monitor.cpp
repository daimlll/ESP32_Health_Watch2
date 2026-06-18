#include "health_monitor.h"
#include "DataModel.h"
#include "ai_assistant.h"
#include "HeartUI.h"

MAX30105 particleSensor;

static uint32_t irBuffer[BUFFER_SIZE];
static uint32_t redBuffer[BUFFER_SIZE];
static int dataCount = 0;
static long lastBeat = 0;
static float totalBPM = 0;
static int validBeatCount = 0;
static float lastSmoothedSpO2 = 98.0f;
static long irSmooth[SMOOTH_WINDOW] = {0};
static long redSmooth[SMOOTH_WINDOW] = {0};
static int smoothIndex = 0;

bool initSensor() {
  Serial.println("正在尝试连接 MAX30102 传感器...");
  unsigned long sensorStartTime = millis();
  bool sensorConnected = false;

  while (millis() - sensorStartTime < 3000) {
    if (particleSensor.begin(Wire, I2C_SPEED_STANDARD)) {
      sensorConnected = true;
      break;
    }
    delay(100);
  }

  if (!sensorConnected) {
    Serial.println("传感器连接失败！");
    tft.fillScreen(ST77XX_BLACK);
    u8g2.setCursor(20, 100);
    u8g2.print("传感器连接失败!");
    return false;
  }

  Serial.println("传感器初始化成功！");
  particleSensor.setup(0x27, 4, 2, 400, 411, 16384);
  particleSensor.setPulseAmplitudeRed(0x27);
  particleSensor.setPulseAmplitudeIR(0x27);
  return true;
}

void performHealthMeasurement() {
  isMeasuring = true;
  measureStart = millis();
  dataCount = 0;
  validBeatCount = 0;
  totalBPM = 0;
  lastBeat = 0;

  // Reset SMA filter state
  smoothIndex = 0;
  for (int i = 0; i < SMOOTH_WINDOW; i++) {
    irSmooth[i] = 0;
    redSmooth[i] = 0;
  }

  drawMeasureFrame();
  delay(100); // Let SPI settle

  // Diagnostic: check sensor before measurement
  long diagIR = particleSensor.getIR();
  long diagRed = particleSensor.getRed();
  Serial.printf("预检 IR:%ld RED:%ld\n", diagIR, diagRed);

  unsigned long loopStart = millis();
  while (millis() - measureStart < 10000) {
    long irValue = particleSensor.getIR();
    long redValue = particleSensor.getRed();
    bool fingerDetected = (irValue > 10000);

    if (fingerDetected && dataCount < BUFFER_SIZE) {
      irSmooth[smoothIndex] = irValue;
      redSmooth[smoothIndex] = redValue;
      smoothIndex = (smoothIndex + 1) % SMOOTH_WINDOW;

      long filteredIR = 0;
      long filteredRed = 0;
      for (int i = 0; i < SMOOTH_WINDOW; i++) {
        filteredIR += irSmooth[i];
        filteredRed += redSmooth[i];
      }
      filteredIR /= SMOOTH_WINDOW;
      filteredRed /= SMOOTH_WINDOW;

      irBuffer[dataCount] = filteredIR;
      redBuffer[dataCount] = filteredRed;

      if (checkForBeat(filteredIR) == true) {
        long delta = millis() - lastBeat;
        lastBeat = millis();
        if (delta > 250 && delta < 2000) {
          float currentBPM = 60000.0f / delta;
          totalBPM += currentBPM;
          validBeatCount++;
        }
      }
      dataCount++;
    }

    delay(10);
  }

  Serial.printf("测量结束: 耗时=%lums dataCount=%d validBeats=%d\n", millis() - loopStart, dataCount, validBeatCount);
  Serial.printf("IR范围: %ld ~ ", irBuffer[0]);
  uint32_t irMin = irBuffer[0], irMax = irBuffer[0];
  for (int i = 1; i < dataCount; i++) {
    if (irBuffer[i] < irMin) irMin = irBuffer[i];
    if (irBuffer[i] > irMax) irMax = irBuffer[i];
  }
  Serial.printf("%ld (min=%ld max=%ld)\n", irBuffer[dataCount > 0 ? dataCount - 1 : 0], irMin, irMax);

  float avgHeartRate = 0;
  if (dataCount > 10 && validBeatCount > 0) {
    avgHeartRate = totalBPM / validBeatCount;
  }

  Serial.printf("心率: %.1f bpm\n", avgHeartRate);

  float currentSpO2 = 0;
  bool spo2Valid = false;
  if (avgHeartRate > 0 && dataCount > 20) {
    int startIdx = dataCount / 10;
    int endIdx = dataCount - startIdx;
    uint32_t irMin = irBuffer[startIdx], irMax = irBuffer[startIdx];
    uint32_t redMin = redBuffer[startIdx], redMax = redBuffer[startIdx];
    for (int i = startIdx; i < endIdx; i++) {
      if (irBuffer[i] < irMin) irMin = irBuffer[i];
      if (irBuffer[i] > irMax) irMax = irBuffer[i];
      if (redBuffer[i] < redMin) redMin = redBuffer[i];
      if (redBuffer[i] > redMax) redMax = redBuffer[i];
    }
    float acRed = (redMax - redMin) / 2.0f;
    float dcRed = (redMax + redMin) / 2.0f;
    float acIR = (irMax - irMin) / 2.0f;
    float dcIR = (irMax + irMin) / 2.0f;
    if (acIR > 500 && acRed > 500 && dcIR > 0 && dcRed > 0) {
      float rValue = (acRed / dcRed) / (acIR / dcIR);
      currentSpO2 = 110.0f - 25.0f * rValue;
      if (currentSpO2 > 100) currentSpO2 = 100;
      if (currentSpO2 < 70) currentSpO2 = 70;
      spo2Valid = true;
    }
  }

  float finalSpO2 = spo2Valid ? (currentSpO2 * 0.3f + lastSmoothedSpO2 * 0.7f) : lastSmoothedSpO2;
  lastSmoothedSpO2 = finalSpO2;

  heartRate = (int)avgHeartRate;
  spo2      = (int)finalSpO2;

  if (avgHeartRate > 0) {
    String healthPrompt = "你好，我是健康监测设备。当前数据：心率 " + String(avgHeartRate, 1) +
                          " bpm，血氧 " + String(finalSpO2, 1) + "%。请简短评价我的健康状况，"
                          "并给出一条实用的生活建议。**注意：回复内容请不要超过80个字。且全文字。**";
    askLLM(healthPrompt);
  } else {
    aiAdvice = "未检测到有效脉搏，请重试";
  }

  drawHeartResultUI();
  isMeasuring = false;
}
