#include "Assets.h"
#include <algorithm>
#include <cmath>

namespace game {

struct SurfaceView {
  SDL_Surface* surface = nullptr;
  SDL_PixelFormat* format = nullptr;
  uint32_t* pixels = nullptr;
  int pitch = 0;
  int width = 0;
  int height = 0;
};

static SurfaceView view(SDL_Surface* surface) {
  return {surface, surface->format, static_cast<uint32_t*>(surface->pixels), surface->pitch / 4, surface->w, surface->h};
}

static uint32_t toPixel(SDL_PixelFormat* format, Color color) {
  return SDL_MapRGBA(format, color.r, color.g, color.b, color.a);
}

static Color fromPixel(SDL_PixelFormat* format, uint32_t value) {
  Uint8 r, g, b, a;
  SDL_GetRGBA(value, format, &r, &g, &b, &a);
  return {r, g, b, a};
}

static void setPixel(SurfaceView& s, int x, int y, Color color) {
  if (x < 0 || y < 0 || x >= s.width || y >= s.height) return;
  s.pixels[y * s.pitch + x] = toPixel(s.format, color);
}

static void blendPixel(SurfaceView& s, int x, int y, Color color) {
  if (x < 0 || y < 0 || x >= s.width || y >= s.height) return;
  if (color.a == 255) {
    setPixel(s, x, y, color);
    return;
  }
  Color dst = fromPixel(s.format, s.pixels[y * s.pitch + x]);
  Color out = blend(dst, color);
  s.pixels[y * s.pitch + x] = toPixel(s.format, out);
}

static void fillRect(SurfaceView& s, int x, int y, int w, int h, Color color) {
  int x0 = std::max(0, x);
  int y0 = std::max(0, y);
  int x1 = std::min(s.width, x + w);
  int y1 = std::min(s.height, y + h);
  if (color.a == 255) {
    uint32_t pixel = toPixel(s.format, color);
    for (int yy = y0; yy < y1; ++yy) {
      uint32_t* row = s.pixels + yy * s.pitch;
      for (int xx = x0; xx < x1; ++xx) {
        row[xx] = pixel;
      }
    }
  } else {
    for (int yy = y0; yy < y1; ++yy) {
      for (int xx = x0; xx < x1; ++xx) {
        blendPixel(s, xx, yy, color);
      }
    }
  }
}

static void fillVerticalGradient(SurfaceView& s, int x, int y, int w, int h, Color top, Color bottom) {
  int x0 = std::max(0, x);
  int y0 = std::max(0, y);
  int x1 = std::min(s.width, x + w);
  int y1 = std::min(s.height, y + h);
  for (int yy = y0; yy < y1; ++yy) {
    float t = h > 1 ? (yy - y) / float(h - 1) : 0.0f;
    Color c{
      static_cast<uint8_t>(lerp(top.r, bottom.r, t)),
      static_cast<uint8_t>(lerp(top.g, bottom.g, t)),
      static_cast<uint8_t>(lerp(top.b, bottom.b, t)),
      static_cast<uint8_t>(lerp(top.a, bottom.a, t))
    };
    uint32_t pixel = toPixel(s.format, c);
    uint32_t* row = s.pixels + yy * s.pitch;
    for (int xx = x0; xx < x1; ++xx) {
      row[xx] = pixel;
    }
  }
}

static void fillCircle(SurfaceView& s, int cx, int cy, int r, Color color) {
  int x0 = cx - r - 1;
  int y0 = cy - r - 1;
  int x1 = cx + r + 1;
  int y1 = cy + r + 1;
  float rr = float(r);
  for (int y = y0; y <= y1; ++y) {
    for (int x = x0; x <= x1; ++x) {
      float dx = (x + 0.5f) - cx;
      float dy = (y + 0.5f) - cy;
      float d = std::sqrt(dx * dx + dy * dy);
      float edge = rr - d;
      if (edge >= 1.0f) {
        blendPixel(s, x, y, color);
      } else if (edge > 0.0f) {
        Color c = color;
        c.a = static_cast<uint8_t>(color.a * edge);
        blendPixel(s, x, y, c);
      }
    }
  }
}

static void fillEllipse(SurfaceView& s, int cx, int cy, int rx, int ry, Color color) {
  int x0 = cx - rx - 1;
  int y0 = cy - ry - 1;
  int x1 = cx + rx + 1;
  int y1 = cy + ry + 1;
  float frx = float(rx);
  float fry = float(ry);
  for (int y = y0; y <= y1; ++y) {
    for (int x = x0; x <= x1; ++x) {
      float dx = (x + 0.5f) - cx;
      float dy = (y + 0.5f) - cy;
      float v = (dx * dx) / (frx * frx) + (dy * dy) / (fry * fry);
      float edge = 1.0f - v;
      if (edge >= 0.02f) {
        float alpha = std::min(1.0f, edge * 8.0f);
        Color c = color;
        c.a = static_cast<uint8_t>(color.a * alpha);
        blendPixel(s, x, y, c);
      }
    }
  }
}

static void fillRoundedRect(SurfaceView& s, int x, int y, int w, int h, int r, Color color) {
  fillRect(s, x + r, y, w - r * 2, h, color);
  fillRect(s, x, y + r, r, h - r * 2, color);
  fillRect(s, x + w - r, y + r, r, h - r * 2, color);
  fillCircle(s, x + r, y + r, r, color);
  fillCircle(s, x + w - r - 1, y + r, r, color);
  fillCircle(s, x + r, y + h - r - 1, r, color);
  fillCircle(s, x + w - r - 1, y + h - r - 1, r, color);
}

static void fillTriangleUp(SurfaceView& s, int cx, int topY, int width, int height, Color color) {
  float half = width * 0.5f;
  for (int y = 0; y < height; ++y) {
    float t = height > 1 ? y / float(height - 1) : 1.0f;
    int rowWidth = static_cast<int>(half * (1.0f - t) * 2.0f);
    int x0 = cx - rowWidth / 2;
    int yy = topY + y;
    for (int x = x0; x < x0 + rowWidth; ++x) {
      blendPixel(s, x, yy, color);
    }
  }
}

static void drawCat(SurfaceView& s, SDL_Rect area, float phase, bool airborne) {
  Color base{242, 140, 60, 255};
  Color light{250, 190, 120, 255};
  Color dark{210, 105, 40, 255};
  Color highlight{255, 235, 205, 150};
  Color shade{150, 80, 40, 120};
  int x = area.x;
  int y = area.y;
  int w = area.w;
  int h = area.h;
  int bodyW = int(w * 0.56f);
  int bodyH = int(h * 0.38f);
  int bodyX = x + int(w * 0.22f);
  int bodyY = y + int(h * 0.42f);
  int headR = int(h * 0.22f);
  int headCx = x + int(w * 0.48f);
  int headCy = y + int(h * 0.28f);
  float legSwing = std::sin(phase * 6.2831853f);
  int legOffset = airborne ? -2 : int(legSwing * 3.0f);
  int legW = int(w * 0.10f);
  int legH = int(h * 0.16f);
  fillEllipse(s, x + w / 2, y + int(h * 0.78f), int(w * 0.26f), int(h * 0.08f), {0, 0, 0, 48});
  fillRoundedRect(s, bodyX, bodyY, bodyW, bodyH, int(bodyH * 0.4f), base);
  fillRoundedRect(s, bodyX + int(bodyW * 0.1f), bodyY + int(bodyH * 0.1f), int(bodyW * 0.8f), int(bodyH * 0.35f), int(bodyH * 0.2f), light);
  fillEllipse(s, bodyX + int(bodyW * 0.32f), bodyY + int(bodyH * 0.22f), int(bodyW * 0.32f), int(bodyH * 0.24f), highlight);
  fillEllipse(s, bodyX + int(bodyW * 0.68f), bodyY + int(bodyH * 0.68f), int(bodyW * 0.34f), int(bodyH * 0.28f), shade);
  fillCircle(s, headCx, headCy, headR, base);
  fillCircle(s, headCx, headCy + int(headR * 0.35f), int(headR * 0.75f), light);
  fillEllipse(s, headCx - int(headR * 0.22f), headCy - int(headR * 0.22f), int(headR * 0.6f), int(headR * 0.45f), highlight);
  fillEllipse(s, headCx + int(headR * 0.3f), headCy + int(headR * 0.4f), int(headR * 0.55f), int(headR * 0.4f), shade);
  fillTriangleUp(s, headCx - int(headR * 0.6f), headCy - int(headR * 0.9f), int(headR * 0.8f), int(headR * 0.7f), base);
  fillTriangleUp(s, headCx + int(headR * 0.6f), headCy - int(headR * 0.9f), int(headR * 0.8f), int(headR * 0.7f), base);
  fillCircle(s, headCx - int(headR * 0.4f), headCy - int(headR * 0.1f), int(headR * 0.14f), {32, 32, 32, 255});
  fillCircle(s, headCx + int(headR * 0.4f), headCy - int(headR * 0.1f), int(headR * 0.14f), {32, 32, 32, 255});
  fillCircle(s, headCx - int(headR * 0.4f), headCy - int(headR * 0.1f), int(headR * 0.05f), {255, 255, 255, 220});
  fillCircle(s, headCx + int(headR * 0.4f), headCy - int(headR * 0.1f), int(headR * 0.05f), {255, 255, 255, 220});
  fillRect(s, bodyX + int(bodyW * 0.15f), bodyY + bodyH - 2 + legOffset, legW, legH, dark);
  fillRect(s, bodyX + int(bodyW * 0.65f), bodyY + bodyH - 2 - legOffset, legW, legH, dark);
  int tailX = bodyX + bodyW - int(bodyW * 0.05f);
  int tailY = bodyY + int(bodyH * 0.2f);
  fillEllipse(s, tailX + int(w * 0.18f), tailY, int(w * 0.12f), int(h * 0.06f), base);
}

static void drawDog(SurfaceView& s, SDL_Rect area, float phase, bool charge) {
  Color base{146, 95, 64, 255};
  Color light{184, 130, 92, 255};
  Color dark{104, 66, 44, 255};
  int x = area.x;
  int y = area.y;
  int w = area.w;
  int h = area.h;
  int bodyW = int(w * 0.58f);
  int bodyH = int(h * 0.34f);
  int bodyX = x + int(w * 0.18f);
  int bodyY = y + int(h * 0.48f);
  int headR = int(h * 0.20f);
  int headCx = x + int(w * 0.40f);
  int headCy = y + int(h * 0.30f);
  float legSwing = std::sin(phase * 6.2831853f);
  int legOffset = int(legSwing * (charge ? 4.0f : 2.0f));
  fillEllipse(s, x + w / 2, y + int(h * 0.80f), int(w * 0.26f), int(h * 0.08f), {0, 0, 0, 44});
  fillRoundedRect(s, bodyX, bodyY, bodyW, bodyH, int(bodyH * 0.4f), base);
  fillRoundedRect(s, bodyX + int(bodyW * 0.1f), bodyY + int(bodyH * 0.1f), int(bodyW * 0.8f), int(bodyH * 0.35f), int(bodyH * 0.2f), light);
  fillCircle(s, headCx, headCy, headR, base);
  fillCircle(s, headCx + int(headR * 0.35f), headCy + int(headR * 0.2f), int(headR * 0.5f), light);
  fillTriangleUp(s, headCx - int(headR * 0.7f), headCy - int(headR * 0.7f), int(headR * 0.9f), int(headR * 0.8f), dark);
  fillTriangleUp(s, headCx + int(headR * 0.7f), headCy - int(headR * 0.7f), int(headR * 0.9f), int(headR * 0.8f), dark);
  fillCircle(s, headCx - int(headR * 0.35f), headCy - int(headR * 0.05f), int(headR * 0.14f), {28, 28, 28, 255});
  fillCircle(s, headCx + int(headR * 0.35f), headCy - int(headR * 0.05f), int(headR * 0.14f), {28, 28, 28, 255});
  fillRect(s, bodyX + int(bodyW * 0.12f), bodyY + bodyH - 2 + legOffset, int(w * 0.10f), int(h * 0.14f), dark);
  fillRect(s, bodyX + int(bodyW * 0.62f), bodyY + bodyH - 2 - legOffset, int(w * 0.10f), int(h * 0.14f), dark);
}

static void drawTile(SurfaceView& s, SDL_Rect area, bool platform) {
  Color base{120, 91, 70, 255};
  Color top{156, 120, 96, 255};
  int x = area.x;
  int y = area.y;
  int w = area.w;
  int h = area.h;
  fillRect(s, x, y + (platform ? int(h * 0.55f) : 0), w, platform ? int(h * 0.45f) : h, base);
  int topH = platform ? int(h * 0.15f) : int(h * 0.2f);
  fillRect(s, x, y + (platform ? int(h * 0.55f) : 0), w, topH, top);
  fillRect(s, x, y + (platform ? int(h * 0.55f) : 0) + topH, w, int(h * 0.05f), {98, 75, 60, 255});
}

static void drawCheckpoint(SurfaceView& s, SDL_Rect area, bool goal) {
  int x = area.x;
  int y = area.y;
  int w = area.w;
  int h = area.h;
  Color pole{210, 210, 214, 255};
  Color flag{
    static_cast<uint8_t>(goal ? 88 : 255),
    static_cast<uint8_t>(goal ? 190 : 128),
    static_cast<uint8_t>(goal ? 230 : 90),
    255
  };
  int poleW = int(w * 0.08f);
  int poleX = x + int(w * 0.45f);
  fillRect(s, poleX, y + int(h * 0.1f), poleW, int(h * 0.8f), pole);
  fillRoundedRect(s, poleX - int(w * 0.02f), y + int(h * 0.12f), int(w * 0.38f), int(h * 0.22f), int(h * 0.08f), flag);
  fillEllipse(s, poleX + int(w * 0.18f), y + int(h * 0.24f), int(w * 0.16f), int(h * 0.08f), {255, 255, 255, 90});
  fillRect(s, x + int(w * 0.38f), y + int(h * 0.82f), int(w * 0.24f), int(h * 0.08f), {120, 91, 70, 255});
}

static void drawCoin(SurfaceView& s, SDL_Rect area, int frame) {
  int x = area.x;
  int y = area.y;
  int w = area.w;
  int h = area.h;
  int cx = x + w / 2;
  int cy = y + h / 2;
  int rx = int(w * 0.28f);
  int ry = int(h * 0.36f);
  int rxShift = frame == 0 ? rx : (frame == 1 ? int(rx * 0.7f) : (frame == 2 ? int(rx * 0.4f) : int(rx * 0.7f)));
  fillEllipse(s, cx, cy, rxShift, ry, {255, 198, 72, 255});
  fillEllipse(s, cx, cy, int(rxShift * 0.6f), int(ry * 0.6f), {255, 232, 160, 255});
  fillEllipse(s, cx - int(rxShift * 0.2f), cy - int(ry * 0.2f), int(rxShift * 0.2f), int(ry * 0.2f), {255, 255, 255, 180});
}

static void drawPowerUp(SurfaceView& s, SDL_Rect area) {
  int x = area.x;
  int y = area.y;
  int w = area.w;
  int h = area.h;
  int cx = x + w / 2;
  int cy = y + h / 2;
  fillCircle(s, cx, cy, int(h * 0.24f), {120, 210, 255, 255});
  fillCircle(s, cx, cy, int(h * 0.16f), {200, 245, 255, 255});
  fillRect(s, cx - int(w * 0.02f), cy - int(h * 0.24f), int(w * 0.04f), int(h * 0.48f), {255, 255, 255, 200});
  fillRect(s, cx - int(w * 0.24f), cy - int(h * 0.02f), int(w * 0.48f), int(h * 0.04f), {255, 255, 255, 200});
}

static void drawShadow(SurfaceView& s, SDL_Rect area) {
  int x = area.x;
  int y = area.y;
  int w = area.w;
  int h = area.h;
  fillEllipse(s, x + w / 2, y + h / 2, int(w * 0.4f), int(h * 0.2f), {0, 0, 0, 70});
}

static uint32_t lcg(uint32_t& state) {
  state = state * 1664525u + 1013904223u;
  return state;
}

static SDL_Texture* buildBackground(SDL_Renderer* renderer, int w, int h, Color top, Color bottom, Color hill, uint32_t seed) {
  SDL_Surface* surface = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_RGBA32);
  if (!surface) return nullptr;
  SurfaceView s = view(surface);
  fillVerticalGradient(s, 0, 0, w, h, top, bottom);
  int baseY = int(h * 0.72f);
  for (int i = 0; i < 10; ++i) {
    int cx = int(lcg(seed) % w);
    int rx = int(60 + (lcg(seed) % 80));
    int ry = int(20 + (lcg(seed) % 30));
    fillEllipse(s, cx, baseY, rx, ry, hill);
  }
  SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surface);
  SDL_FreeSurface(surface);
  if (tex) SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
  return tex;
}

