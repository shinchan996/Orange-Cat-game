#include "Game.h"
#include <SDL.h>
#include <algorithm>
#include <cmath>

namespace game {

static bool intersects(const SDL_FRect& a, const SDL_FRect& b) {
  return !(a.x + a.w <= b.x || b.x + b.w <= a.x || a.y + a.h <= b.y || b.y + b.h <= a.y);
}

bool Game::init() {
  if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER | SDL_INIT_AUDIO) != 0) return false;

  SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
  window_ = SDL_CreateWindow("Orange Cat Platformer", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1280, 720, SDL_WINDOW_SHOWN);
  if (!window_) return false;
  renderer_ = SDL_CreateRenderer(window_, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
  if (!renderer_) return false;
  SDL_RenderSetLogicalSize(renderer_, 960, 540);

  if (!buildAssets(renderer_, assets_)) return false;
  render_.init(renderer_, &assets_, 960, 540);
  audioReady_ = audio_.init();

  world_.player.coins = 0;
  world_.player.health = 3;
  world_.player.maxJumps = 1;
  resetLevel();

  return true;
}

void Game::shutdown() {
  render_.shutdown();
  destroyAssets(assets_);
  if (audioReady_) audio_.shutdown();
  if (renderer_) SDL_DestroyRenderer(renderer_);
  if (window_) SDL_DestroyWindow(window_);
  SDL_Quit();
}

void Game::handleEvents() {
  input_.jumpPressed = false;
  input_.reset = false;
  SDL_Event event;
  while (SDL_PollEvent(&event)) {
    if (event.type == SDL_QUIT) {
      running_ = false;
    } else if (event.type == SDL_KEYDOWN && !event.key.repeat) {
      switch (event.key.keysym.scancode) {
        case SDL_SCANCODE_ESCAPE: running_ = false; break;
        case SDL_SCANCODE_SPACE:
        case SDL_SCANCODE_W:
        case SDL_SCANCODE_UP: input_.jumpPressed = true; break;
        case SDL_SCANCODE_R: input_.reset = true; break;
        default: break;
      }
    }
  }
  const Uint8* keys = SDL_GetKeyboardState(nullptr);
  input_.left = keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT];
  input_.right = keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT];
  input_.jumpHeld = keys[SDL_SCANCODE_SPACE] || keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP];
}

void Game::update(float dt) {
  if (input_.reset) {
    resetLevel();
    return;
  }

  for (auto& coin : world_.coins.items) {
    if (coin.active) coin.bob += dt * 3.0f;
  }
  for (auto& power : world_.powerUps.items) {
    if (power.active) power.bob += dt * 2.6f;
  }
  for (auto& enemy : world_.enemies.items) {
    if (enemy.active) enemy.animTime += dt * 1.2f;
  }
  world_.player.animTime += dt * (0.6f + std::abs(world_.player.vel.x) / 240.0f);

  ai_.update(world_, level_, dt);
  physics_.update(world_, level_, input_, dt);
  if (audioReady_ && world_.player.justJumped) {
    audio_.play(AudioSystem::SfxJump, 0.6f);
  }
  handleInteractions();

  if (world_.player.pos.y > level_.height * level_.tileSize + 200.0f) {
    world_.player.pos = world_.player.spawn;
    world_.player.vel = {0.0f, 0.0f};
  }
}

void Game::handleInteractions() {
  Player& player = world_.player;
  SDL_FRect playerBox {player.pos.x, player.pos.y, player.size.x, player.size.y};

  for (auto& coin : world_.coins.items) {
    if (!coin.active) continue;
    SDL_FRect coinBox {coin.pos.x - 12.0f, coin.pos.y - 12.0f, 24.0f, 24.0f};
    if (intersects(playerBox, coinBox)) {
      coin.active = false;
      player.coins += 1;
      if (audioReady_) audio_.play(AudioSystem::SfxCoin, 0.7f);
    }
  }

  for (auto& power : world_.powerUps.items) {
    if (!power.active) continue;
    SDL_FRect powerBox {power.pos.x - 16.0f, power.pos.y - 16.0f, 32.0f, 32.0f};
    if (intersects(playerBox, powerBox)) {
      power.active = false;
      player.maxJumps = 2;
      player.powerTimer = 8.0f;
      if (audioReady_) audio_.play(AudioSystem::SfxPower, 0.7f);
    }
  }

  for (auto& checkpoint : world_.checkpoints.items) {
    if (!checkpoint.active) continue;
    SDL_FRect cpBox {checkpoint.pos.x - 18.0f, checkpoint.pos.y - 48.0f, 36.0f, 56.0f};
    if (intersects(playerBox, cpBox)) {
      if (!checkpoint.reached) {
        checkpoint.reached = true;
        if (audioReady_) audio_.play(AudioSystem::SfxCheckpoint, 0.6f);
      }
      player.spawn = {checkpoint.pos.x - player.size.x * 0.5f, checkpoint.pos.y - player.size.y};
    }
  }

  for (auto& enemy : world_.enemies.items) {
    if (!enemy.active) continue;
    SDL_FRect enemyBox {enemy.pos.x, enemy.pos.y, enemy.size.x, enemy.size.y};
    if (intersects(playerBox, enemyBox)) {
      bool stomp = player.vel.y > 0.0f && (playerBox.y + playerBox.h - 6.0f) <= enemyBox.y + 10.0f;
      if (stomp) {
        enemy.active = false;
        player.vel.y = -520.0f;
        if (audioReady_) audio_.play(AudioSystem::SfxStomp, 0.6f);
      } else if (!player.hurt) {
        player.hurt = true;
        player.hurtTimer = 0.8f;
        player.coins = std::max(0, player.coins - 3);
        player.pos = player.spawn;
        player.vel = {0.0f, 0.0f};
        if (audioReady_) audio_.play(AudioSystem::SfxHurt, 0.7f);
      }
    }
  }

  SDL_FRect goalBox {world_.goal.x - 20.0f, world_.goal.y - 60.0f, 40.0f, 60.0f};
  if (intersects(playerBox, goalBox)) {
    if (audioReady_) audio_.play(AudioSystem::SfxGoal, 0.7f);
    advanceLevel();
  }
}

void Game::resetLevel() {
  world_.player.onGround = false;
  world_.player.coyoteTime = 0.0f;
  world_.player.jumpBuffer = 0.0f;
  world_.player.jumpsUsed = 0;
  world_.player.powerTimer = 0.0f;
  world_.player.maxJumps = 1;
  world_.player.hurt = false;
  world_.player.hurtTimer = 0.0f;
  world_.player.animTime = 0.0f;
  loadLevel(levelIndex_, level_, world_);
  if (audioReady_) audio_.setMusic(levelIndex_);
}

void Game::advanceLevel() {
  levelIndex_ = (levelIndex_ + 1) % levelCount();
  resetLevel();
}

void Game::run() {
  const double freq = double(SDL_GetPerformanceFrequency());
  uint64_t last = SDL_GetPerformanceCounter();
  const float step = 1.0f / 60.0f;

  while (running_) {
    handleEvents();

    uint64_t now = SDL_GetPerformanceCounter();
    float dt = float((now - last) / freq);
    last = now;
    accumulator_ += std::min(dt, 0.1f);

    while (accumulator_ >= step) {
      update(step);
      accumulator_ -= step;
    }

    render_.render(world_, level_, accumulator_ / step, levelIndex_, levelCount());
  }
}

} // namespace game
