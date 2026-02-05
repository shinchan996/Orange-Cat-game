#pragma once

#include <SDL.h>
#include <array>
#include <vector>

namespace game {

class AudioSystem {
public:
  enum ClipId {
    MusicLevel1 = 0,
    MusicLevel2,
    SfxJump,
    SfxCoin,
    SfxStomp,
    SfxPower,
    SfxCheckpoint,
    SfxHurt,
    SfxGoal,
    ClipCount
  };

  bool init();
  void shutdown();
  void setMusic(int levelIndex);
  void play(ClipId clip, float volume = 1.0f);
  void stopAll();

private:
  struct Clip {
    std::vector<float> samples;
    bool loop = false;
  };
  struct Voice {
    const float* data = nullptr;
    int length = 0;
    int pos = 0;
    float volume = 1.0f;
    bool loop = false;
    bool active = false;
  };

  SDL_AudioDeviceID device_ = 0;
  SDL_AudioSpec spec_{};
  std::array<Clip, ClipCount> clips_{};
  std::array<Voice, 16> voices_{};
  int musicVoice_ = -1;
  float master_ = 0.6f;

  static void audioCallback(void* userdata, Uint8* stream, int len);
  void mix(float* out, int frames);
  void addVoice(int clipId, float volume, bool loop);
  void generateClips();
};

} // namespace game
