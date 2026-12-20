#pragma once
#include "Controls.h"
#include "Skin.h"
namespace intona {
constexpr int W = 900, H = 536;
struct Op {
  int kind, x, y, a, b, color;
  char label[40];
};
struct Panel : Controls {
  Skin skin;
#ifndef __wasm__
  enum { PlaySong = 510, PauseSong };
  bool canPlay = false, canPause = false, toggleSong = false;
#endif
  Op ops[6500];
  Graph *graph = nullptr;
  Tools tools;
  int size = 0;
  int hit = -1, mx = -1, my = -1;
  void draw(const Values &p, int x = -1, int y = -1) {
    size = 0;
    hit = -1;
    mx = x;
    my = y;
    constexpr int bg = 0x25272b, black = 0x141619, gray = 0x393d42,
                  blue = 0x74dafa, amber = 0xffae43, white = 0xeff2f6,
                  muted = 0xabb2bf;
    auto area = [&](int id, int l, int t, int w, int h) {
      if (x >= l && x < l + w && y >= t && y < t + h)
        hit = id;
    };
    auto box = [&](int l, int t, int w, int h, int c) {
      ops[size++] = {0, l, t, w, h, c};
    };
    auto disk = [&](int l, int t, int r, int c) {
      ops[size++] = {1, l, t, r, 0, c};
    };
    auto line = [&](int l, int t, int u, int v, int c) {
      ops[size++] = {2, l, t, u, v, c};
    };
    auto text = [&](int l, int t, const char *s, int h = 13, int c = 0xeff2f6) {
      auto &o = ops[size++];
      o = {3, l, t, h, 0, c};
      for (int j = 0; j < 39 && s[j]; j++)
        o.label[j] = s[j];
    };
    auto num = [&](int l, int t, int n, const char *unit, int c) {
      char b[22]{};
      int k = 0;
      if (n < 0) {
        b[k++] = '-';
        n = -n;
      }
      if (n >= 1000)
        b[k++] = char('0' + n / 1000);
      if (n >= 100)
        b[k++] = char('0' + n / 100 % 10);
      if (n >= 10)
        b[k++] = char('0' + n / 10 % 10);
      b[k++] = char('0' + n % 10);
      while (*unit)
        b[k++] = *unit++;
      text(l, t, b, 12, c);
    };
    auto polar = [&](int l, int t, double f, int r, int r2, int c) {
      double ang = 3.926990817 - f * 4.71238898;
      double a = std::cos(ang), b = -std::sin(ang);
      line(l + int(r * a), t + int(r * b), l + int(r2 * a), t + int(r2 * b), c);
    };
    auto gradient = [&](int l, int t, int w, int h, int c, int end) {
      auto &o = ops[size++];
      o = {4, l, t, w, h, c};
      o.label[0] = char(end >> 16);
      o.label[1] = char(end >> 8);
      o.label[2] = char(end);
    };
    ops[size++] = {5, 0, 0, W, H, 0};
    auto button = [&](int id, int l, int t, int w, const char *label,
                      bool selected = false, bool enabled = true) {
      box(l, t + 1, w, 22, 0x0a0e14);
      box(l - 1, t + 1, w + 2, 19, 0x090c10);
      gradient(l, t, w, 21,
               selected  ? 0x207895
               : enabled ? 0x404852
                         : 0x272c32,
               selected  ? 0x133951
               : enabled ? 0x222930
                         : 0x191e23);
      line(l + 1, t, l + w - 1, t, selected ? 0x87e8ff : 0x57616a);
      if (selected)
        line(l + 2, t + 20, l + w - 2, t + 20, 0x41bbe1);
      text(l + w / 2, t + 10, label, 12,
           selected  ? 0xcefbff
           : enabled ? white
                     : 0x777f89);
      if (enabled)
        area(id, l, t, w, 21);
    };
    bool mode = graph && graph->active;
    for (int j = 0; j < 7; j++) {
      int h = 1 + int(7 * std::abs(std::sin(.7 * j)));
      box(12 + j * 4, 13 - h, 2, 2 * h, j > 4 ? 0xffab52 : 0x63def5);
    }
    text(115, 13, "M A G N E X I S", 12, 0xcdd9e3);
    text(466, 14, "I N T O N A", 18, 0x090b0f);
    text(466, 12, "I N T O N A", 18, 0xf0f7ff);
    const char *presets[] = {"Default", "Natural", "Hard tune", "Triad"};
    button(PrevPreset, 202, 2, 24, "<");
    text(276, 13, presets[preset], 12);
    button(NextPreset, 326, 2, 24, ">");
    button(Shuffle, 359, 2, 37, "Vary");
    text(636, 13, status, 12, amber);
    if (!mode)
      button(AdvancedPage, 737, 2, 70, "Settings", page == AdvancedPage);
    button(Bypass, 814, 2, 76, p[Bypass] >= .5 ? "Bypassed" : "Active",
           p[Bypass] < .5);

    int centers[] = {197, 277, 117}, half[] = {28, 51, 51};
    for (int i = 0; i < 3; i++) {
      int cx = centers[i], n = choice(p, i), right = cx + half[i];
      area(i, cx - half[i], 28, 2 * half[i], 65);
      text(cx, 37, i == Voice ? "Input Type" : names[i], 12);
      text(cx - 5, 54,
           i == Root    ? names[Notes + n]
           : i == Scale ? scales[n]
                        : voices[n],
           13, blue);
      line(right - 14, 52, right - 11, 55, muted);
      line(right - 11, 55, right - 8, 52, muted);
      line(right, 32, right, 89, 0x494c50);
    }
    button(LearnRange, 82, 68, 70, "Learn");
    button(AutoKey, 245, 68, 65, "Auto Key");
    box(330, 30, 240, 61, black);
    box(333, 33, 234, 31, 0x1c1d20);
    button(Undo, 338, 38, 41, "Undo", false,
           mode ? tools.current > tools.first : past > 0);
#ifdef __wasm__
    text(450, 48, mode ? "Pitch editor" : "Scale tuning", 14, blue);
#else
    if (toggleSong)
      button(PlaySong, 386, 38, 128, "Play / Pause", false, canPlay);
    else {
      button(PlaySong, 386, 38, 62, "Play", false, canPlay);
      button(PauseSong, 452, 38, 62, "Pause", false, canPause);
    }
#endif
    button(Redo, 521, 38, 41, "Redo", false,
           mode ? tools.current < tools.end : future > 0);
    button(AutoMode, 333, 67, 115, "Auto Mode", !mode, graph);
    button(GraphMode, 452, 67, 115, "Graph Mode", mode, graph);
    line(580, 31, 580, 90, 0x494c50);
    auto dial = [&](int id, int l, int t, int r) {
      int n = choice(p, id) + minimum(id);
      area(id, l - r - 9, t - r - 16, 2 * r + 18, 2 * r + 34);
      text(l, t - r - 12, id == Ref ? "Detune" : names[id], r > 30 ? 15 : 12);
      if (r == 28)
        ops[size++] = {6, l - 36, t - 36, 72, 72, 0};
      if (r > 30) {
        for (int j = 0; j <= 40; j++)
          polar(l, t, j / 40., r + 5, r + (j % 5 ? 7 : 10),
                j % 5 ? 0x59616b : 0x9ba9b5);
        box(l - 34, t + r + 8, 68, 20, 0x404854);
        box(l - 34, t + r + 7, 68, 20, 0x0e141b);
      }
      int ax = 0, ay = 0;
      for (int j = 0; j <= 240; j++) {
        double a = 3.926990817 - j / 240. * 4.71238898;
        int bx = l + int(std::round(r * std::cos(a))),
            by = t - int(std::round(r * std::sin(a)));
        if (j) {
          if (j <= 240 * p[id]) {
            polar(l, t, j / 240., r - 2, r + 1, 0x2c9eca);
            line(ax, ay, bx, by, 0x79eaff);
          } else
            line(ax, ay, bx, by, 0x53636e);
        }
        ax = bx;
        ay = by;
      }
      double angle = 3.926990817 - p[id] * 4.71238898;
      for (int pass = 0; pass < 2; pass++)
        for (int j = r > 20 ? r * 47 / 100 : 4; j <= r * 73 / 100; j++)
          disk(l + int(std::round(j * std::cos(angle))),
               t - int(std::round(j * std::sin(angle))),
               (r > 20 ? 2 : 1) + 1 - pass, pass ? 0xd6faff : 0x131d26);
      num(l, t + r + (r > 30 ? 17 : 12), n,
          id == Onset || id == Speed                      ? " ms"
          : id == Rate                                    ? " Hz"
          : id == Depth                                   ? " ct"
          : id == Transpose || id == PartA || id == PartB ? " st"
          : id == Ref                                     ? " Hz"
          : id == Formant                                 ? " st"
                                                          : "%",
          blue);
    };
    dial(Tracking, 32, 60, 15);
    button(ModernMode, 581, 32, 53, "Modern", p[Classic] < .5);
    button(ClassicMode, 637, 32, 49, "Classic", p[Classic] >= .5);
    button(Harmony, 581, 65, 105, "Harmony Player", p[Harmony] >= .5);
    dial(Formant, 714, 60, 14);
    dial(Transpose, 770, 60, 14);
    dial(Ref, 825, 60, 14);
    dial(Mix, 875, 60, 14);
    if (mode) {
      box(0, 96, W, H - 96, 0x171d24);
      auto &g = *graph;
      auto &u = tools;
      int cursor = g.cursor;
      if (u.follow && (cursor < u.start || cursor >= u.start + u.width))
        u.start = std::min(Frames - u.width, cursor / u.width * u.width);
      button(Pen, 14, 106, 59, "Draw", !u.erase);
      button(Rubber, 77, 106, 57, "Erase", u.erase);
      button(Snap, 138, 106, 54, "Snap", u.snap);
      button(Clear, 196, 106, 74, "Clear all");
      button(Back, 312, 106, 37, "<");
      button(Forward, 353, 106, 37, ">");
      button(ZoomIn, 400, 106, 61, "Zoom +", false, u.width > 100);
      button(ZoomOut, 465, 106, 61, "Zoom -", false, u.width < 3200);
      button(Higher, 605, 106, 67, "Octave +", false, u.top < 102);
      button(Lower, 676, 106, 67, "Octave -", false, u.top > 54);
      button(Follow, 788, 106, 94, "Follow", u.follow);
      box(12, 136, 876, 362, black);
      for (int i = 0; i <= 24; i++) {
        int n = u.top - i, yy = 166 + i * 13;
        bool key = (0x54a >> (n % 12)) & 1;
        box(14, yy - 6, 44, 12, key ? 0x343941 : 0xbfc7d0);
        box(60, yy - 6, 820, 13, key ? 0x202328 : 0x282b31);
        if (n % 12 == 0)
          line(60, yy, 880, yy, 0x434852);
        const char *note = names[Notes + n % 12];
        char label[] = {note[0], note[1] ? note[1] : char('0' + n / 12 - 1),
                        note[1] ? char('0' + n / 12 - 1) : char(0), 0};
        text(36, yy, label, 11, key ? white : black);
      }
      for (int j = 0; j <= 8; j++) {
        int xx = 60 + j * 820 / 8;
        line(xx, 160, xx, 485, j % 2 ? 0x30343a : 0x41454b);
        if (j % 2 == 0) {
          int cs = u.start + j * u.width / 8;
          char label[] = {
              char('0' + cs / 6000),     ':', char('0' + cs / 1000 % 6),
              char('0' + cs / 100 % 10), '.', char('0' + cs / 10 % 10),
              char('0' + cs % 10),       0};
          if (cs == 60000)
            text(855, 148, "10:00", 11, muted);
          else
            text(std::min(xx, 855), 148, label, 11, muted);
        }
      }
      area(Canvas, 60, 160, 820, 325);
      for (int k = 0; k < 2; k++) {
        int prev = -1;
        for (int j = 0; j < 820; j++) {
          int index = u.start + j * u.width / 820;
          int value = k ? g.edit[index] : g.trace[index];
          int yy = 166 + int(std::round((u.top - value * .01) * 13));
          if (!value || yy < 160 || yy > 484) {
            prev = -1;
            continue;
          }
          int color = k ? amber : blue;
          if (prev >= 0 && std::abs(prev - yy) < 80) {
            line(j + 59, prev, j + 60, yy, color);
            line(j + 59, prev + 1, j + 60, yy + 1, color);
          } else
            disk(j + 60, yy, 1, color);
          prev = yy;
        }
      }
      if (cursor >= u.start && cursor < u.start + u.width) {
        int head = 60 + (cursor - u.start) * 820 / u.width;
        line(head, 159, head, 485, white);
        disk(head, 159, 3, white);
      }
      text(82, 516, "Input pitch", 13, blue);
      text(203, 516, "Drawn target", 13, amber);
      text(505, 516, "Unmarked = Auto    /    Limit +/-3 st", 12, muted);
      num(816, 516, u.width / 100, " s view", white);
      return;
    }
    dial(Speed, 104, 216, 49);
    dial(Flex, 252, 216, 49);
    dial(Natural, 648, 216, 49);
    dial(Human, 797, 216, 49);

    double midi = (hold ? frozen : p[Detected]) * 128,
           delta = ((hold ? offset : p[Delta]) - .5) * 6;
    text(450, 286, hold ? "Release" : "Hold", 10, hold ? blue : muted);
    area(HoldMeter, 398, 174, 104, 122);
    for (int j = 0; j <= 100; j++) {
      double f = j / 100.;
      polar(450, 218, f, 51, j % 5 ? 71 : 74,
            midi && std::abs(f - .5 - std::clamp(delta / 2, -.5, .5)) < .022
                ? amber
                : 0x687b88);
    }
    text(450, 125, "0", 11, muted);
    for (int j = 1; j <= 4; j++) {
      double a = j * .58905;
      for (int side : {-1, 1}) {
        int xx = 450 + side * int(94 * std::sin(a)),
            yy = 218 - int(91 * std::cos(a));
        const char *labels[] = {"-100", "-75", "-50", "-25", "0",
                                "+25",  "+50", "+75", "+100"};
        text(xx, yy, labels[4 + side * j], 11, muted);
      }
    }
    auto noteLabel = [&](int key, int y, int font, int color) {
      key = std::clamp(key, 0, 131);
      const char *name = names[Notes + key % 12];
      char label[8]{};
      int k = 0;
      while (*name && k < 4)
        label[k++] = *name++;
      if (key < 12)
        label[k++] = '-';
      label[k] = char('0' + std::abs(key / 12 - 1));
      text(450, y, label, font, color);
    };
    text(450, 183, "INPUT", 10, muted);
    if (midi > 0) {
      noteLabel(int(midi + .5), 207, 31, blue);
      text(426, 234, "OUT", 10, muted);
      int out = int(std::round(midi + delta));
      if (p[Bypass] < .5 && p[Mix] > 0)
        out += choice(p, Transpose) - 12;
      noteLabel(out, 235, 14, white);
      num(450, 255, int(std::round(delta * 100)), " ct", amber);
    } else
      text(450, 211, "--", 30, muted);

    line(0, 329, W, 329, black);
    button(VibratoPage, 269, 305, 85, "Vibrato", page == VibratoPage);
    button(AdvancedPage, 357, 305, 92, "Advanced", page == AdvancedPage);
    button(ScalePage, 452, 305, 84, "Scale", page == ScalePage);
    button(HarmonyPage, 539, 305, 92, "Harmony", page == HarmonyPage);
    if (page == ScalePage) {
      button(MajorSet, 16, 340, 62, "Major", choice(p, Scale) == 1);
      button(MinorSet, 82, 340, 62, "Minor", choice(p, Scale) == 2);
      button(AllSet, 148, 340, 48, "All", choice(p, Scale) == 0);
      button(Ignore, 205, 340, 105, "Ignore Vibrato", p[Ignore] >= .5);
      button(LearnScale, 316, 340, 90, "Learn Scale");
      button(ToggleOctave, 412, 340, 95, all ? "All octaves" : "One octave",
             !all);
      button(Midi, 513, 340, 97, "MIDI to Notes", p[Midi] >= .5);
      button(MidiLearn, 616, 340, 98,
             graph && graph->learning ? "Apply MIDI" : "Learn MIDI",
             graph && graph->learning, graph);
      button(Latch, 720, 340, 61, "Latch", p[Latch] >= .5);
      button(ResetOverrides, 787, 340, 100, "Reset flags");
      for (int i = 0; i < 12; i++) {
        int l = 90 + 60 * i;
        bool on = allowed(p, i);
        box(l, 372, 53, 35, on ? 0x424c58 : 0x2d3034);
        box(l, 403, 53, 3, on ? blue : black);
        text(l + 26, 394, names[Notes + i], 13, on ? white : muted);
        num(l + 26, 379, i * 100, "", muted);
        if (bypassed(p, i))
          box(l, 403, 53, 3, 0xb3ddff);
        area(Keyboard + i, l, 372, 53, 35);
      }
      button(BypassMode, 14, 419, 68, "Bypass", bypass);
      button(RemoveMode, 86, 419, 70, "Remove", !bypass);
      text(450, 430, "Blue = bypass     /     Amber = removed", 12, muted);
      text(731, 430, all ? "All octaves" : "Edit a piano key", 12, blue);
      button(LockKeys, 804, 419, 80, locked ? "Unlock" : "Lock", locked);
    } else if (page == HarmonyPage) {
      button(Harmony, 40, 374, 122,
             p[Harmony] >= .5 ? "Harmony on" : "Harmony off", p[Harmony] >= .5);
      dial(PartA, 272, 386, 28);
      dial(PartB, 428, 386, 28);
      dial(Level, 584, 386, 28);
      text(763, 387, "0 st disables a voice", 13, muted);
    } else if (page == AdvancedPage) {
      dial(Amount, 140, 386, 28);
      button(FormOn, 275, 375, 134, "Formant shift", p[FormOn] >= .5);
      button(Ignore, 459, 375, 132, "Ignore Vibrato", p[Ignore] >= .5);
      button(Midi, 656, 375, 131, "MIDI to Notes", p[Midi] >= .5);
    } else {
      dial(Depth, 143, 386, 28);
      dial(Rate, 343, 386, 28);
      dial(Onset, 543, 386, 28);
      text(750, 385, "Added vibrato", 14, blue);
      text(750, 405, "Set depth above zero", 12, muted);
    }
    constexpr int keys[] = {0, 2, 4, 5, 7, 9, 11};
    for (int blackKey = 0; blackKey <= 1; blackKey++)
      for (int i = 0; i < 28; i++) {
        int n = keys[i % 7] + blackKey;
        if (blackKey && (n == 5 || n == 12))
          continue;
        int l = i * W / 28 + (blackKey ? 22 : 0),
            w = blackKey ? 20 : (i + 1) * W / 28 - l - 1,
            h = blackKey ? 54 : 87;
        box(l, 449, w, h, black);
        gradient(l + 1, 450, w - 2, h - 3, blackKey ? 0x414c56 : 0x9ba5b0,
                 blackKey ? 0x111820 : 0xf0f2ef);
        int key = 12 * (i / 7) + n;
        if (!allowed(p, 36 + key)) {
          bool pass = bypassed(p, 36 + key);
          gradient(l + 2, 451, w - 4, h - 6, pass ? 0x1a7897 : 0x995619,
                   pass ? 0x73e4ff : 0xffb250);
        }
        line(l + 2, 449 + h - 5, l + w - 3, 449 + h - 5,
             blackKey ? 0x6c7377 : 0xf0f1ef);
        if (!n)
          text(l + 15, 521,
               i == 0    ? "C2"
               : i == 7  ? "C3"
               : i == 14 ? "C4"
                         : "C5",
               11, black);
        area(Keyboard + key, l, 449, w, h);
      }
  }
};
} // namespace intona