bool buildAssets(SDL_Renderer* renderer, Assets& assets) {
  const int cell = 64;
  const int atlasW = 512;
  const int atlasH = 512;
  SDL_Surface* surface = SDL_CreateRGBSurfaceWithFormat(0, atlasW, atlasH, 32, SDL_PIXELFORMAT_RGBA32);
  if (!surface) return false;
  SDL_FillRect(surface, nullptr, SDL_MapRGBA(surface->format, 0, 0, 0, 0));
  SurfaceView s = view(surface);

  auto cellRect = [&](int col, int row) {
    return SDL_Rect{col * cell, row * cell, cell, cell};
  };

  assets.atlas.tileSolid = cellRect(0, 0);
  assets.atlas.tilePlatform = cellRect(1, 0);
  assets.atlas.checkpoint = cellRect(2, 0);
  assets.atlas.goal = cellRect(3, 0);
  for (int i = 0; i < 4; ++i) assets.atlas.coin[i] = cellRect(4 + i, 0);

  assets.atlas.catIdle[0] = cellRect(0, 1);
  assets.atlas.catIdle[1] = cellRect(1, 1);
  assets.atlas.catRun[0] = cellRect(2, 1);
  assets.atlas.catRun[1] = cellRect(3, 1);
  assets.atlas.catRun[2] = cellRect(4, 1);
  assets.atlas.catRun[3] = cellRect(5, 1);
  assets.atlas.catJump = cellRect(6, 1);
  assets.atlas.catFall = cellRect(7, 1);

  assets.atlas.dogPatrol[0] = cellRect(0, 2);
  assets.atlas.dogPatrol[1] = cellRect(1, 2);
  assets.atlas.dogCharge[0] = cellRect(2, 2);
  assets.atlas.dogCharge[1] = cellRect(3, 2);
  assets.atlas.powerUp = cellRect(4, 2);
  assets.atlas.shadow = cellRect(5, 2);

  drawTile(s, assets.atlas.tileSolid, false);
  drawTile(s, assets.atlas.tilePlatform, true);
  drawCheckpoint(s, assets.atlas.checkpoint, false);
  drawCheckpoint(s, assets.atlas.goal, true);
  for (int i = 0; i < 4; ++i) drawCoin(s, assets.atlas.coin[i], i);

  drawCat(s, assets.atlas.catIdle[0], 0.0f, false);
  drawCat(s, assets.atlas.catIdle[1], 0.3f, false);
  drawCat(s, assets.atlas.catRun[0], 0.0f, false);
  drawCat(s, assets.atlas.catRun[1], 0.25f, false);
  drawCat(s, assets.atlas.catRun[2], 0.5f, false);
  drawCat(s, assets.atlas.catRun[3], 0.75f, false);
  drawCat(s, assets.atlas.catJump, 0.0f, true);
  drawCat(s, assets.atlas.catFall, 0.6f, true);

  drawDog(s, assets.atlas.dogPatrol[0], 0.0f, false);
  drawDog(s, assets.atlas.dogPatrol[1], 0.5f, false);
  drawDog(s, assets.atlas.dogCharge[0], 0.0f, true);
  drawDog(s, assets.atlas.dogCharge[1], 0.5f, true);
  drawPowerUp(s, assets.atlas.powerUp);
  drawShadow(s, assets.atlas.shadow);

  assets.atlas.texture = SDL_CreateTextureFromSurface(renderer, surface);
  SDL_FreeSurface(surface);
  if (!assets.atlas.texture) return false;
  SDL_SetTextureBlendMode(assets.atlas.texture, SDL_BLENDMODE_BLEND);

  assets.backgrounds[0] = {buildBackground(renderer, 512, 540, {188, 226, 255, 255}, {140, 198, 248, 255}, {160, 208, 240, 255}, 12u), 512, 540, 0.2f};
  assets.backgrounds[1] = {buildBackground(renderer, 640, 540, {170, 214, 248, 255}, {120, 178, 232, 255}, {130, 170, 210, 255}, 52u), 640, 540, 0.4f};
  assets.backgrounds[2] = {buildBackground(renderer, 720, 540, {150, 200, 236, 255}, {110, 168, 220, 255}, {120, 150, 190, 255}, 84u), 720, 540, 0.65f};

  for (const auto& layer : assets.backgrounds) {
    if (!layer.texture) return false;
  }
  return true;
}

void destroyAssets(Assets& assets) {
  if (assets.atlas.texture) {
    SDL_DestroyTexture(assets.atlas.texture);
    assets.atlas.texture = nullptr;
  }
  for (auto& layer : assets.backgrounds) {
    if (layer.texture) {
      SDL_DestroyTexture(layer.texture);
      layer.texture = nullptr;
    }
  }
}

} // namespace game
