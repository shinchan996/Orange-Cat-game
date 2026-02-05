#pragma once

#include "Entities.h"
#include <string>

namespace game {

struct Level {
  int width = 0;
  int height = 0;
  int tileSize = 48;
  std::vector<uint8_t> tiles;
  std::string name;

  bool isSolid(int tx, int ty) const;
  bool isPlatform(int tx, int ty) const;
  uint8_t tileAt(int tx, int ty) const;
};

struct LevelList {
  int count = 0;
  int current = 0;
};

void loadLevel(int index, Level& level, World& world);
int levelCount();

} // namespace game
