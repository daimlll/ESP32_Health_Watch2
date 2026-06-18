#ifndef AI_ASSISTANT_H
#define AI_ASSISTANT_H

#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "Config.h"

void askLLM(String userQuestion);
void parseLLMResponse(String jsonResponse);

#endif
