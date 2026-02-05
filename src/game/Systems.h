#pragma once

#include "Assets.h"
#include "Level.h"

namespace game {

struct InputState {
  bool left = false;
  bool right = false;
  bool jumpPressed = false;
  bool jumpHeld = false;
  bool reset = false;
  bool quit = false;
};

class PhysicsSystem {
public:
  void update(World& world, const Level& level, const InputState& input, float dt);
private:
  void moveEntity(Vec2& pos, Vec2& vel, Vec2 size, const Level& level, float dt, bool usePlatforms, bool& onGround);
};

class AISystem {
public:
  void update(World& world, const Level& level, float dt);
};

class RenderSystem {
public:
  bool init(SDL_Renderer* renderer, Assets* assets, int logicalW, int logicalH);
  void render(const World& world, const Level& level, float alpha, int levelIndex, int levelCount);
  void shutdown();
private:
  SDL_Renderer* renderer_ = nullptr;
  Assets* assets_ = nullptr;
  int logicalW_ = 960;
  int logicalH_ = 540;
  float cameraX_ = 0.0f;
  float cameraY_ = 0.0f;

  void updateCamera(const Player& player, const Level& level);
  void drawBackground();
  void drawLevel(const Level& level);
  void drawEntitySprite(const SDL_Rect& src, SDL_FRect dst, bool flip);
  void drawPlayer(const Player& player);
  void drawEnemy(const Enemy& enemy);
  void drawCoin(const Coin& coin, float t);
  void drawPowerUp(const PowerUp& powerUp, float t);
  void drawCheckpoint(const Checkpoint& checkpoint);
  void drawGoal(const Vec2& goal);
  void drawHUD(const Player& player, int levelIndex, int levelCount);
  void drawDigit(int digit, int x, int y, int size, Color color);
};

} // namespace game
