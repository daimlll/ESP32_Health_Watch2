#ifndef PEDOMETER_H
#define PEDOMETER_H

#include <MPU6050_light.h>
#include "Config.h"

extern MPU6050 mpu;

void initPedometer();
void updateStepCounter();

#endif
