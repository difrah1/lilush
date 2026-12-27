// Lilush: eyes only. Original artwork, 240x135.
#pragma once
#include <cmath>
#include <cstdint>
#include <algorithm>
namespace lilush {
enum Mood { IDLE = 0, LISTEN = 1, THINK = 2, SPEAK = 3, OOPS = 4, OFFLINE = 5, SLEEP = 6 };
struct Rgb { float r, g, b; };
inline Rgb mix(Rgb a, Rgb b, float t) {
  t = t < 0 ? 0 : t > 1 ? 1 : t;
  return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t};
}
inline float clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
// One look per set of eyes. pupil: 0 round, 1 slit, 2 heart. robot: glowing shapes instead of eyeballs.
struct Look { Rgb iris_top, iris_low, ring, skin_top, skin_low, under, lash; int pupil; bool lashes, robot; };
static constexpr Look LOOKS[] = {
    {{255, 122, 178}, {116, 56, 214}, {66, 22, 120}, {150, 92, 206}, {244, 132, 178}, {205, 104, 170}, {255, 150, 205}, 0, true, false},
    {{120, 216, 255}, {24, 92, 214}, {10, 40, 120}, {206, 150, 122}, {240, 190, 160}, {226, 168, 140}, {92, 52, 60}, 0, true, false},
    {{214, 240, 96}, {52, 168, 84}, {18, 84, 60}, {232, 140, 60}, {250, 186, 104}, {240, 160, 84}, {255, 214, 150}, 1, false, false},
    {{255, 92, 120}, {196, 20, 84}, {110, 6, 54}, {250, 160, 190}, {255, 196, 214}, {250, 170, 196}, {255, 120, 160}, 2, true, false},
    {{96, 240, 255}, {40, 150, 255}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, 0, false, true},
};
static constexpr int LOOK_COUNT = 5;
struct Pose {
  float open[2] = {1, 1};
  float smile = 0;
  float tilt = 0;
  float x[2] = {0, 0}, y = 0;
  float pupil = 1;
  float bob = 0;
};
class Face {
 public:
  void step(int mood, uint32_t ms) {
    float t = ms / 1000.0f;
    Pose g;
    if (mood != mood_) { mood_ = mood; since_ = ms; trick_end_ = 0; }
    float in = (ms - since_) / 1000.0f;
    switch (mood) {
      case LISTEN:
        g.open[0] = g.open[1] = 1.06f; g.pupil = 1.22f + 0.07f * sinf(t * 5); g.y = -0.05f;
        break;
      case THINK:
        g.open[0] = 0.92f; g.open[1] = 0.72f; g.y = -0.62f; g.x[0] = g.x[1] = 0.62f * sinf(t * 1.7f); g.pupil = 0.88f; g.tilt = 0.25f;
        break;
      case SPEAK:
        g.open[0] = g.open[1] = 0.93f; g.smile = 0.42f + 0.16f * sinf(t * 9); g.tilt = 0.15f; g.bob = -7 + 2.2f * sinf(t * 7);
        g.x[0] = g.x[1] = 0.18f * sinf(t * 1.9f); g.pupil = 1.05f;
        break;
      case OOPS:
        g.open[0] = 1.05f; g.open[1] = 0.62f; g.x[0] = 0.7f; g.x[1] = -0.7f; g.y = 0.15f; g.pupil = 0.72f;
        break;
      case OFFLINE:
        g.open[0] = g.open[1] = 0.6f; g.tilt = -0.75f; g.y = 0.42f; g.pupil = 1.05f; g.x[0] = g.x[1] = 0.25f * sinf(t * 0.8f);
        break;
      case SLEEP:
        g.open[0] = g.open[1] = 0.03f; g.bob = 2.2f * sinf(t * 1.5f);
        if (fmodf(in, 19.0f) > 17.6f) g.open[0] = 0.4f;
        break;
      default: idle(g, ms); break;
    }
    if (mood != SLEEP) {
      if (ms > next_blink_) { blink_at_ = ms; next_blink_ = ms + 1800 + rnd() % 3600; if (rnd() % 5 == 0) next_blink_ = ms + 330; }
      float b = (ms - blink_at_) / 1000.0f;
      if (blink_at_ && b < 0.22f) { float k = 1 - sinf(b / 0.22f * 3.14159f); for (float &o : g.open) o *= k; }
    }
    float dt = last_ ? std::min(0.2f, (ms - last_) / 1000.0f) : 0.2f;
    last_ = ms;
    auto go = [dt](float &a, float b, float speed) { a += (b - a) * (1 - expf(-dt * speed)); };
    for (int i = 0; i < 2; i++) { go(p.open[i], g.open[i], 32); go(p.x[i], g.x[i], 13); }
    go(p.y, g.y, 13); go(p.smile, g.smile, 20); go(p.tilt, g.tilt, 10); go(p.pupil, g.pupil, 12); go(p.bob, g.bob, 20);
  }
  void set_look(int n) { look_ = n >= 0 && n < LOOK_COUNT ? n : 0; }
  template<typename F> void draw(F f, int mood, uint32_t ms) const {
    if (LOOKS[look_].robot) { this->robot(f, mood, ms); return; }
    for (int e = 0; e < 2; e++) {
      const int x0 = e ? 120 : 0;
      const float cx = e ? 170.0f : 70.0f, cy = 69.0f + p.bob, side = e ? 1.0f : -1.0f;
      float lids[120], lb[3];
      for (int i = 0; i < 120; i++) { float u = (x0 + i + 0.5f - cx) * side / A; lids[i] = lid(e, u < -1 ? -1 : u > 1 ? 1 : u, cy); }
      for (int i = 0; i < 3; i++) lb[i] = lid(e, LU[i], cy);
      const float lash_low = std::max(lb[0], std::max(lb[1], lb[2])) + 14.0f;
      const bool plain = p.open[e] > 0.36f;
      for (int y = std::max(0, int(cy - B - 17)); y < std::min(135, int(cy + B + 3)); y++)
        for (int x = x0; x < x0 + 120; x++) {
          const float qx = (x + 0.5f - cx) / A, qy = (y + 0.5f - cy) / B, q = qx * qx + qy * qy;
          if (q > 1.03f && (qx * side < 0.2f || q > 2.2f || y > lash_low)) continue;
          // Plain eye white: nothing to blend, so skip the full shading
          if (q < 0.36f && plain && y + 0.5f - lids[x - x0] > 10.0f) {
            const float ix = x + 0.5f - cx - p.x[e] * 17.0f, iy = y + 0.5f - cy - p.y * 19.0f - 2;
            const float uc = qx, cheek = cy + B - p.smile * B * 1.25f * (1 - 0.42f * uc * uc);
            if (ix * ix + iy * iy > 652.0f && cheek - y > 1.0f) { f(x, y, 255, 252, 250); continue; }
          }
          Rgb c;
          if (!pixel(e, x + 0.5f, y + 0.5f, mood, ms, cx, cy, side, q, lids[x - x0], lb, c)) continue;
          f(x, y, (uint8_t) c.r, (uint8_t) c.g, (uint8_t) c.b);
        }
    }
  }
  static constexpr Rgb BG{24, 12, 34};
 protected:
  // Glowing rounded shapes: height follows the lids, a smile bends them, and the gaze moves the whole shape
  template<typename F> void robot(F f, int mood, uint32_t ms) const {
    const Look &k = LOOKS[look_];
    for (int e = 0; e < 2; e++) {
      const int x0 = e ? 120 : 0;
      const float side = e ? 1.0f : -1.0f, cx = (e ? 170.0f : 70.0f) + p.x[e] * 13, cy = 66.0f + p.bob + p.y * 13;
      const float hw = 33.0f * (0.92f + 0.08f * p.pupil), hh = std::max(3.5f, 36.0f * p.open[e]), rad = std::min(18.0f, hh);
      const float pulse = mood == LISTEN ? 0.5f + 0.5f * sinf(ms / 1000.0f * 7) : 0;
      for (int y = std::max(0, int(cy - hh - 26)); y < std::min(135, int(cy + hh + 14)); y++)
        for (int x = x0; x < x0 + 120; x++) {
          const float dx = x + 0.5f - cx, u = dx / hw, bend = p.smile * 26.0f * (1 - u * u), dy = y + 0.5f - cy;
          const float ax = fabsf(dx) - (hw - rad), ay = fabsf(dy) - (hh - rad);
          const float ox = std::max(ax, 0.0f), oy = std::max(ay, 0.0f);
          float d = sqrtf(ox * ox + oy * oy) + std::min(std::max(ax, ay), 0.0f) - rad;
          d = std::max(d, p.tilt * u * side * -11.0f - (dy + hh) * 1.0f);        // slanted brow
          if (p.smile > 0.05f) d = std::max(d, dy - (hh - bend * 1.5f));           // cheek pushes up in a smile
          const float glow = clamp01(1 - d / (11.0f + 4 * pulse));
          if (d > 0.5f && glow <= 0) continue;
          Rgb c = mix(BG, k.iris_low, glow * glow * (0.42f + 0.25f * pulse));
          const Rgb body = mix(k.iris_top, k.iris_low, clamp01((dy + hh) / (2 * hh)));
          c = mix(c, mix(body, {255, 255, 255}, clamp01(-d / 60.0f) * 0.5f), clamp01(0.5f - d));
          f(x, y, (uint8_t) c.r, (uint8_t) c.g, (uint8_t) c.b);
        }
    }
  }
  uint32_t rnd() { seed_ ^= seed_ << 13; seed_ ^= seed_ >> 17; seed_ ^= seed_ << 5; return seed_; }
  void idle(Pose &g, uint32_t ms) {
    if (ms > next_look_) {
      next_look_ = ms + 900 + rnd() % 2400;
      lx_ = (int(rnd() % 200) - 100) / 135.0f; ly_ = (int(rnd() % 200) - 100) / 230.0f;
      if (rnd() % 3 == 0) lx_ = ly_ = 0;
    }
    g.x[0] = g.x[1] = lx_; g.y = ly_;
    if (!trick_end_) trick_end_ = ms + 5000 + rnd() % 6000, trick_ = 0;
    if (ms > trick_end_) { trick_ = trick_ ? 0 : 1 + rnd() % 4; trick_at_ = ms; trick_end_ = ms + (trick_ ? 1500 : 6000 + rnd() % 9000); }
    float k = (ms - trick_at_) / 1500.0f;
    switch (trick_) {
      case 1: g.x[0] = 0.85f; g.x[1] = -0.85f; g.y = 0.1f; break;
      case 2: g.x[0] = g.x[1] = 0.75f * cosf(k * 6.283f - 1.57f); g.y = 0.62f * -sinf(k * 3.14159f); break;
      case 3: g.open[1] = 0.02f; g.smile = 0.35f; g.tilt = 0.3f; g.x[0] = g.x[1] = 0; g.y = 0; break;
      case 4: g.open[0] = g.open[1] = 0.5f; g.tilt = 0.55f; g.x[0] = g.x[1] = k < .5f ? -0.85f : 0.85f; g.y = 0; break;
      default: break;
    }
  }
  static float seg(float px, float py, float ax, float ay, float bx, float by) {
    float dx = bx - ax, dy = by - ay, h = clamp01(((px - ax) * dx + (py - ay) * dy) / (dx * dx + dy * dy));
    float qx = px - ax - dx * h, qy = py - ay - dy * h;
    return sqrtf(qx * qx + qy * qy) + h * 1.1f;
  }
  float lid(int e, float u, float cy) const {
    float o = p.open[e], curve = sqrtf(std::max(0.0f, 1 - u * u * 0.96f));
    float top = cy - B * curve, bottom = cy + B * 0.62f * curve;
    float y = bottom + (top - bottom) * o;
    return y - p.tilt * u * 15.0f * clamp01(o * 1.4f) * (o < 1 ? 1 : 0.6f);
  }
  float pupil(int kind, float x, float y, float d) const {
    const float r = 11.5f * p.pupil;
    if (kind == 1) { const float w = r * 0.42f, h = r * 1.65f, q = sqrtf(x * x / (w * w) + y * y / (h * h)); return clamp01((1 - q) * w + 0.5f); }
    if (kind == 2) {
      // A square standing on its corner with a circle on each upper side
      const float D = r * 0.84f, a = fabsf(x), b = y - r * 0.22f, cx = a - D / 2, cy = b + D / 2;
      return clamp01(std::max((D - a - fabsf(b)) * 0.7071f, D * 0.7071f - sqrtf(cx * cx + cy * cy)) + 0.5f);
    }
    return clamp01(r - d + 0.5f);
  }
  bool pixel(int e, float x, float y, int mood, uint32_t ms, float cx, float cy, float side, float q, float ly, const float *lb, Rgb &out) const {
    const float dx = x - cx, u = dx * side / A;
    const Look &k = LOOKS[look_];
    Rgb c = BG;
    bool touched = false;
    const float rr = q > 0.36f ? sqrtf(q) : 0.6f;
    const float cover = clamp01((1 - rr) * 44.0f + 0.5f);
    const float uc = u < -1 ? -1 : u > 1 ? 1 : u;
    if (cover > 0) {
      const float below = clamp01(y - ly + 0.5f);
      const float cheek = cy + B - p.smile * B * 1.25f * (1 - 0.42f * uc * uc);
      const float above = clamp01(cheek - y + 0.5f);
      Rgb eye = mix({255, 252, 250}, {214, 200, 232}, clamp01((rr - 0.62f) * 2.0f));
      const float ix = cx + p.x[e] * 17.0f, iy = cy + p.y * 19.0f + 2, qx = x - ix, qy = y - iy;
      const float R = 24.5f, d2 = qx * qx + qy * qy;
      if (d2 < (R + 1) * (R + 1)) {
        const float d = sqrtf(d2);
        Rgb iris = mix(k.iris_top, k.iris_low, clamp01((qy + R) / (2 * R)));
        const float ring = clamp01((d - R + 5) / 4.0f);
        iris = mix(iris, k.ring, ring * 0.8f);
        if (mood == LISTEN) iris = mix(iris, {255, 214, 236}, clamp01(1 - fabsf(d - 12 - fmodf(ms / 60.0f, 13.0f)) / 2.2f) * 0.75f);
        iris = mix(iris, {28, 10, 44}, this->pupil(k.pupil, qx, qy, d));
        const float h1 = sqrtf((qx + 8) * (qx + 8) + (qy + 9) * (qy + 9)), h2 = sqrtf((qx - 8) * (qx - 8) + (qy - 9) * (qy - 9));
        iris = mix(iris, {255, 255, 255}, clamp01(6.3f - h1)); iris = mix(iris, {255, 236, 250}, clamp01(3.1f - h2) * 0.85f);
        eye = mix(eye, iris, clamp01(R - d + 0.5f));
      }
      eye = mix(eye, {120, 92, 160}, clamp01(1 - (y - ly) / 9.0f) * 0.42f);
      const Rgb skin = mix(k.skin_top, k.skin_low, clamp01((y - (cy - B)) / (1.5f * B)));
      Rgb in = mix(skin, eye, below);
      in = mix(in, mix(k.under, mix(k.under, {40, 14, 60}, 0.25f), (y - ly) / 40.0f), below * clamp01((0.2f - p.open[e]) * 9.0f));
      in = mix(k.under, in, above);
      const float edge = clamp01(2.4f - fabsf(y - ly)) * (p.open[e] < 0.99f || uc * uc > 0.05f ? 1 : 0.9f);
      in = mix(in, {40, 14, 60}, edge);
      c = mix(c, in, cover); touched = true;
      const float rim = clamp01(1.6f - fabsf(1 - rr) * 44.0f);
      if (y < ly + 2) c = mix(c, {40, 14, 60}, rim * 0.5f);
    }
    static const float VX[3] = {5.5f, 9.5f, 12.0f}, VY[3] = {-14.0f, -10.5f, -4.0f};
    float lash = 0;
    if (k.lashes && u > 0.2f) for (int i = 0; i < 3; i++) {
      const float bx = cx + side * LU[i] * A, by = lb[i], flip = p.open[e] < 0.35f ? -0.75f : 1.0f;
      const float s = seg(x, y, bx, by, bx + side * VX[i], by + VY[i] * flip);
      lash = std::max(lash, clamp01(2.5f - s));
    }
    if (lash > 0) { c = mix(c, k.lash, lash); touched = true; }
    out = c;
    return touched;
  }
  static constexpr float A = 43.0f, B = 47.0f, LU[3] = {0.42f, 0.70f, 0.93f};
  Pose p;
  int mood_ = -1, trick_ = 0, look_ = 0;
  uint32_t since_ = 0, last_ = 0, next_blink_ = 1200, blink_at_ = 0, next_look_ = 0, trick_at_ = 0, trick_end_ = 0, seed_ = 2463534242u;
  float lx_ = 0, ly_ = 0;
};
inline Face face;
}
