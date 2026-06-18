#ifndef HEALTH_MONITOR_H
#define HEALTH_MONITOR_H

#include <MAX30105.h>
#include "heartRate.h"
#include "Config.h"

extern MAX30105 particleSensor;

bool initSensor();
void performHealthMeasurement();

#endif
