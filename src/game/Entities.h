#pragma once

#include "Types.h"

namespace game {

constexpr int kMaxEnemies = 24;
constexpr int kMaxCoins = 128;
constexpr int kMaxPowerUps = 12;
constexpr int kMaxCheckpoints = 8;

enum class EnemyType : uint8_t { Patrol, Charger };
enum class PowerUpType : uint8_t { DoubleJump, SpeedBoost };

struct Player {
  Vec2 pos;
  Vec2 vel;
  Vec2 size {44.0f, 52.0f};
  int facing = 1;
  bool onGround = false;
  float coyoteTime = 0.0f;
  float jumpBuffer = 0.0f;
  float animTime = 0.0f;
  bool justJumped = false;
  int coins = 0;
  int health = 3;
  int maxJumps = 1;
  int jumpsUsed = 0;
  float powerTimer = 0.0f;
  bool hurt = false;
  float hurtTimer = 0.0f;
  Vec2 spawn;
};

struct Enemy {
  bool active = false;
  EnemyType type = EnemyType::Patrol;
  Vec2 pos;
  Vec2 vel;
  Vec2 size {46.0f, 42.0f};
  int dir = -1;
  bool onGround = false;
  float stateTimer = 0.0f;
  float animTime = 0.0f;
};

struct Coin {
  bool active = false;
  Vec2 pos;
  float bob = 0.0f;
};

struct PowerUp {
  bool active = false;
  PowerUpType type = PowerUpType::DoubleJump;
  Vec2 pos;
  float bob = 0.0f;
};

struct Checkpoint {
  bool active = false;
  Vec2 pos;
  bool reached = false;
};

template <typename T, size_t N>
struct Pool {
  std::array<T, N> items;
  int spawn(const T& value) {
    for (size_t i = 0; i < N; ++i) {
      if (!items[i].active) {
        items[i] = value;
        items[i].active = true;
        return static_cast<int>(i);
      }
    }
    return -1;
  }
  void clear() {
    for (auto& item : items) {
      item.active = false;
    }
  }
};

struct World {
  Player player;
  Pool<Enemy, kMaxEnemies> enemies;
  Pool<Coin, kMaxCoins> coins;
  Pool<PowerUp, kMaxPowerUps> powerUps;
  Pool<Checkpoint, kMaxCheckpoints> checkpoints;
  Vec2 goal;
};

} // namespace game
