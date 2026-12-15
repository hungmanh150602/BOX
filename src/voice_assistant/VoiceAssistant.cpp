
#include "VoiceAssistant.hpp"
#include "config/Config.h"
#include "music/MusicPlayer.hpp"
#include <WiFi.h>
#include <FS.h>
#include <SD.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

/**
 * Deepgram speech-to-text conversion.
 *
 * The configured recording is opened and streamed directly in an HTTP POST.
 * The JSON response is parsed to obtain the first transcript value.
 */
String speechToText(const char *filePath)
{
  /**
   * Exit early if network or API configuration is unavailable.
   * Send the WAV file with audio/wav content and a Token Authorization header.
   * Return an empty string for file, HTTP, or JSON parsing failures.
   */
  if (!WiFi.isConnected() || !appConfig.deepgramUrl.length() ||
      !appConfig.deepgramApiKey.length())
  {
    return "";
  }

  File inputFile = SD.open(filePath, FILE_READ);
  if (!inputFile)
    return "";

  HTTPClient http;
  http.setTimeout(appConfig.httpTimeoutMs);

  if (!http.begin(appConfig.deepgramUrl.c_str()))
  {
    inputFile.close();
    return "";
  }

  http.addHeader("Authorization", String("Token ") + appConfig.deepgramApiKey);
  http.addHeader("Content-Type", "audio/wav");

  int statusCode = http.sendRequest("POST", &inputFile, inputFile.size());
  String transcript;

  if (statusCode == HTTP_CODE_OK)
  {
    String response = http.getString();

    DynamicJsonDocument doc(8192);
    DeserializationError error = deserializeJson(doc, response);

    if (!error)
    {
      transcript = doc["results"]["channels"][0]
                      ["alternatives"][0]["transcript"] |
                   "";
    }
  }

  http.end();
  inputFile.close();
  // Serial.println("Transcription: " + transcript);
  return transcript;
}
/** End of Deepgram speech-to-text handling. */

/**
 * Send a question to Gemini and speak the generated answer.
 *
 * The JSON response may contain multiple text parts in candidates[0].
 * The parts are joined and passed to Audio for Vietnamese speech synthesis.
 */
bool sendTextToAI(const String &question)
{
  /**
   * Validate configuration and construct a generateContent request.
   * Return true only after HTTP 200, valid JSON, and a non-empty reply.
   */
  if (!WiFi.isConnected() || !appConfig.geminiUrl.length() ||
      !appConfig.geminiApiKey.length())
  {
    return false;
  }

  HTTPClient http;
  http.setTimeout(appConfig.httpTimeoutMs);

  if (!http.begin(appConfig.geminiUrl.c_str()))
    return false;

  http.addHeader("Content-Type", "application/json");
  http.addHeader("x-goog-api-key", appConfig.geminiApiKey);

  DynamicJsonDocument requestDoc(2048);
  JsonArray contents = requestDoc.createNestedArray("contents");
  JsonObject content = contents.createNestedObject();
  JsonArray parts = content.createNestedArray("parts");
  JsonObject part = parts.createNestedObject();

  part["text"] = question + ", hãy trả lời bằng tiếng Việt và tối đa 30 từ.";

  JsonObject generationConfig = requestDoc.createNestedObject("generationConfig");
  generationConfig["temperature"] = 0.4;
  generationConfig["maxOutputTokens"] = 1024;

  String requestBody;
  serializeJson(requestDoc, requestBody);

  int statusCode = http.POST(requestBody);
  bool success = false;

  if (statusCode == HTTP_CODE_OK)
  {
    String response = http.getString();

    DynamicJsonDocument responseDoc(12288);
    DeserializationError error = deserializeJson(responseDoc, response);

    if (!error)
    {
      String reply;
      JsonArray responseParts =
          responseDoc["candidates"][0]["content"]["parts"].as<JsonArray>();

      for (JsonObject responsePart : responseParts)
      {
        if (responsePart["text"].is<const char *>())
        {
          reply += responsePart["text"].as<const char *>();
        }
      }

      if (reply.length() > 0)
      {
        // Serial.println("AI Reply: " + reply);
        audio.connecttospeech(reply.c_str(), "vi");
        success = true;
      }
    }
  }

  http.end();
  return success;
}
/** End of Gemini text-to-speech handling. */