#ifndef VOICE_ASSISTANT_HPP
#define VOICE_ASSISTANT_HPP

#include <Arduino.h>

String speechToText(const char *filePath);
bool sendTextToAI(const String &question);

#endif // VOICE_ASSISTANT_HPP