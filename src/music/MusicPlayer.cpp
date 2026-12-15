
#include "MusicPlayer.hpp"
#include "menu/MenuController.hpp"
#include "menu/MenuRender.hpp"
#include <SD.h>
#include <FS.h>
#include <cstring>

std::vector<Track> sdTracks;
Audio audio;
String currentTrackArtist;

static MusicSource selectedMusicSource = MusicSource::RADIO;

int selectedTrack = 0;
int volumeLevel = 8;
static bool autoNextTrack = false;
static bool audioWasRunning = false;
static bool musicPaused = false;
int selectedMusicSourceIndex = 0;

void audio_id3data(const char *info)
{
  if (info == nullptr)
  {
    return;
  }

  static const char *ARTIST_PREFIXES[] = {
      "Artist: ",
      "Author: ",
      "Authors: ",
      "Lead artist(s)/Lead performer(s)/Soloist(s)/Performing group: "};
  String metadata(info);

  for (const char *prefix : ARTIST_PREFIXES)
  {
    if (metadata.startsWith(prefix))
    {
      currentTrackArtist = metadata.substring(std::strlen(prefix));
      currentTrackArtist.trim();
      if (appState == AppState::PLAYING_SD)
      {
        renderCurrentScreen();
      }
      return;
    }
  }
}

static String makeSDEntryPath(const String &directoryPath, const char *entryName)
{
  String path(entryName);
  if (path.startsWith("/"))
  {
    return path;
  }

  return directoryPath == "/" ? "/" + path : directoryPath + "/" + path;
}

static String getTrackDisplayName(const String &path)
{
  int filenameStart = path.lastIndexOf('/') + 1;
  String displayName = path.substring(filenameStart);
  int extensionStart = displayName.lastIndexOf('.');
  if (extensionStart > 0)
  {
    displayName.remove(extensionStart);
  }
  return displayName;
}

static bool isSupportedAudioFile(const String &path)
{
  int extensionStart = path.lastIndexOf('.');
  if (extensionStart < 0)
  {
    return false;
  }

  String extension = path.substring(extensionStart + 1);
  extension.toLowerCase();
  return extension == "mp3" || extension == "wav" || extension == "m4a";
}

static bool scanMusicDirectory()
{
  String directoryPath = appConfig.sdMusicDirectory;
  while (directoryPath.length() > 1 && directoryPath.endsWith("/"))
  {
    directoryPath.remove(directoryPath.length() - 1, 1);
  }
  if (!directoryPath.startsWith("/"))
  {
    directoryPath = "/" + directoryPath;
  }

  File directory = SD.open(directoryPath.c_str());
  if (!directory)
  {
    showMessage("Khong mo duoc thu muc", directoryPath);
    // Serial.printf("Cannot open SD music directory: %s\n", directoryPath.c_str());
    return false;
  }

  if (!directory.isDirectory())
  {
    directory.close();
    showMessage("Duong dan khong phai thu muc", directoryPath);
    // Serial.printf("SD music path is not a directory: %s\n", directoryPath.c_str());
    return false;
  }

  File entry = directory.openNextFile();
  while (entry)
  {
    String entryPath = makeSDEntryPath(directoryPath, entry.name());
    if (!entry.isDirectory() && isSupportedAudioFile(entryPath))
    {
      Track track;
      track.displayName = getTrackDisplayName(entryPath);
      track.path = entryPath;
      sdTracks.push_back(track);
    }

    entry.close();
    entry = directory.openNextFile();
  }

  directory.close();
  return true;
}

void openSDListMenu()
{
  if (!sdReady)
  {
    showMessage("SD chua san sang");
    return;
  }

  sdTracks.clear();
  selectedTrack = 0;
  if (!scanMusicDirectory())
  {
    sdTracks.clear();
    return;
  }

  enterState(AppState::TRACK_MENU);
}

/**
 * Internet radio and SD-card track player.
 *
 * Audio is serviced by audio.loop(). When an SD track finishes,
 * handleAutoNextTrack() selects the next track.
 */
void stopMusic()
{
  /** Stop the decoder and clear auto-advance to prevent unintended playback. */
  audio.stopSong();
  currentTrackArtist = "";
  autoNextTrack = false;
  audioWasRunning = false;
  musicPaused = false;
}

bool pauseMusic()
{
  if (musicPaused || !audio.isRunning() || !audio.pauseResume())
  {
    return false;
  }

  musicPaused = true;
  audioWasRunning = false;
  return true;
}

bool resumeMusic()
{
  if (!musicPaused || !audio.pauseResume())
  {
    return false;
  }

  musicPaused = false;
  audioWasRunning = true;
  return true;
}

bool isMusicPaused()
{
  return musicPaused;
}

void startRadio()
{
  /** Stop the current source, start internet radio, and update the UI. */
  stopMusic();
  selectedMusicSource = MusicSource::RADIO;
  audio.connecttohost(appConfig.radioHost.c_str());
  enterState(AppState::PLAYING_RADIO);
}

void startSDTrack()
{
  /**
   * Check SD readiness, normalize the track index, and request the Audio
   * library to open the selected file path.
   */
  if (!sdReady)
  {
    showMessage("SD chua san sang");
    return;
  }

  if (sdTracks.empty())
  {
    showMessage("Khong co nhac SD");
    enterState(AppState::TRACK_MENU);
    return;
  }

  stopMusic();

  if (selectedTrack < 0 || selectedTrack >= static_cast<int>(sdTracks.size()))
  {
    selectedTrack = 0;
  }

  selectedMusicSource = MusicSource::SD_CARD;
  audio.connecttoFS(SD, sdTracks[selectedTrack].path.c_str());
  autoNextTrack = true;
  enterState(AppState::PLAYING_SD);
}

void startSelectedMusic()
{
  /** Start the source selected from the Radio/SD menu. */
  if (selectedMusicSourceIndex == 0)
  {
    startRadio();
  }
  else
  {
    selectedTrack = 0;
    startSDTrack();
  }
}

void handleAutoNextTrack()
{
  /**
   * Monitor Audio.isRunning():
   * if automatic SD playback transitions from running to stopped, increment
   * the track index, wrap at the list end, and start the next track.
   */
  bool running = audio.isRunning();

  if (autoNextTrack && !musicPaused && audioWasRunning && !running)
  {
    selectedTrack++;
    if (selectedTrack >= static_cast<int>(sdTracks.size()))
    {
      selectedTrack = 0;
    }
    startSDTrack();
  }

  audioWasRunning = running;
}
/** End of the audio player controls. */