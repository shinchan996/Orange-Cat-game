#include "Systems.h"
#include <algorithm>
#include <cmath>

namespace game {

static SDL_FRect makeRect(Vec2 pos, Vec2 size) {
  return SDL_FRect{pos.x, pos.y, size.x, size.y};
}

static bool intersects(const SDL_FRect& a, const SDL_FRect& b) {
  return !(a.x + a.w <= b.x || b.x + b.w <= a.x || a.y + a.h <= b.y || b.y + b.h <= a.y);
}

void PhysicsSystem::update(World& world, const Level& level, const InputState& input, float dt) {
  Player& player = world.player;

  player.justJumped = false;

  const float gravity = 2600.0f;
  const float maxFall = 1300.0f;
  const float accelGround = 9000.0f;
  const float accelAir = 6000.0f;
  const float frictionGround = 9000.0f;
  const float frictionAir = 1400.0f;
  const float maxSpeed = 340.0f;
  const float jumpSpeed = 820.0f;
  const float coyoteMax = 0.12f;
  const float bufferMax = 0.14f;
  const float jumpHoldGravity = 0.85f;
  const float jumpCutGravity = 2.2f;
  const float fallGravity = 1.15f;

  player.coyoteTime = player.onGround ? coyoteMax : std::max(0.0f, player.coyoteTime - dt);
  player.jumpBuffer = input.jumpPressed ? bufferMax : std::max(0.0f, player.jumpBuffer - dt);
  if (player.onGround) player.jumpsUsed = 0;

  int moveDir = (input.right ? 1 : 0) - (input.left ? 1 : 0);
  if (moveDir != 0) {
    float accel = player.onGround ? accelGround : accelAir;
    player.vel.x = approach(player.vel.x, moveDir * maxSpeed, accel * dt);
    player.facing = moveDir;
  } else {
    float friction = player.onGround ? frictionGround : frictionAir;
    player.vel.x = approach(player.vel.x, 0.0f, friction * dt);
  }

  bool wantsJump = player.jumpBuffer > 0.0f;
  bool canJump = player.onGround || player.coyoteTime > 0.0f || player.jumpsUsed < player.maxJumps;
  if (wantsJump && canJump) {
    player.vel.y = -jumpSpeed;
    player.jumpBuffer = 0.0f;
    player.coyoteTime = 0.0f;
    player.jumpsUsed++;
    player.justJumped = true;
  }

  float gravityScale = 1.0f;
  if (player.vel.y < 0.0f) {
    gravityScale = input.jumpHeld ? jumpHoldGravity : jumpCutGravity;
  } else if (player.vel.y > 0.0f) {
    gravityScale = fallGravity;
  }
  player.vel.y = clamp(player.vel.y + gravity * gravityScale * dt, -maxFall, maxFall);
  moveEntity(player.pos, player.vel, player.size, level, dt, true, player.onGround);

  if (player.onGround) player.jumpsUsed = 0;

  if (player.powerTimer > 0.0f) {
    player.powerTimer = std::max(0.0f, player.powerTimer - dt);
    if (player.powerTimer <= 0.0f) player.maxJumps = 1;
  }

  if (player.hurtTimer > 0.0f) {
    player.hurtTimer = std::max(0.0f, player.hurtTimer - dt);
    if (player.hurtTimer <= 0.0f) player.hurt = false;
  }

  for (auto& enemy : world.enemies.items) {
    if (!enemy.active) continue;
    enemy.vel.y = clamp(enemy.vel.y + gravity * dt, -maxFall, maxFall);
    moveEntity(enemy.pos, enemy.vel, enemy.size, level, dt, true, enemy.onGround);
  }
}

void PhysicsSystem::moveEntity(Vec2& pos, Vec2& vel, Vec2 size, const Level& level, float dt, bool usePlatforms, bool& onGround) {
  onGround = false;
  int tileSize = level.tileSize;

  Vec2 next = {pos.x + vel.x * dt, pos.y};
  SDL_FRect box = makeRect(next, size);
  if (vel.x > 0.0f) {
    int tx = int((box.x + box.w - 1) / tileSize);
    int y0 = int(box.y / tileSize);
    int y1 = int((box.y + box.h - 1) / tileSize);
    for (int ty = y0; ty <= y1; ++ty) {
      uint8_t t = level.tileAt(tx, ty);
      if (t == 1 || (usePlatforms && t == 2)) {
        box.x = tx * tileSize - box.w;
        vel.x = 0.0f;
        break;
      }
    }
  } else if (vel.x < 0.0f) {
    int tx = int(box.x / tileSize);
    int y0 = int(box.y / tileSize);
    int y1 = int((box.y + box.h - 1) / tileSize);
    for (int ty = y0; ty <= y1; ++ty) {
      uint8_t t = level.tileAt(tx, ty);
      if (t == 1 || (usePlatforms && t == 2)) {
        box.x = (tx + 1) * tileSize;
        vel.x = 0.0f;
        break;
      }
    }
  }
  pos.x = box.x;

  float prevBottom = pos.y + size.y;
  next = {pos.x, pos.y + vel.y * dt};
  box = makeRect(next, size);

  if (vel.y > 0.0f) {
    int ty = int((box.y + box.h - 1) / tileSize);
    int x0 = int(box.x / tileSize);
    int x1 = int((box.x + box.w - 1) / tileSize);
    for (int tx = x0; tx <= x1; ++tx) {
      uint8_t t = level.tileAt(tx, ty);
      if (t == 1 || (usePlatforms && t == 2)) {
        float tileTop = ty * tileSize;
        if (t == 2 && prevBottom > tileTop + 4.0f) continue;
        box.y = tileTop - box.h;
        vel.y = 0.0f;
        onGround = true;
        break;
      }
    }
  } else if (vel.y < 0.0f) {
    int ty = int(box.y / tileSize);
    int x0 = int(box.x / tileSize);
    int x1 = int((box.x + box.w - 1) / tileSize);
    for (int tx = x0; tx <= x1; ++tx) {
      uint8_t t = level.tileAt(tx, ty);
      if (t == 1) {
        box.y = (ty + 1) * tileSize;
        vel.y = 0.0f;
        break;
      }
    }
  }

  pos.y = box.y;
}

void AISystem::update(World& world, const Level& level, float dt) {
  Player& player = world.player;
  for (auto& enemy : world.enemies.items) {
    if (!enemy.active) continue;
    enemy.stateTimer = std::max(0.0f, enemy.stateTimer - dt);

    float speed = 90.0f;
    if (enemy.type == EnemyType::Charger) {
      float dx = (player.pos.x + player.size.x * 0.5f) - (enemy.pos.x + enemy.size.x * 0.5f);
      float dy = std::abs((player.pos.y + player.size.y * 0.5f) - (enemy.pos.y + enemy.size.y * 0.5f));
      if (enemy.stateTimer <= 0.0f && std::abs(dx) < 260.0f && dy < 80.0f) {
        enemy.dir = dx >= 0.0f ? 1 : -1;
        enemy.stateTimer = 0.6f;
      }
      speed = enemy.stateTimer > 0.0f ? 260.0f : 70.0f;
    }

    enemy.vel.x = speed * enemy.dir;

    if (enemy.onGround) {
      int tileSize = level.tileSize;
      float probeX = enemy.dir > 0 ? enemy.pos.x + enemy.size.x + 4.0f : enemy.pos.x - 4.0f;
      float probeY = enemy.pos.y + enemy.size.y + 2.0f;
      int tx = int(probeX / tileSize);
      int ty = int(probeY / tileSize);
      if (!level.isSolid(tx, ty) && !level.isPlatform(tx, ty)) {
        enemy.dir *= -1;
      }
      int wallTx = int((enemy.dir > 0 ? enemy.pos.x + enemy.size.x + 2.0f : enemy.pos.x - 2.0f) / tileSize);
      int y0 = int(enemy.pos.y / tileSize);
      int y1 = int((enemy.pos.y + enemy.size.y - 1) / tileSize);
      for (int wy = y0; wy <= y1; ++wy) {
        if (level.isSolid(wallTx, wy)) {
          enemy.dir *= -1;
          break;
        }
      }
    }
  }
}

bool RenderSystem::init(SDL_Renderer* renderer, Assets* assets, int logicalW, int logicalH) {
  renderer_ = renderer;
  assets_ = assets;
  logicalW_ = logicalW;
  logicalH_ = logicalH;
  return renderer_ && assets_;
}

void RenderSystem::shutdown() {
  renderer_ = nullptr;
  assets_ = nullptr;
}

void RenderSystem::updateCamera(const Player& player, const Level& level) {
  float targetX = player.pos.x + player.size.x * 0.5f - logicalW_ * 0.5f;
  float maxX = std::max(0.0f, level.width * level.tileSize - float(logicalW_));
  cameraX_ = clamp(targetX, 0.0f, maxX);
  float targetY = player.pos.y + player.size.y * 0.5f - logicalH_ * 0.55f;
  float maxY = std::max(0.0f, level.height * level.tileSize - float(logicalH_));
  cameraY_ = clamp(targetY, 0.0f, maxY);
}

void RenderSystem::drawBackground() {
  SDL_SetRenderDrawColor(renderer_, 180, 220, 255, 255);
  SDL_RenderClear(renderer_);
  for (const auto& layer : assets_->backgrounds) {
    if (!layer.texture) continue;
    float offset = std::fmod(-cameraX_ * layer.speed, float(layer.width));
    if (offset > 0) offset -= layer.width;
    for (float x = offset; x < logicalW_; x += layer.width) {
      SDL_FRect dst {x, 0.0f, float(layer.width), float(layer.height)};
      SDL_RenderCopyF(renderer_, layer.texture, nullptr, &dst);
    }
  }
}

void RenderSystem::drawLevel(const Level& level) {
  int tileSize = level.tileSize;
  int startX = std::max(0, int(cameraX_ / tileSize) - 1);
  int endX = std::min(level.width - 1, int((cameraX_ + logicalW_) / tileSize) + 1);
  for (int y = 0; y < level.height; ++y) {
    for (int x = startX; x <= endX; ++x) {
      uint8_t tile = level.tileAt(x, y);
      if (tile == 0) continue;
      SDL_Rect src = tile == 1 ? assets_->atlas.tileSolid : assets_->atlas.tilePlatform;
      SDL_FRect dst {x * tileSize - cameraX_, y * tileSize - cameraY_, float(tileSize), float(tileSize)};
      SDL_RenderCopyF(renderer_, assets_->atlas.texture, &src, &dst);
    }
  }
}

void RenderSystem::drawEntitySprite(const SDL_Rect& src, SDL_FRect dst, bool flip) {
  SDL_RenderCopyExF(renderer_, assets_->atlas.texture, &src, &dst, 0.0, nullptr, flip ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
}

void RenderSystem::drawPlayer(const Player& player) {
  SDL_FRect dst {player.pos.x - cameraX_, player.pos.y - cameraY_, player.size.x, player.size.y};
  bool flip = player.facing < 0;
  const SDL_Rect* src = &assets_->atlas.catIdle[0];
  if (!player.onGround) {
    src = player.vel.y < 0 ? &assets_->atlas.catJump : &assets_->atlas.catFall;
  } else if (std::abs(player.vel.x) > 30.0f) {
    int frame = int(player.animTime * 10.0f) % 4;
    src = &assets_->atlas.catRun[frame];
  } else {
    int frame = int(player.animTime * 2.0f) % 2;
    src = &assets_->atlas.catIdle[frame];
  }
  SDL_FRect shadowDst {dst.x + dst.w * 0.1f, dst.y + dst.h * 0.78f, dst.w * 0.8f, dst.h * 0.3f};
  SDL_RenderCopyF(renderer_, assets_->atlas.texture, &assets_->atlas.shadow, &shadowDst);
  drawEntitySprite(*src, dst, flip);
}

void RenderSystem::drawEnemy(const Enemy& enemy) {
  SDL_FRect dst {enemy.pos.x - cameraX_, enemy.pos.y - cameraY_, enemy.size.x, enemy.size.y};
  bool flip = enemy.dir < 0;
  const SDL_Rect* src = &assets_->atlas.dogPatrol[0];
  if (enemy.type == EnemyType::Charger && enemy.stateTimer > 0.0f) {
    int frame = int(enemy.animTime * 8.0f) % 2;
    src = &assets_->atlas.dogCharge[frame];
  } else {
    int frame = int(enemy.animTime * 6.0f) % 2;
    src = &assets_->atlas.dogPatrol[frame];
  }
  SDL_FRect shadowDst {dst.x + dst.w * 0.1f, dst.y + dst.h * 0.78f, dst.w * 0.8f, dst.h * 0.3f};
  SDL_RenderCopyF(renderer_, assets_->atlas.texture, &assets_->atlas.shadow, &shadowDst);
  drawEntitySprite(*src, dst, flip);
}

void RenderSystem::drawCoin(const Coin& coin, float t) {
  int frame = int(t * 8.0f) % 4;
  SDL_FRect dst {coin.pos.x - cameraX_ - 18.0f, coin.pos.y - cameraY_ - 18.0f + std::sin(coin.bob) * 4.0f, 36.0f, 36.0f};
  SDL_RenderCopyF(renderer_, assets_->atlas.texture, &assets_->atlas.coin[frame], &dst);
}

void RenderSystem::drawPowerUp(const PowerUp& powerUp, float t) {
  SDL_FRect dst {powerUp.pos.x - cameraX_ - 20.0f, powerUp.pos.y - cameraY_ - 20.0f + std::sin(powerUp.bob) * 4.0f, 40.0f, 40.0f};
  SDL_RenderCopyF(renderer_, assets_->atlas.texture, &assets_->atlas.powerUp, &dst);
}

void RenderSystem::drawCheckpoint(const Checkpoint& checkpoint) {
  SDL_FRect dst {checkpoint.pos.x - cameraX_ - 20.0f, checkpoint.pos.y - cameraY_ - 52.0f, 40.0f, 64.0f};
  SDL_RenderCopyF(renderer_, assets_->atlas.texture, &assets_->atlas.checkpoint, &dst);
}

void RenderSystem::drawGoal(const Vec2& goal) {
  SDL_FRect dst {goal.x - cameraX_ - 24.0f, goal.y - cameraY_ - 64.0f, 48.0f, 72.0f};
  SDL_RenderCopyF(renderer_, assets_->atlas.texture, &assets_->atlas.goal, &dst);
}

void RenderSystem::drawDigit(int digit, int x, int y, int size, Color color) {
  static const int segs[10][7] = {
    {1,1,1,0,1,1,1},
    {0,0,1,0,0,1,0},
    {1,0,1,1,1,0,1},
    {1,0,1,1,0,1,1},
    {0,1,1,1,0,1,0},
    {1,1,0,1,0,1,1},
    {1,1,0,1,1,1,1},
    {1,0,1,0,0,1,0},
    {1,1,1,1,1,1,1},
    {1,1,1,1,0,1,1}
  };
  SDL_SetRenderDrawColor(renderer_, color.r, color.g, color.b, color.a);
  int w = size;
  int h = int(size * 1.6f);
  int t = std::max(2, size / 5);
  SDL_Rect top {x + t, y, w - 2 * t, t};
  SDL_Rect mid {x + t, y + h / 2 - t / 2, w - 2 * t, t};
  SDL_Rect bot {x + t, y + h - t, w - 2 * t, t};
  SDL_Rect ul {x, y + t, t, h / 2 - t};
  SDL_Rect ur {x + w - t, y + t, t, h / 2 - t};
  SDL_Rect ll {x, y + h / 2, t, h / 2 - t};
  SDL_Rect lr {x + w - t, y + h / 2, t, h / 2 - t};
  if (segs[digit][0]) SDL_RenderFillRect(renderer_, &top);
  if (segs[digit][1]) SDL_RenderFillRect(renderer_, &ul);
  if (segs[digit][2]) SDL_RenderFillRect(renderer_, &ur);
  if (segs[digit][3]) SDL_RenderFillRect(renderer_, &mid);
  if (segs[digit][4]) SDL_RenderFillRect(renderer_, &ll);
  if (segs[digit][5]) SDL_RenderFillRect(renderer_, &lr);
  if (segs[digit][6]) SDL_RenderFillRect(renderer_, &bot);
}

void RenderSystem::drawHUD(const Player& player, int levelIndex, int levelCount) {
  SDL_FRect coinDst {12.0f, 10.0f, 32.0f, 32.0f};
  int frame = int(SDL_GetTicks() / 120) % 4;
  SDL_RenderCopyF(renderer_, assets_->atlas.texture, &assets_->atlas.coin[frame], &coinDst);
  int value = std::max(0, player.coins);
  int x = 52;
  int size = 16;
  if (value == 0) {
    drawDigit(0, x, 14, size, {255, 255, 255, 230});
    x += size + 4;
  } else {
    int digits[10];
    int count = 0;
    while (value > 0 && count < 10) {
      digits[count++] = value % 10;
      value /= 10;
    }
    for (int i = count - 1; i >= 0; --i) {
      drawDigit(digits[i], x, 14, size, {255, 255, 255, 230});
      x += size + 4;
    }
  }
  int levelNumber = levelIndex + 1;
  drawDigit(levelNumber / 10, logicalW_ - 52, 14, size, {255, 255, 255, 200});
  drawDigit(levelNumber % 10, logicalW_ - 32, 14, size, {255, 255, 255, 200});
  if (levelCount < 10) {
    drawDigit(levelCount, logicalW_ - 16, 34, size / 2, {255, 255, 255, 180});
  }
}

void RenderSystem::render(const World& world, const Level& level, float alpha, int levelIndex, int levelCount) {
  updateCamera(world.player, level);
  float t = world.player.animTime + alpha * 0.016f;
  drawBackground();
  drawLevel(level);

  for (const auto& checkpoint : world.checkpoints.items) {
    if (checkpoint.active) drawCheckpoint(checkpoint);
  }
  drawGoal(world.goal);
  for (const auto& coin : world.coins.items) {
    if (coin.active) drawCoin(coin, t);
  }
  for (const auto& powerUp : world.powerUps.items) {
    if (powerUp.active) drawPowerUp(powerUp, t);
  }
  for (const auto& enemy : world.enemies.items) {
    if (enemy.active) drawEnemy(enemy);
  }
  drawPlayer(world.player);
  drawHUD(world.player, levelIndex, levelCount);
  SDL_RenderPresent(renderer_);
}

} // namespace game
