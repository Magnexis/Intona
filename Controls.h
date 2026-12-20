#pragma once
#include "Pitch.h"
namespace intona {
inline void toggle(Values &p, int id) {
  if (id >= Notes && id < Detected) {
    if (choice(p, Scale) != 6)
      for (int i = 0; i < 12; i++)
        p[Notes + i] = allowed(p, i);
    p[Scale] = 1;
    p[Pass + id - Notes] = 0;
  }
  p[id] = p[id] >= .5 ? 0 : 1;
}
struct Controls {
  Values undo[16]{}, redo[16]{};
  int past = 0, future = 0;
  void push(Values *stack, int &size, const Values &p) {
    if (size == 16) {
      for (int i = 1; i < size; i++)
        stack[i - 1] = stack[i];
      size--;
    }
    stack[size++] = p;
  }
  void mark(const Values &p) {
    push(undo, past, p);
    future = 0;
  }
  void apply(Values &p, Graph *g, int id) {
    if (id == Undo || id == Redo) {
      auto source = id == Undo ? undo : redo;
      int &count = id == Undo ? past : future;
      if (!count)
        return;
      if (id == Undo)
        push(redo, future, p);
      else
        push(undo, past, p);
      --count;
      for (int j = 0; j < Count; j++)
        if (writable(j))
          p[j] = source[count][j];
      status = id == Undo ? "Undone" : "Redone";
      return;
    }
    Values before = p;
    command(p, g, id);
    if (before != p)
      mark(before);
  }
  unsigned seed = 1234567;
  bool locked = false;
  int page = ScalePage, preset = 0;
  bool all = true, bypass = false, hold = false;
  double frozen = 0, offset = 0;
  const char *status = "";
  void learn(Graph &g, Values &p, int action) {
    int hist[128]{}, bins[12]{}, total = 0, first = -1, last = -1;
    for (auto &cell : g.trace) {
      int v = cell, n = (v + 50) / 100;
      if (n < 20 || n >= 120 || std::abs(v - n * 100) > 43)
        continue;
      if (first < 0)
        first = n % 12;
      last = n % 12;
      hist[n]++;
      bins[last]++;
      total++;
    }
    if (total < 25) {
      status = "Play or open a vocal first";
      return;
    }
    if (action == LearnRange) {
      int lo = 0, hi = 127, a = 0, b = 0;
      while (lo < 127 && a + hist[lo] <= total / 20)
        a += hist[lo++];
      while (hi > 0 && b + hist[hi] <= total / 20)
        b += hist[hi--];
      int v = lo >= 53 && hi >= 77   ? 3
              : hi <= 64 && lo < 52  ? 1
              : lo >= 44 && hi <= 76 ? 2
                                     : 0;
      p[Voice] = v / 3.;
      status = "Range learned";
      return;
    }
    int distinct = 0;
    for (int x : bins)
      if (x >= std::max(5, total / 100))
        distinct++;
    if (action == LearnScale) {
      if (!distinct) {
        status = "No stable notes";
        return;
      }
      p[Scale] = 1;
      for (int j = 0; j < 12; j++)
        p[Notes + j] = bins[j] >= std::max(5, total / 100);
      status = "Scale learned";
    } else {
      if (distinct < 3 || total < 60) {
        status = "Need 3+ different notes";
        return;
      }
      double best = -1e12;
      int key = 0, scale = 1;
      for (int s = 1; s <= 2; s++)
        for (int root = 0; root < 12; root++) {
          double score = 0;
          for (int j = 0; j < 12; j++) {
            int d = (j + 12 - root) % 12;
            double w = (masks[s] >> d) & 1 ? 1. : -2.;
            if (d == 0)
              w += .48;
            else if (d == 7)
              w += .18;
            else if (d == (s == 1 ? 4 : 3))
              w += .13;
            score += w * bins[j];
          }
          score +=
              total * ((first == root ? .05 : 0) + (last == root ? .12 : 0));
          if (score > best) {
            best = score;
            key = root;
            scale = s;
          }
        }
      p[Root] = key / 11.;
      p[Scale] = scale / 6.;
      status = "Key estimated";
    }
    std::fill(p.begin() + Pass, p.end(), 0.);
  }
  void command(Values &p, Graph *g, int id) {
    status = "";
    if (id >= Keyboard && id < Keyboard + 48) {
      if (locked) {
        status = "Keyboard locked";
        return;
      }
      int k = id - Keyboard;
      if (!all) {
        int state = overrideAt(p, k + 36);
        p[Octave + k] =
            (bypass ? (state == 3 ? 0 : 3) : (allowed(p, k + 36) ? 2 : 1)) / 3.;
      } else {
        for (int j = k % 12; j < 48; j += 12)
          p[Octave + j] = 0;
        toggle(p, (bypass ? Pass : Notes) + k % 12);
      }
      return;
    }
    if (id >= ScalePage && id <= HarmonyPage) {
      page = id;
      return;
    }
    if (id >= MajorSet && id <= AllSet) {
      p[Scale] = id == AllSet ? 0 : id == MajorSet ? 1. / 6 : 2. / 6;
      std::fill(p.begin() + Pass, p.end(), 0.);
      return;
    }
    if (id >= LearnRange && id <= LearnScale) {
      if (g)
        learn(*g, p, id);
      else
        status = "No host connection";
      return;
    }
    switch (id) {
    case ModernMode:
    case ClassicMode:
      p[Classic] = id == ClassicMode;
      break;
    case LockKeys:
      locked = !locked;
      break;
    case Shuffle: {
      auto random = [this]() {
        seed = seed * 1664525u + 1013904223u;
        return (seed >> 16) / 65536.;
      };
      p[Speed] = random() * .25;
      p[Human] = random() * .6;
      p[Flex] = random() * .7;
      p[Natural] = .25 + .5 * random();
      p[Amount] = .6 + .4 * random();
      status = "Tuning varied";
      break;
    }
    case ToggleOctave:
      all = !all;
      break;
    case ResetOverrides:
      std::fill(p.begin() + Pass, p.end(), 0.);
      break;
    case RemoveMode:
    case BypassMode:
      bypass = id == BypassMode;
      break;
    case HoldMeter:
      hold = !hold;
      frozen = p[Detected];
      offset = p[Delta];
      break;
    case PrevPreset:
    case NextPreset: {
      preset = (preset + (id == PrevPreset ? 3 : 1)) % 4;
      auto base = defaults();
      for (int j = Speed; j <= Formant; j++)
        p[j] = base[j];
      for (int j = Tracking; j <= Onset; j++)
        p[j] = base[j];
      if (preset == 1) {
        p[Speed] = .1;
        p[Flex] = .35;
        p[Human] = .25;
        p[Amount] = .85;
      }
      if (preset == 2) {
        p[Speed] = 0;
        p[Classic] = 1;
      }
      if (preset == 3) {
        p[Harmony] = 1;
        p[Level] = .5;
      }
      break;
    }
    case MidiLearn:
      if (g) {
        if (!g->learning) {
          g->midiMask = 0;
          g->learning = 1;
          status = "Play MIDI, then Apply";
        } else {
          g->learning = 0;
          int mask = g->midiMask;
          if (!mask) {
            status = "No MIDI received";
            return;
          }
          p[Scale] = 1;
          std::fill(p.begin() + Pass, p.end(), 0.);
          for (int j = 0; j < 12; j++)
            p[Notes + j] = (mask >> j) & 1;
          status = "MIDI scale learned";
        }
      }
      break;
    default:
      if (toggleParam(id))
        toggle(p, id);
      break;
    }
  }
};
} // namespace intona
