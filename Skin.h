#pragma once
#include "Brand.h"
#include <algorithm>
#include <cmath>
namespace intona {
// A shared, cached faceplate. RGB pixels are uploaded once by each editor.
struct Skin {
  static constexpr int width = 900, height = 536;
  unsigned int pixels[width * (height + 72)]{};
  bool ready = false;
  int lastTick = -2;
  // Cache both colors at subpixel precision. Each tick shares a single
  // direction vector, so its endpoints cannot round to different angles.
  struct TickPixel { unsigned index, base, lit; int tick; };
  TickPixel marks[16000]{};
  int markCount = 0;
  void prepareMeter() {
    constexpr double step = 4.71238898038469 / 100;
    for (int y = -74; y <= 74; ++y)
      for (int x = -74; x <= 74; ++x) {
        int r2 = x*x + y*y;
        if (r2 < 51*51 || r2 > 74*74) continue;
        int j = int(std::round(std::atan2(double(x), double(-y)) / step));
        if (std::abs(j) > 50) continue;
        double a = step * j, dx = std::sin(a), dy = -std::cos(a);
        double along = x*dx + y*dy;
        double across = std::abs(x*dy - y*dx);
        bool major = j % 5 == 0;
        double alpha = std::clamp((major ? 1.32 : 1.08) - across, 0., 1.) *
            std::clamp(along - 51.8, 0., 1.) *
            std::clamp((major ? 74. : 71.) - along, 0., 1.);
        if (alpha <= 0) continue;
        unsigned index = (218+y)*width + 450+x, bg = pixels[index];
        auto blend = [&](unsigned ink) {
          auto channel = [&](int bit) {
            return ((bg >> bit) & 255)*(1-alpha) + ((ink >> bit) & 255)*alpha;
          };
          return rgb(channel(16), channel(8), channel(0));
        };
        if (markCount < 16000)
          marks[markCount++] = {index, blend(major ? 0x97abba : 0x657b89),
                                blend(0xffae43), j + 50};
      }
  }
  void setTick(int selected) {
    if (selected == lastTick) return;
    lastTick = selected;
    for (int i=0;i<markCount;++i) {
      const auto &m = marks[i];
      pixels[m.index] = selected >= 0 && std::abs(m.tick-selected) <= 1 ? m.lit : m.base;
    }
  }
  static unsigned rgb(double r, double g, double b) {
    return (unsigned(std::clamp(r, 0., 255.)) << 16) |
           (unsigned(std::clamp(g, 0., 255.)) << 8) |
           unsigned(std::clamp(b, 0., 255.));
  }
  static unsigned steel(double v) { return rgb(v * .88, v * .96, v * 1.08); }
  static double grain(int x, int y) {
    unsigned s = unsigned(x) * 1664525u + unsigned(y) * 22695477u;
    s ^= s >> 13;
    s *= 2654435761u;
    return double(s >> 24) / 255. - .5;
  }
  static double bell(double x) { return std::exp(-x * x); }
  void rotary(int cx, int cy, int r, bool meter = false) {
    int extent = int(r * 1.23);
    for (int j = -extent; j <= extent; j++)
      for (int i = -extent; i <= extent; i++) {
        int x = cx + i, y = cy + j;
        double a = std::atan2(double(j), double(i)),
               d = std::sqrt(double(i * i + j * j)), q = d / r;
        double light = -.4 * std::cos(a) - .8 * std::sin(a);
        double noise = grain(x, y), v = 0;
        auto &pixel = pixels[y * width + x];
        if (q > 1.05) {
          double shadow =
              std::sqrt(double(i * i) + (j - .09 * r) * (j - .09 * r)) / r;
          double m = 1 - .68 * bell((shadow - .97) * 9);
          pixel = rgb(((pixel >> 16) & 255) * m, ((pixel >> 8) & 255) * m,
                      (pixel & 255) * m);
          continue;
        }
        if (meter) {
          if (q > 1.025)
            pixel = steel(40 - light * 34);
          else if (q > .99)
            pixel = steel(8);
          else if (q > .95)
            pixel = steel(50 + light * 30 + 15 * std::cos(4 * a));
          else if (q > .665)
            pixel = steel(11 + 6 * light + 3 * noise);
          else if (q > .646)
            pixel = steel(40 - 27 * light);
          else {
            double glow = bell((q - .14) * 3.1);
            pixel = rgb(8 + glow * 3, 14 + glow * 16, 20 + glow * 26);
          }
          continue;
        }
        if (q > 1.02)
          v = 36 - 26 * light;
        else if (q > .94)
          v = 10;
        else if (q > .89)
          v = 20 - 10 * light;
        else if (q > .85)
          v = 42 + 29 * light + 15 * std::cos(a * 64);
        else if (q > .815)
          v = 96 + 69 * light + 28 * std::cos(a * 5);
        else if (q > .775)
          v = 64 + 45 * light;
        else if (q > .752)
          v = 23 + 16 * light;
        else {
          double machining = 3 * std::cos(d * 2.8) + noise * 5;
          double reflection = std::cos(2 * a + 1.4);
          v = 57 + 16 * light * q + machining +
              (21 * reflection + 9 * std::cos(6 * a + .8)) *
                  std::min(1., q * 3) +
              10 * bell((q - .72) * 35);
        }
        pixel = steel(v);
      }
  }
  template<int Rows, int Cols>
  void stamp(int left, int top, const unsigned (&art)[Rows][Cols]) {
    for (int y = 0; y < Rows; ++y)
      for (int x = 0; x < Cols; ++x) {
        unsigned &bg = pixels[(top + y) * width + left + x];
        unsigned rgba = art[y][x], alpha = rgba & 255;
        auto blend = [&](int shift) {
          return (((bg >> shift) & 255) * (255 - alpha) +
                  ((rgba >> (shift + 8)) & 255) * alpha + 127) / 255;
        };
        bg = rgb(blend(16), blend(8), blend(0));
      }
  }
  void build() {
    if (ready)
      return;
    ready = true;
    for (int y = 0; y < height; y++)
      for (int x = 0; x < width; x++) {
        double n = grain(x, y) * 3 + grain(0, y) * 1.2;
        double wash = bell((x - 450.) / 375);
        double lum = y < 26    ? 49 - y * .85
                     : y < 96  ? 34 - (y - 26) * .15
                     : y < 329 ? 28 + 12 * wash + 6 * std::cos((y - 96) * .014)
                     : y < 449 ? 25
                               : 12;
        if (y == 26 || y == 95 || y == 328 || y == 448)
          lum = 5;
        if (y == 27 || y == 96 || y == 329)
          lum = 59;
        pixels[y * width + x] = y < 26
            ? rgb(20 - .5*y + n, 39 - .72*y + n, 64 - .96*y + n)
            : steel(lum + n);
      }
    stamp(8, 1, ribbon);
    stamp(412, 4, wordmark);
    for (int x : {104, 252, 648, 797})
      rotary(x, 216, 49);
    rotary(450, 218, 78, true);
    prepareMeter();
    setTick(-1);
    for (int x : {714, 770, 825, 875})
      rotary(x, 60, 14);
    rotary(32, 60, 15);
    for (int i = height * width; i < (height + 72) * width; i++)
      pixels[i] = steel(25);
    rotary(36, height + 36, 28);
  }
};
} // namespace intona
