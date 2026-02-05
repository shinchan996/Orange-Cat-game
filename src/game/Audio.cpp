#include "Audio.h"
#include "Types.h"
#include <algorithm>
#include <cmath>

namespace game {

static constexpr float kPi = 3.14159265359f;

static std::vector<float> makeTone(float startFreq, float endFreq, float duration, float sampleRate, float volume, float attack, float decay, bool triangle) {
  int frames = std::max(1, int(duration * sampleRate));
  std::vector<float> data(frames * 2, 0.0f);
  float phase = 0.0f;
  for (int i = 0; i < frames; ++i) {
    float t = i / sampleRate;
    float slide = frames > 1 ? (i / float(frames - 1)) : 0.0f;
    float freq = lerp(startFreq, endFreq, slide);
    phase += (2.0f * kPi * freq) / sampleRate;
    float raw = triangle ? (2.0f * std::fabs(2.0f * (phase / (2.0f * kPi) - std::floor(phase / (2.0f * kPi) + 0.5f))) - 1.0f)
                         : std::sin(phase);
    float env = 1.0f;
    if (t < attack) env = t / std::max(attack, 0.0001f);
    float tail = duration - t;
    if (tail < decay) env = std::min(env, tail / std::max(decay, 0.0001f));
    float sample = raw * volume * env;
    data[i * 2] = sample;
    data[i * 2 + 1] = sample;
  }
  return data;
}

static std::vector<float> makePad(float base, float duration, float sampleRate, float volume) {
  int frames = std::max(1, int(duration * sampleRate));
  std::vector<float> data(frames * 2, 0.0f);
  float phaseA = 0.0f;
  float phaseB = 0.0f;
  float phaseC = 0.0f;
  float freqA = base;
  float freqB = base * 1.25f;
  float freqC = base * 1.5f;
  for (int i = 0; i < frames; ++i) {
    float t = i / sampleRate;
    phaseA += (2.0f * kPi * freqA) / sampleRate;
    phaseB += (2.0f * kPi * freqB) / sampleRate;
    phaseC += (2.0f * kPi * freqC) / sampleRate;
    float sample = (std::sin(phaseA) * 0.55f + std::sin(phaseB) * 0.3f + std::sin(phaseC) * 0.2f);
    float env = 1.0f;
    float fade = 0.4f;
    if (t < fade) env = t / fade;
    float tail = duration - t;
    if (tail < fade) env = std::min(env, tail / fade);
    float lfo = 0.8f + 0.2f * std::sin(t * 2.0f * kPi * 0.2f);
    float out = sample * volume * env * lfo;
    data[i * 2] = out;
    data[i * 2 + 1] = out;
  }
  return data;
}

bool AudioSystem::init() {
  SDL_AudioSpec desired{};
  desired.freq = 48000;
  desired.format = AUDIO_F32SYS;
  desired.channels = 2;
  desired.samples = 1024;
  desired.callback = &AudioSystem::audioCallback;
  desired.userdata = this;
  device_ = SDL_OpenAudioDevice(nullptr, 0, &desired, &spec_, 0);
  if (!device_) return false;

  generateClips();
  SDL_PauseAudioDevice(device_, 0);
  return true;
}

void AudioSystem::shutdown() {
  if (device_) {
    SDL_CloseAudioDevice(device_);
    device_ = 0;
  }
}

void AudioSystem::setMusic(int levelIndex) {
  if (!device_) return;
  int clip = levelIndex % 2 == 0 ? MusicLevel1 : MusicLevel2;
  SDL_LockAudioDevice(device_);
  if (musicVoice_ >= 0 && musicVoice_ < int(voices_.size())) {
    voices_[musicVoice_].active = false;
    musicVoice_ = -1;
  }
  addVoice(clip, 0.55f, true);
  SDL_UnlockAudioDevice(device_);
}

void AudioSystem::play(ClipId clip, float volume) {
  if (!device_) return;
  SDL_LockAudioDevice(device_);
  addVoice(clip, volume, false);
  SDL_UnlockAudioDevice(device_);
}

void AudioSystem::stopAll() {
  if (!device_) return;
  SDL_LockAudioDevice(device_);
  for (auto& voice : voices_) voice.active = false;
  musicVoice_ = -1;
  SDL_UnlockAudioDevice(device_);
}

void AudioSystem::addVoice(int clipId, float volume, bool loop) {
  if (clipId < 0 || clipId >= ClipCount) return;
  Clip& clip = clips_[clipId];
  if (clip.samples.empty()) return;
  for (size_t i = 0; i < voices_.size(); ++i) {
    if (!voices_[i].active) {
      voices_[i].data = clip.samples.data();
      voices_[i].length = int(clip.samples.size());
      voices_[i].pos = 0;
      voices_[i].volume = volume;
      voices_[i].loop = loop || clip.loop;
      voices_[i].active = true;
      if (loop) musicVoice_ = int(i);
      return;
    }
  }
}

void AudioSystem::generateClips() {
  float sr = float(spec_.freq ? spec_.freq : 48000);
  clips_[MusicLevel1] = {makePad(110.0f, 4.0f, sr, 0.18f), true};
  clips_[MusicLevel2] = {makePad(98.0f, 4.0f, sr, 0.18f), true};
  clips_[SfxJump] = {makeTone(520.0f, 720.0f, 0.18f, sr, 0.45f, 0.02f, 0.08f, false), false};
  clips_[SfxCoin] = {makeTone(1200.0f, 1600.0f, 0.12f, sr, 0.35f, 0.01f, 0.06f, true), false};
  clips_[SfxStomp] = {makeTone(240.0f, 180.0f, 0.16f, sr, 0.5f, 0.01f, 0.1f, true), false};
  clips_[SfxPower] = {makeTone(420.0f, 980.0f, 0.35f, sr, 0.4f, 0.02f, 0.2f, false), false};
  clips_[SfxCheckpoint] = {makeTone(380.0f, 520.0f, 0.2f, sr, 0.35f, 0.02f, 0.1f, false), false};
  clips_[SfxHurt] = {makeTone(180.0f, 120.0f, 0.25f, sr, 0.45f, 0.02f, 0.12f, true), false};
  clips_[SfxGoal] = {makeTone(620.0f, 980.0f, 0.45f, sr, 0.45f, 0.03f, 0.2f, false), false};
}

void AudioSystem::audioCallback(void* userdata, Uint8* stream, int len) {
  auto* self = static_cast<AudioSystem*>(userdata);
  int frames = len / int(sizeof(float) * 2);
  float* out = reinterpret_cast<float*>(stream);
  if (!self) return;
  self->mix(out, frames);
}

void AudioSystem::mix(float* out, int frames) {
  int total = frames * 2;
  for (int i = 0; i < total; ++i) out[i] = 0.0f;

  for (auto& voice : voices_) {
    if (!voice.active) continue;
    for (int i = 0; i < total; i += 2) {
      if (voice.pos >= voice.length) {
        if (voice.loop) voice.pos = 0;
        else { voice.active = false; break; }
      }
      float sample = voice.data[voice.pos] * voice.volume * master_;
      out[i] += sample;
      out[i + 1] += sample;
      voice.pos += 2;
    }
  }

  for (int i = 0; i < total; ++i) {
    out[i] = clamp(out[i], -0.9f, 0.9f);
  }
}

} // namespace game
