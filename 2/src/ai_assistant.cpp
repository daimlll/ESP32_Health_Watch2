#include "ai_assistant.h"
#include "DataModel.h"

const char* apiKey    = "sk-6def41ab024c4d63be47c5bd932b9b78";
const char* model     = "qwen-plus";
const char* apiUrl    = "https://dashscope.aliyuncs.com/compatible-mode/v1/chat/completions";

void askLLM(String userQuestion) {
  if (WiFi.status() != WL_CONNECTED) return;
  HTTPClient http;
  http.begin(apiUrl);
  http.addHeader("Content-Type", "application/json");
  http.addHeader("Authorization", "Bearer " + String(apiKey));

  String escaped = userQuestion;
  escaped.replace("\\", "\\\\");
  escaped.replace("\"", "\\\"");
  escaped.replace("\n", " ");

  String jsonPayload = "{\"model\": \"" + String(model) +
                       "\", \"messages\": [{\"role\": \"user\", \"content\": \"" +
                       escaped + "\"}]}";

  int httpResponseCode = http.POST(jsonPayload);
  if (httpResponseCode == 200) {
    parseLLMResponse(http.getString());
  } else {
    aiAdvice = "AI请求失败";
  }
  http.end();
}

void parseLLMResponse(String jsonResponse) {
  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, jsonResponse);
  if (!error) {
    const char* answer = doc["choices"][0]["message"]["content"];
    aiAdvice = String(answer);
    Serial.println("AI回复: " + aiAdvice);
  } else {
    aiAdvice = "AI回复解析失败";
  }
}
