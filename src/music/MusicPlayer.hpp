#ifndef MUSIC_PLAYER_HPP
#define MUSIC_PLAYER_HPP

#include <Arduino.h>
#include <Audio.h>
#include <vector>
#include "config/Config.h"

extern std::vector<Track> sdTracks;

extern Audio audio;

extern int selectedTrack;
extern int volumeLevel;
extern String currentTrackArtist;
extern int selectedMusicSourceIndex;

void startSelectedMusic();
bool pauseMusic();
bool resumeMusic();
bool isMusicPaused();
void stopMusic();
void startRadio();
void startSDTrack();
void openSDListMenu();
void handleAutoNextTrack();

#endif // MUSIC_PLAYER_HPP