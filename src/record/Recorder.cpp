
#include "Recorder.hpp"
#include "menu/MenuController.hpp"
#include "menu/MenuRender.hpp"
#include "voice_assistant/VoiceAssistant.hpp"
#include "music/MusicPlayer.hpp"
#include "wifi/EspNowController.hpp"
#include <SD.h>
#include <WiFi.h>

static File recordingFile;
static RecordingPurpose recordingPurpose = RecordingPurpose::NONE;
static uint8_t audioBuffer[AUDIO_BUFFER_SIZE];
static size_t bytesRead = 0;
static uint32_t recordedPcmBytes = 0;

/**
 * WAV file management.
 *
 * The file uses the little-endian WAV format:
 * - RIFF/WAVE chunk markers and the fmt chunk.
 * - RIFF and PCM data sizes are updated after recording.
 * - Recordings are mono, 16-bit PCM at the configured sample rate.
 */
static void writeLittleEndian16(File &file, uint16_t value)
{
  /** Encode a 16-bit integer as two bytes with the least-significant byte first. */
  uint8_t b[2] = {static_cast<uint8_t>(value & 0xFF),
                  static_cast<uint8_t>((value >> 8) & 0xFF)};

  file.write(b, sizeof(b));
}

static void writeLittleEndian32(File &file, uint32_t value)
{
  /** Encode a 32-bit integer as four bytes with the least-significant byte first. */
  uint8_t b[4] = {static_cast<uint8_t>(value & 0xFF),
                  static_cast<uint8_t>((value >> 8) & 0xFF),
                  static_cast<uint8_t>((value >> 16) & 0xFF),
                  static_cast<uint8_t>((value >> 24) & 0xFF)};

  file.write(b, sizeof(b));
}

static bool writeWavHeader(File &file, uint32_t sampleRate, uint16_t bitsPerSample)
{
  /**
   * Write the 44-byte WAV header.
   * The RIFF size and data size initially remain zero and are updated after
   * recording to reflect the exact amount of PCM data captured.
   */
  if (!file)
    return false;

  const uint16_t channels = 1;
  const uint16_t blockAlign = channels * bitsPerSample / 8;
  const uint32_t byteRate = sampleRate * blockAlign;

  file.seek(0);
  file.write(reinterpret_cast<const uint8_t *>("RIFF"), 4);
  writeLittleEndian32(file, 36); /** This value is updated with the real RIFF size after recording. */
  file.write(reinterpret_cast<const uint8_t *>("WAVE"), 4);
  file.write(reinterpret_cast<const uint8_t *>("fmt "), 4);
  writeLittleEndian32(file, 16);
  writeLittleEndian16(file, 1); /** 1 identifies uncompressed PCM audio. */
  writeLittleEndian16(file, channels);
  writeLittleEndian32(file, sampleRate);
  writeLittleEndian32(file, byteRate);
  writeLittleEndian16(file, blockAlign);
  writeLittleEndian16(file, bitsPerSample);
  file.write(reinterpret_cast<const uint8_t *>("data"), 4);
  writeLittleEndian32(file, 0); /** Data size is filled in after recording. */
  return file;
}

static bool updateWavHeader(File &file)
{
  /**
   * Update the file size at byte 4 and the data size at byte 40.
   * flush() ensures the header bytes are committed to the SD card.
   */
  if (!file)
    return false;

  const uint32_t fileSize = file.size();

  if (fileSize < WAV_HEADER_SIZE)
    return false;

  const uint32_t dataSize = fileSize - WAV_HEADER_SIZE;
  file.seek(4);
  writeLittleEndian32(file, fileSize - 8);
  file.seek(40);
  writeLittleEndian32(file, dataSize);
  file.flush();
  return true;
}
/** End of WAV file management. */

/**
 * I2S recording manager.
 *
 * Microphone data is read in small blocks and written sequentially to the
 * configured recording path. Starting a recording removes the previous file.
 */
