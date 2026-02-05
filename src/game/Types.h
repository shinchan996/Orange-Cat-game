#pragma once

#include <SDL.h>
#include <array>
#include <cstdint>
#include <vector>
#include <cmath>
#include <algorithm>

namespace game {

struct Vec2 {
  float x = 0.0f;
  float y = 0.0f;
};

inline Vec2 operator+(Vec2 a, Vec2 b) { return {a.x + b.x, a.y + b.y}; }
inline Vec2 operator-(Vec2 a, Vec2 b) { return {a.x - b.x, a.y - b.y}; }
inline Vec2 operator*(Vec2 a, float s) { return {a.x * s, a.y * s}; }
inline Vec2 operator/(Vec2 a, float s) { return {a.x / s, a.y / s}; }
inline Vec2& operator+=(Vec2& a, Vec2 b) { a.x += b.x; a.y += b.y; return a; }
inline Vec2& operator-=(Vec2& a, Vec2 b) { a.x -= b.x; a.y -= b.y; return a; }

inline float clamp(float v, float lo, float hi) {
  return v < lo ? lo : (v > hi ? hi : v);
}

inline float lerp(float a, float b, float t) {
  return a + (b - a) * t;
}

inline float approach(float value, float target, float delta) {
  if (value < target) return std::min(value + delta, target);
  if (value > target) return std::max(value - delta, target);
  return target;
}

inline float sign(float v) {
  return (v > 0.0f) - (v < 0.0f);
}

struct Color {
  uint8_t r = 0;
  uint8_t g = 0;
  uint8_t b = 0;
  uint8_t a = 255;
};

inline uint32_t pack(Color c) {
  return (uint32_t(c.a) << 24) | (uint32_t(c.b) << 16) | (uint32_t(c.g) << 8) | uint32_t(c.r);
}

inline Color blend(Color dst, Color src) {
  float sa = src.a / 255.0f;
  float da = dst.a / 255.0f;
  float outA = sa + da * (1.0f - sa);
  if (outA <= 0.0f) return {0,0,0,0};
  auto blendChannel = [&](uint8_t dc, uint8_t sc) {
    float d = dc / 255.0f;
    float s = sc / 255.0f;
    float out = (s * sa + d * da * (1.0f - sa)) / outA;
    return static_cast<uint8_t>(clamp(out * 255.0f, 0.0f, 255.0f));
  };
  return {
    blendChannel(dst.r, src.r),
    blendChannel(dst.g, src.g),
    blendChannel(dst.b, src.b),
    static_cast<uint8_t>(clamp(outA * 255.0f, 0.0f, 255.0f))
  };
}

} // namespace game
