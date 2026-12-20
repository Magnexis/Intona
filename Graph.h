#pragma once
#include <algorithm>
#include <cmath>
#ifndef __wasm__
#include <atomic>
#endif
namespace intona {
constexpr int Frames = 60000;
#ifdef __wasm__
using Cell = unsigned short;
#else
using Cell = std::atomic<unsigned short>;
static_assert(Cell::is_always_lock_free);
#endif
enum Action {
  AutoMode = 300,
  GraphMode,
  Pen,
  Rubber,
  Snap,
  Undo,
  Redo,
  Clear,
  Back,
  Forward,
  ZoomIn,
  ZoomOut,
  Higher,
  Lower,
  Follow,
  Canvas,
  MajorSet,
  MinorSet,
  AllSet,
  LearnRange,
  AutoKey,
  LearnScale,
  ScalePage,
  AdvancedPage,
  VibratoPage,
  HarmonyPage,
  ToggleOctave,
  RemoveMode,
  BypassMode,
  ModernMode,
  ClassicMode,
  PrevPreset,
  NextPreset,
  HoldMeter,
  MidiLearn,
  LockKeys,
  Shuffle,
  ResetOverrides,
  Keyboard = 400
};
struct Graph {
#ifndef __wasm__
  // Publish an input/shift pair per process block, even without host meters.
  std::atomic<unsigned> meter{0}, meterSerial{0};
  static_assert(std::atomic<unsigned>::is_always_lock_free);
  void publish(double note, double shift) {
    unsigned input = unsigned(std::clamp(note * 256., 0., 65535.) + .5);
    unsigned delta = unsigned(std::clamp(shift * 4096. + 32768., 0., 65535.) + .5);
    meter.store(input | (delta << 16), std::memory_order_relaxed);
    meterSerial.fetch_add(1, std::memory_order_release);
  }
#endif
  Cell midiMask{0}, learning{0};
  Cell active{0}, cursor{0}, trace[Frames]{}, edit[Frames]{};
  int index(double seconds) const {
    return seconds >= 0 && seconds < 600 ? int(seconds * 100) : -1;
  }
  double read(int frame) const {
    return active && frame >= 0 && frame < Frames ? edit[frame] * .01 : 0.;
  }
  void capture(int frame, double pitch) {
    if (frame >= 0 && frame < Frames) {
      cursor = frame;
      trace[frame] = int(pitch * 100 + .5);
    }
  }
};
struct Tools {
  int start = 0, width = 400, top = 78, previous = -1, last = 0;
  bool erase = false, snap = true, follow = true;
  static constexpr int depth = 9;
  unsigned short history[depth][Frames]{};
  int first = 0, current = 0, end = 0;
  void reset() {
    first = current = end = 0;
    previous = -1;
    start = 0;
    follow = true;
  }
  void copy(Graph &g, int slot, bool restore) {
    auto row = history[slot % depth];
    for (int i = 0; i < Frames; i++)
      if (restore)
        g.edit[i] = row[i];
      else
        row[i] = g.edit[i];
  }
  void mark(Graph &g) {
    copy(g, current, false);
    end = ++current;
    first = std::max(first, current - depth + 1);
  }
  void action(Graph &g, int id, int x = 0, int y = 0, bool move = false) {
    switch (id) {
    case AutoMode:
      g.active = 0;
      break;
    case GraphMode:
      g.active = 1;
      break;
    case Pen:
      erase = false;
      break;
    case Rubber:
      erase = true;
      break;
    case Snap:
      snap = !snap;
      break;
    case Follow:
      follow = !follow;
      break;
    case Back:
    case Forward:
      follow = false;
      start += (id == Back ? -width : width);
      break;
    case ZoomIn:
    case ZoomOut: {
      int old = width;
      width = std::clamp(id == ZoomIn ? width / 2 : width * 2, 100, 3200);
      start += (old - width) / 2;
      break;
    }
    case Higher:
    case Lower:
      top = std::clamp(top + (id == Higher ? 12 : -12), 54, 102);
      break;
    case Undo:
      if (current > first) {
        copy(g, current, false);
        copy(g, --current, true);
      }
      break;
    case Redo:
      if (current < end)
        copy(g, ++current, true);
      break;
    case Clear:
      mark(g);
      for (auto &v : g.edit)
        v = 0;
      break;
    case Canvas: {
      int f = start + std::clamp(x - 60, 0, 819) * width / 820;
      double note = top - std::clamp(y - 166, 0, 312) / 13.;
      int n = erase
                  ? 0
                  : int(std::round(snap ? std::round(note) * 100 : note * 100));
      if (!move || previous < 0) {
        mark(g);
        follow = false;
        previous = f;
        last = n;
      }
      int count = std::abs(f - previous);
      for (int j = 0; j <= count; j++) {
        int value = count ? last + (n - last) * j / count : n;
        if (snap)
          value = (value + 50) / 100 * 100;
        g.edit[previous + (f >= previous ? j : -j)] = value;
      }
      previous = f;
      last = n;
      break;
    }
    }
    start = std::clamp(start, 0, Frames - width);
  }
};
} // namespace intona