void startRecording(RecordingPurpose purpose)
{
  /**
   * Check SD and I2S readiness first; if unavailable, show an error.
   * Otherwise, recreate the WAV file, write its header, and enter RECORDING.
   */
  if (!sdReady || !micReady)
  {
    showMessage("Khong the ghi am", "Kiem tra SD/I2S");
    return;
  }

  if (recordingFile)
  {
    recordingFile.close();
  }

  /** FILE_WRITE may append on some Arduino-ESP32 filesystem implementations. */
  /** Remove the old recording so the WAV header starts at offset zero. */
  if (SD.exists(appConfig.recordFile.c_str()))
  {
    SD.remove(appConfig.recordFile.c_str());
  }

  recordingFile = SD.open(appConfig.recordFile.c_str(), FILE_WRITE);
  if (!recordingFile)
  {
    showMessage("Loi mo file WAV");
    return;
  }

  if (!writeWavHeader(recordingFile, appConfig.sampleRate, 16))
  {
    recordingFile.close();
    SD.remove(appConfig.recordFile.c_str());
    showMessage("Loi tao WAV header");
    return;
  }

  recordedPcmBytes = 0;
  recordingPurpose = purpose;
  enterState(AppState::RECORDING);
}

void processRecording()
{
  /**
   * Read I2S only while recording and the button remains held.
   * i2s_read() is non-blocking, so the main loop can continue immediately.
   */
  if (appState != AppState::RECORDING || !longPressActive)
    return;

  if (!recordingFile || !micReady)
    return;

  bytesRead = 0;
  esp_err_t result = i2s_read(MIC_I2S_PORT,
                              audioBuffer,
                              AUDIO_BUFFER_SIZE,
                              &bytesRead,
                              0); /** A zero timeout performs a non-blocking I2S read. */

  if (result == ESP_OK && bytesRead > 0)
  {
    size_t written = recordingFile.write(audioBuffer, bytesRead);
    recordedPcmBytes += written;

    /** A short write usually indicates SD storage trouble; stop recording safely. */
    if (written != bytesRead)
    {
      stopRecording();
      showMessage("Loi ghi the SD");
    }
  }
}

void stopRecording()
{
  /**
   * Update the WAV header and close the file, then handle the recording purpose:
   * - TRANSCRIPTION: recognize the recording and print it to Serial.
   * - VOICE_ASSISTANT: send the recording to Deepgram and Gemini.
   */
  if (appState != AppState::RECORDING)
    return;

  if (recordingFile)
  {
    updateWavHeader(recordingFile);
    recordingFile.close();
  }

  RecordingPurpose completedPurpose = recordingPurpose;
  recordingPurpose = RecordingPurpose::NONE;

  if (completedPurpose == RecordingPurpose::TRANSCRIPTION)
  {
    if (sdReady && SD.exists(appConfig.recordFile.c_str()))
    {
      enterState(AppState::PROCESSING_VOICE);
      showMessage("Dang xu ly am thanh", "Vui long cho...");

      if (!WiFi.isConnected())
      {
        // Serial.println("Speech-to-text failed: WiFi is not connected.");
      }
      else
      {
        String transcript = speechToText(appConfig.recordFile.c_str());
        if (transcript.length() == 0)
        {
          // Serial.println("Speech-to-text failed: no transcript returned.");
        }
        else
        {
          handleVoiceCommand(transcript);
        }
      }

      enterState(AppState::RECORD_MENU);
    }
    else
    {
      // Serial.println("Speech-to-text failed: recording file is unavailable.");
      enterState(AppState::RECORD_MENU);
    }
  }
  else if (completedPurpose == RecordingPurpose::VOICE_ASSISTANT)
  {
    enterState(AppState::PROCESSING_VOICE);
    showMessage("Dang xu ly am thanh", "Vui long cho...");

    if (!WiFi.isConnected())
    {
      showMessage("WiFi chua ket noi");
      enterState(AppState::VOICE_AI_MENU);
      return;
    }

    String transcript = speechToText(appConfig.recordFile.c_str());
    if (transcript.length() == 0)
    {
      showMessage("Khong nhan dang duoc", "Kiem tra Deepgram");
      delay(2000);
      enterState(AppState::VOICE_AI_MENU);
      return;
    }

    showMessage("Dang gui cau hoi", "den AI");
    if (!sendTextToAI(transcript))
    {
      showMessage("Loi Gemini API");
      delay(2000);
      enterState(AppState::VOICE_AI_MENU);
      return;
    }

    enterState(AppState::VOICE_AI_MENU);
  }
}
/** End of the recording manager. */