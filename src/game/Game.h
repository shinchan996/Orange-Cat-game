#pragma once

#include "Systems.h"
#include "Audio.h"

namespace game {

class Game {
public:
  bool init();
  void run();
  void shutdown();
private:
  SDL_Window* window_ = nullptr;
  SDL_Renderer* renderer_ = nullptr;
  Assets assets_;
  AudioSystem audio_;
  World world_;
  Level level_;
  InputState input_;
  PhysicsSystem physics_;
  AISystem ai_;
  RenderSystem render_;
  bool running_ = true;
  bool audioReady_ = false;
  int levelIndex_ = 0;
  float accumulator_ = 0.0f;

  void handleEvents();
  void update(float dt);
  void handleInteractions();
  void resetLevel();
  void advanceLevel();
};

} // namespace game
