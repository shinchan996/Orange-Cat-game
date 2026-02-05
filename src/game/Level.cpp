#include "Level.h"
#include <algorithm>

namespace game {

uint8_t Level::tileAt(int tx, int ty) const {
  if (tx < 0 || ty < 0 || tx >= width || ty >= height) return 0;
  return tiles[ty * width + tx];
}

bool Level::isSolid(int tx, int ty) const {
  return tileAt(tx, ty) == 1;
}

bool Level::isPlatform(int tx, int ty) const {
  return tileAt(tx, ty) == 2;
}

static void buildLevel(const std::vector<std::string>& lines, const std::string& name, Level& level, World& world) {
  int width = 0;
  for (const auto& line : lines) width = std::max(width, int(line.size()));
  int height = int(lines.size());
  level.width = width;
  level.height = height;
  level.name = name;
  level.tiles.assign(width * height, 0);
  int tileSize = level.tileSize;

  world.enemies.clear();
  world.coins.clear();
  world.powerUps.clear();
  world.checkpoints.clear();
  world.goal = {float(width * tileSize - tileSize), float((height - 2) * tileSize)};

  for (int y = 0; y < height; ++y) {
    const std::string& line = lines[y];
    for (int x = 0; x < width; ++x) {
      char c = x < int(line.size()) ? line[x] : '.';
      if (c == '#') {
        level.tiles[y * width + x] = 1;
      } else if (c == '-') {
        level.tiles[y * width + x] = 2;
      } else if (c == 'P') {
        world.player.pos = {x * tileSize + (tileSize - world.player.size.x) * 0.5f, y * tileSize + tileSize - world.player.size.y};
        world.player.spawn = world.player.pos;
        world.player.vel = {0.0f, 0.0f};
        world.player.onGround = false;
      } else if (c == 'G') {
        world.goal = {x * tileSize + tileSize * 0.5f, y * tileSize + tileSize * 0.2f};
      } else if (c == 'C') {
        Coin coin;
        coin.pos = {x * tileSize + tileSize * 0.5f, y * tileSize + tileSize * 0.5f};
        world.coins.spawn(coin);
      } else if (c == 'E') {
        Enemy enemy;
        enemy.type = EnemyType::Patrol;
        enemy.pos = {x * tileSize + (tileSize - enemy.size.x) * 0.5f, y * tileSize + tileSize - enemy.size.y};
        enemy.dir = -1;
        world.enemies.spawn(enemy);
      } else if (c == 'D') {
        Enemy enemy;
        enemy.type = EnemyType::Charger;
        enemy.pos = {x * tileSize + (tileSize - enemy.size.x) * 0.5f, y * tileSize + tileSize - enemy.size.y};
        enemy.dir = 1;
        world.enemies.spawn(enemy);
      } else if (c == 'U') {
        PowerUp power;
        power.type = PowerUpType::DoubleJump;
        power.pos = {x * tileSize + tileSize * 0.5f, y * tileSize + tileSize * 0.5f};
        world.powerUps.spawn(power);
      } else if (c == 'K') {
        Checkpoint cp;
        cp.pos = {x * tileSize + tileSize * 0.5f, y * tileSize + tileSize * 0.8f};
        world.checkpoints.spawn(cp);
      }
    }
  }
}

void loadLevel(int index, Level& level, World& world) {
  if (index < 0) index = 0;
  if (index >= levelCount()) index = 0;

  std::vector<std::string> lines;
  std::string name;

  if (index == 0) {
    name = "Cloud Garden";
    lines = {
      "........""........""........""........""........""........",
      "........""...C....""........"".....C..""........""........",
      "........""........""..---...""........""...---..""........",
      "........""........""........""........""........""........",
      "........""..E.....""........""....C...""........""........",
      "........"".....---""........""........"".---....""........",
      "........""........""........""...U....""........""........",
      "........""..C.....""........""....K...""........""........",
      "........""..---...""........""........""...---..""........",
      "........""........"".....D..""........""........""........",
      "........""........""........""........""........""........",
      "....P...""........""........""........""........""...G....",
      "########""####..##""######..""########""####..##""########",
      "########""########""########""########""########""########"
    };
  } else {
    name = "Moonlit Docks";
    lines = {
      "........""........""........""........""........""........",
      "........"".C......""........""....C...""........""........",
      "........""........""..---...""........""....---.""........",
      "........""....E...""........""........""........""..C.....",
      "........""........""........""...U....""........""........",
      "........""..---...""........""....---.""........""........",
      "........""........""........""........""..D.....""........",
      "........""...C....""........""........""....K...""........",
      "........""........""...---..""........""........""........",
      "........""........""........""....---.""........""........",
      "........""........""........""........""........""........",
      "....P...""........""........""........""........""...G....",
      "########""####..##""########""##..####""########""########",
      "########""########""########""########""########""########"
    };
  }

  buildLevel(lines, name, level, world);
}

int levelCount() {
  return 2;
}

} // namespace game
