#pragma once

#include "Types.h"

namespace game {

struct SpriteAtlas {
  SDL_Texture* texture = nullptr;
  SDL_Rect tileSolid{};
  SDL_Rect tilePlatform{};
  SDL_Rect checkpoint{};
  SDL_Rect goal{};
  std::array<SDL_Rect, 4> coin{};
  std::array<SDL_Rect, 2> catIdle{};
  std::array<SDL_Rect, 4> catRun{};
  SDL_Rect catJump{};
  SDL_Rect catFall{};
  std::array<SDL_Rect, 2> dogPatrol{};
  std::array<SDL_Rect, 2> dogCharge{};
  SDL_Rect powerUp{};
  SDL_Rect shadow{};
};

struct BackgroundLayer {
  SDL_Texture* texture = nullptr;
  int width = 0;
  int height = 0;
  float speed = 0.0f;
};

struct Assets {
  SpriteAtlas atlas;
  std::array<BackgroundLayer, 3> backgrounds;
};

bool buildAssets(SDL_Renderer* renderer, Assets& assets);
void destroyAssets(Assets& assets);

} // namespace game
