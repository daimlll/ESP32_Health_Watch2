#include "pedometer.h"
#include "DataModel.h"

MPU6050 mpu(Wire);

static unsigned long lastStepTime = 0;
static float lastAccelMagnitude = 0;
static float filteredAccel = 0;
static float accelHistory[10] = {0};
static int historyIndex = 0;
static bool waitingForValley = false;
static float lastPeakValue = 0;

void initPedometer() {
  Serial.println("正在初始化 MPU6050...");
  mpu.begin();
  mpu.calcOffsets();
  Serial.println("MPU6050 初始化完成");
}

void updateStepCounter() {
  mpu.update();

  float accelX = mpu.getAccX();
  float accelY = mpu.getAccY();
  float accelZ = mpu.getAccZ();

  float accelMagnitude = sqrt(accelX * accelX + accelY * accelY + accelZ * accelZ);
  filteredAccel = filteredAccel * (1 - FILTER_ALPHA) + accelMagnitude * FILTER_ALPHA;

  accelHistory[historyIndex] = filteredAccel;
  historyIndex = (historyIndex + 1) % 10;

  float historySum = 0;
  for (int i = 0; i < 10; i++) {
    historySum += accelHistory[i];
  }
  float historyAvg = historySum / 10;
  float dynamicPeakThreshold = historyAvg + 0.4f;
  float dynamicValleyThreshold = historyAvg - 0.2f;

  unsigned long currentTime = millis();

  if (!waitingForValley) {
    if (filteredAccel > dynamicPeakThreshold &&
        filteredAccel > lastPeakValue &&
        (currentTime - lastStepTime > STEP_DELAY)) {

      if (filteredAccel > 1.05f) {
        stepCount++;
        calories = stepCount * 0.04f;
        lastStepTime = currentTime;
        lastPeakValue = filteredAccel;
        waitingForValley = true;

        Serial.print("步数: ");
        Serial.println(stepCount);
      }
    } else if (filteredAccel > lastPeakValue) {
      lastPeakValue = filteredAccel;
    }
  } else {
    if (filteredAccel < dynamicValleyThreshold) {
      waitingForValley = false;
      lastPeakValue = 0;
    }
  }

  if (waitingForValley && (currentTime - lastStepTime > 800)) {
    waitingForValley = false;
    lastPeakValue = 0;
  }

  lastAccelMagnitude = filteredAccel;
}
