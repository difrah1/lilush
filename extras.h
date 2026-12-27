// Mouth, status word and battery, drawn on top of the eyes.
#pragma once
#include "lilush.h"
#include "words.h"
namespace lilush {
class Extras {
 public:
  template<typename F> void draw(F f, int mood, uint32_t ms, float battery) {
    const float dt = this->last_ ? std::min(0.2f, (ms - this->last_) / 1000.0f) : 0.2f;
    this->last_ = ms;
    this->show_ += ((mood == SPEAK ? 1.0f : 0.0f) - this->show_) * (1 - expf(-dt * 16));
    if (this->show_ > 0.04f) this->mouth(f, ms / 1000.0f);
    if (mood == LISTEN) this->word(f, W_LISTEN, 236 - W_LISTEN.w, 119, 122, 232, 172);
    if (mood == THINK) this->word(f, W_THINK, 236 - W_THINK.w, 119, 255, 206, 112);
    if (mood == SPEAK) this->word(f, W_SPEAK, 236 - W_SPEAK.w, 119, 255, 150, 205);
    if (!std::isnan(battery)) this->power(f, battery < 0 ? 0 : battery > 100 ? 100 : int(battery + 0.5f), mood == SLEEP);
  }
 protected:
  template<typename F> void word(F f, const Glyph &g, int x0, int y0, float r, float gr, float b) const {
    for (int y = 0; y < g.h; y++) for (int x = 0; x < g.w; x++) {
      const uint8_t v = g.data[y * ((g.w + 1) / 2) + x / 2];
      const int a = x & 1 ? v & 15 : v >> 4;
      if (a == 0 || x0 + x < 0 || x0 + x > 239 || y0 + y < 0 || y0 + y > 134) continue;
      const Rgb c = mix(Face::BG, {r, gr, b}, a / 15.0f);
      f(x0 + x, y0 + y, (uint8_t) c.r, (uint8_t) c.g, (uint8_t) c.b);
    }
  }
  template<typename F> void mouth(F f, float t) const {
    // Two uneven rhythms with short rests, so it looks like syllables
    const float rest = clamp01(sinf(t * 2.1f) * 3.0f + 2.2f);
    const float open = (0.6f * fabsf(sinf(t * 8.3f)) + 0.4f * fabsf(sinf(t * 13.1f + 1))) * rest;
    const float w = (21.0f - 4.0f * open) * this->show_, h = (2.2f + 8.2f * open) * this->show_;
    const float cx = 120, cy = 117, lip = 2.8f * this->show_;
    if (w < 1) return;
    for (int y = int(cy - h - lip - 1); y <= int(cy + h + lip + 1) && y < 135; y++)
      for (int x = int(cx - w - lip - 1); x <= int(cx + w + lip + 1); x++) {
        const float dx = x + 0.5f - cx, dy = y + 0.5f - cy;
        const float ox = dx / (w + lip), oy = dy / (h + lip), o = sqrtf(ox * ox + oy * oy);
        const float outer = clamp01((1 - o) * (h + lip) + 0.5f);
        if (outer <= 0) continue;
        const float ix = dx / w, iy = dy / h, q = sqrtf(ix * ix + iy * iy);
        const float inner = clamp01((1 - q) * h + 0.5f);
        Rgb in{72, 14, 48};
        const float tx = dx / (w * 0.62f), ty = (dy - h) / (h * 0.8f);
        in = mix(in, {255, 118, 150}, clamp01((1 - sqrtf(tx * tx + ty * ty)) * h * 0.8f));
        in = mix(in, {255, 252, 250}, clamp01(-dy - h * 0.55f) * clamp01((open - 0.25f) * 6));
        const Rgb c = mix(Face::BG, mix({244, 84, 142}, in, inner), outer);
        f(x, y, (uint8_t) c.r, (uint8_t) c.g, (uint8_t) c.b);
      }
  }
  template<typename F> void power(F f, int percent, bool dim) const {
    const float k = dim ? 0.55f : 1.0f;
    const Rgb line = mix(Face::BG, {196, 178, 214}, k);
    const Rgb fill = mix(Face::BG, percent < 20 ? Rgb{255, 88, 104} : percent < 45 ? Rgb{255, 196, 92} : Rgb{112, 220, 150}, k);
    auto dot = [&](int x, int y, const Rgb &c) { f(x, y, (uint8_t) c.r, (uint8_t) c.g, (uint8_t) c.b); };
    const int x0 = 219, y0 = 2, w = 16, h = 9;
    for (int x = 0; x < w; x++) for (int y = 0; y < h; y++) {
      const bool corner = (x == 0 || x == w - 1) && (y == 0 || y == h - 1);
      if (corner) continue;
      if (x == 0 || x == w - 1 || y == 0 || y == h - 1) dot(x0 + x, y0 + y, line);
      else if (x > 1 && x < w - 2 && y > 1 && y < h - 2 && x - 2 < std::max(1, (percent * (w - 4) + 50) / 100)) dot(x0 + x, y0 + y, fill);
    }
    for (int y = 3; y < 6; y++) { dot(x0 + w, y0 + y, line); dot(x0 + w + 1, y0 + y, line); }
    int x = x0 - 3, n = percent;
    do {
      const Glyph &g = *DIGITS[n % 10];
      x -= g.w;
      this->word(f, g, x, y0 + (h - g.h + 1) / 2, line.r, line.g, line.b);
      x -= 1; n /= 10;
    } while (n > 0);
  }
  uint32_t last_{0};
  float show_{0};
};
inline Extras extras;
}
