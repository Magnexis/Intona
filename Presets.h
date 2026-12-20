#pragma once
#include "Pitch.h"
namespace intona {
constexpr int PresetMenu = 599, PresetFirst = 600;
struct VocalPreset {
  const char *name;
  int ms, flex, amount, human, vibrato, formant;
  int depth = 0, hz = 5, onset = 250;
  int partA = 4, partB = 7, level = 0;
  bool classic = false;
};
inline constexpr VocalPreset bank[] = {
  // Time in ms, control levels in percent, formants and parts in semitones.
  {"Default",     12,  0,100, 0,  0, 0},
  {"Natural",     40, 35, 85,25,  0, 0},
  {"Hard tune",    0,  0,100, 0,  0, 0, 0,5,250,4,7,0,true},
  {"Triad",       12,  0,100, 0,  0, 0, 0,5,250,4,7,50},
  {"Pop Lead",     8,  8, 98,10,-12, 0},
  {"Warm Verse",  33, 25, 90,30, 10,-1},
  {"Bright Hook", 14, 12, 96,14, -6, 1},
  {"Soft Ballad", 58, 44, 80,42, 22, 0},
  {"Late Vibrato",22, 18, 92,12,  0, 0,16,5,380},
  {"Low Double",  20, 15, 92,16,  0, 0, 0,5,250,-12,0,19},
  {"High Double", 16, 10, 96,12,  0, 0, 0,5,250,12,0,14},
  {"Open Fifth",  12,  6, 98, 8,  0, 0, 0,5,250,7,0,23},
  {"Octave Stack",10,  0,100, 0,  0, 0, 0,5,250,-12,12,16},
  {"Neon Pulse",   0,  0,100, 0,  0, 1,24,7,110,4,7,0,true}
};
constexpr int presetCount = sizeof(bank) / sizeof(bank[0]);

inline Values presetSettings(int index) {
  auto p = defaults();
  const auto &s = bank[index];
  p[Speed] = s.ms / 400.;
  p[Flex] = s.flex / 100.;
  p[Amount] = s.amount / 100.;
  p[Human] = s.human / 100.;
  p[Natural] = (100 + s.vibrato) / 200.;
  p[Formant] = (4 + s.formant) / 8.;
  p[Depth] = s.depth / 100.;
  p[Rate] = (s.hz - 2) / 8.;
  p[Onset] = s.onset / 1000.;
  p[PartA] = (s.partA + 12) / 24.;
  p[PartB] = (s.partB + 12) / 24.;
  p[Harmony] = s.level != 0;
  if (s.level) p[Level] = s.level / 100.;
  p[Classic] = s.classic;
  return p;
}
inline bool presetControl(int j) {
  return (j >= Speed && j <= Formant) || (j >= Tracking && j <= Onset);
}
// Derive the label from actual state so restore, automation and undo agree.
inline int matchedPreset(const Values &p) {
  for (int i = 0; i < presetCount; ++i) {
    auto v = presetSettings(i);
    bool same = true;
    for (int j = Speed; j <= Onset; ++j)
      if (presetControl(j) && std::abs(p[j]-v[j]) > .00001) {
        same = false;
        break;
      }
    if (same) return i;
  }
  return -1;
}
} // namespace intona
