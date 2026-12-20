#pragma once
#include "Graph.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace intona {
enum {
  Root,
  Scale,
  Voice,
  Ref,
  Mix,
  Speed,
  Flex,
  Amount,
  Human,
  Formant,
  Bypass,
  Notes,
  Detected = Notes + 12,
  Delta,
  Tracking,
  Transpose,
  Natural,
  Harmony,
  Level,
  PartA,
  PartB,
  Classic,
  Ignore,
  FormOn,
  Depth,
  Rate,
  Onset,
  Latch,
  Midi,
  Pass,
  Octave = Pass + 12,
  Count = Octave + 48
};
constexpr int masks[] = {4095, 2741, 1453, 2477, 661, 1193, 4095};
constexpr const char *names[] = {"Key",
                                 "Scale",
                                 "Voice",
                                 "Reference",
                                 "Mix",
                                 "Retune Speed",
                                 "Flex",
                                 "Correction",
                                 "Humanize",
                                 "Formant",
                                 "Bypass",
                                 "C",
                                 "C#",
                                 "D",
                                 "D#",
                                 "E",
                                 "F",
                                 "F#",
                                 "G",
                                 "G#",
                                 "A",
                                 "A#",
                                 "B",
                                 "Input pitch",
                                 "Pitch shift",
                                 "Tracking",
                                 "Transpose",
                                 "Natural Vibrato",
                                 "Harmony Player",
                                 "Harmony mix",
                                 "Voice A",
                                 "Voice B",
                                 "Classic",
                                 "Ignore Vibrato",
                                 "Formant enabled",
                                 "Depth",
                                 "Rate",
                                 "Delay",
                                 "Latch",
                                 "MIDI to Notes"};
constexpr const char *scales[] = {"Chromatic",   "Major",       "Minor",
                                  "Harm. minor", "Major pent.", "Minor pent.",
                                  "Custom"};
constexpr const char *voices[] = {"Wide", "Low male", "Alto / Tenor",
                                  "Soprano"};
constexpr int limits[] = {11, 6,  3, 40, 100, 400, 100, 100,  100, 8,
                          1,  1,  1, 1,  1,   1,   1,   1,    1,   1,
                          1,  1,  1, 1,  1,   100, 24,  200,  1,   100,
                          24, 24, 1, 1,  1,   100, 8,   1000, 1,   1};
inline int minimum(int id) {
  return id == Ref                                       ? 420
         : id == Formant                                 ? -4
         : id == Natural                                 ? -100
         : id == Rate                                    ? 2
         : id == Transpose || id == PartA || id == PartB ? -12
                                                         : 0;
}
inline bool toggleParam(int id) {
  return (id >= Bypass && id < Detected) || id == Harmony || id == Classic ||
         id == Ignore || id == FormOn || id == Latch || id == Midi ||
         (id >= Pass && id < Octave);
}
inline bool stepped(int id) {
  return id == Transpose || id == PartA || id == PartB || id == Rate;
}
inline bool writable(int id) {
  return id >= 0 && id < Count && id != Detected && id != Delta;
}
using Values = std::array<double, Count>;
inline Values defaults() {
  Values p = {0, 0, 0, .5, 1, .03, 0, 1, 0, .5, 0};
  std::fill(p.begin() + Notes, p.begin() + Detected, 1.);
  p[Delta] = p[Transpose] = p[Tracking] = p[Natural] = .5;
  p[PartA] = 16. / 24;
  p[PartB] = 19. / 24;
  p[Level] = .35;
  p[FormOn] = 1;
  p[Rate] = .375;
  p[Onset] = .25;
  return p;
}
inline int choice(const Values &p, int id) {
  return int(std::round(p[id] * limits[id]));
}
inline int overrideAt(const Values &p, int n) {
  return n >= 36 && n < 84 ? int(std::round(p[Octave + n - 36] * 3)) : 0;
}
inline bool bypassed(const Values &p, int n) {
  int o = overrideAt(p, n);
  return o ? o == 3 : p[Pass + n % 12] >= .5;
}
inline bool allowed(const Values &p, int n) {
  int o = overrideAt(p, n);
  if (o)
    return o == 1;
  if (p[Pass + n % 12] >= .5)
    return false;
  int s = choice(p, Scale);
  return s == 6 ? p[Notes + n % 12] >= .5
                : (masks[s] >> ((n + 12 - choice(p, Root)) % 12)) & 1;
}
inline int target(const Values &p, double note) {
  int best = -1;
  double d = 12;
  for (int i = int(note) - 6; i <= int(note) + 6; i++)
    if (i >= 0 && allowed(p, i) && std::abs(note - i) < d) {
      best = i;
      d = std::abs(note - i);
    }
  return best;
}
class Engine {
  static constexpr int mask = 65535;
  float ring[2][mask + 1]{};
  struct Grain {
    double phase = 0, older = 0, newer = 0, drift = 0;
  };
  Grain grains[3]{};
  double color = 1, center = 0, slow = 0, fast = 0, modulation = 0, vphase = 0,
         trans = 0, gains[2]{};
  int midiHeld = 0;
  double safetyGain = 1, peakTarget = 1, confidence = 0;
  int peakHold = 0, slipHops = 0, centeredHops = 0, anchorAge = 100;
  bool priorAuto = false;

  int counts[128]{};
  int midiPitch = -1;

  double rate = 48000, period = 200, shift = 0, goal = 0, held = 0, smooth = 0,
         wet = 0;
  int pos = 0, until = 0, last = -1;
  double sample(int c, double age) const {
    int a = int(age);
    double x = ring[c][(pos - a) & mask];
    return x + (age - a) * (ring[c][(pos - a - 1) & mask] - x);
  }
  // Analyze around the delayed output time with normalized autocorrelation.
  double detect(int voice, double threshold) {
    constexpr double lo[] = {65, 65, 100, 165}, hi[] = {1100, 360, 700, 1100};
    int stride = std::max(1, int(std::ceil(rate / 15000))),
        len = int(rate * .017 / stride);
    int end = int(rate / (stride * lo[voice])) + 2;
    double x[640]{}, corr[256]{}, energy = 0, mean = 0;
    for (int i = 0; i < len + end; i++) {
      for (int j = 0; j < stride; j++)
        x[i] += ring[0][(pos - i * stride - j) & mask] / double(stride);
      mean += x[i];
    }
    mean /= len + end;
    for (int i = 0; i < len + end; i++) {
      x[i] -= mean;
      if (i < len)
        energy += x[i] * x[i];
    }
    if (energy < len * 1e-6)
      return 0;
    // Remove rumble before peak selection, leaving harmonic timing intact.
    double dc = 0;
    energy = 0;
    double alpha = 1 - std::exp(-6.283185307 * 165 * stride / rate);
    for (int i = len + end - 1; i >= 0; i--) {
      dc += alpha * (x[i] - dc);
      x[i] -= dc;
      if (i < len)
        energy += x[i] * x[i];
    }
    if (energy < len * 6e-7)
      return 0;
    int best = 0;
    double bestScore = 0;
    for (int k = std::max(1, int(rate / (stride * hi[voice])) - 1); k <= end;
         k++) {
      double xy = 0, yy = 0;
      for (int i = 0; i < len; i++) {
        xy += x[i] * x[i + k];
        yy += x[i + k] * x[i + k];
      }
      corr[k] = 2 * xy / (energy + yy);
      if (k >= int(rate / (stride * hi[voice])) + 1 &&
          corr[k - 1] >
              threshold -
                  (pitch && std::abs((k - 1) * stride / period - 1) < .07
                       ? .075
                       : 0) &&
          corr[k - 1] > corr[k] && corr[k - 1] >= corr[k - 2]) {
        double agreement = pitch ? std::abs((k - 1) * stride / period - 1) : 1;
        double score = corr[k - 1] + (agreement < .065 ? .065 : 0);
        if (!best || score > bestScore + .075) {
          best = k - 1;
          bestScore = score;
        }
        if (corr[best] > .965)
          break;
      }
    }
    if (!best)
      return 0;
    confidence = corr[best];
    double a = corr[best - 1], b = corr[best], c = corr[best + 1];
    return stride * (best + .5 * (a - c) / (a - 2 * b + c));
  }
  void analyze(const Values &p, Graph *graph, int frame) {
    until = int(rate * .005);
    double t = rate < 8000 || rate > 384000
                   ? 0
                   : detect(choice(p, Voice), .94 - .44 * p[Tracking]);
    pitch = t ? 69 + 12 * std::log2(rate / t / (420 + 40 * p[Ref])) : 0;
    if (!t || !center || std::abs(pitch - center) > .85)
      center = fast = slow = pitch;
    center += .11 * (pitch - center);
    fast += .30 * (pitch - fast);
    slow += .055 * (pitch - slow);
    modulation = std::clamp(fast - slow, -.5, .5);
    int n = t ? target(p, p[Ignore] >= .5 ? center : pitch) : -1;
    if (!midiHeld && (p[Latch] < .5 || p[Midi] < .5))
      midiPitch = -1;
    // Keep a settled target across boundary vibrato, while still allowing
    // slides.
    if (n >= 0 && last >= 0 && n != last && allowed(p, last) &&
        std::abs(n - last) <= 3 &&
        std::abs(pitch - last) < std::abs(pitch - n) + .20)
      n = last;
    bool live = t && p[Midi] >= .5 && midiPitch >= 0;
    if (live)
      n = midiPitch;
    bool pass = t && bypassed(p, int(pitch + .5));
    if (graph)
      graph->capture(frame, pitch);
    double manual = graph && t ? graph->read(frame) : 0;
    if (manual)
      n = int(manual + .5);
    else if (pass && !live)
      n = -1;
    // Modern mode: once a note settles, give a shallow crossing of the
    // semitone boundary up to 55 ms to recover. A clear step wins immediately.
    bool automatic = n >= 0 && !manual && !live && p[Classic] < .5;
    if (automatic && priorAuto && last >= 0 && std::abs(pitch - last) < .20) {
      centeredHops = std::min(16, centeredHops + 1);
      if (centeredHops == 16)
        anchorAge = 0;
    } else {
      centeredHops = 0;
    }
    anchorAge = std::min(100, anchorAge + 1);
    bool settled = automatic && priorAuto && last >= 0 && held >= .14 &&
                   allowed(p, last) && confidence >= .82;
    if (settled && anchorAge <= 19 && std::abs(n - last) == 1 && std::abs(pitch - last) < .82) {
      if (++slipHops <= 11)
        n = last;
    } else {
      slipHops = 0;
    }
    if (!automatic || n != last) {
      anchorAge = 100;
      centeredHops = 0;
    }
    priorAuto = automatic;
    if (t)
      period = std::min(t, rate / 64);
    if (n != last)
      held = 0;
    last = n;
    held = std::min(1., held + .005);
    double distance = n < 0 ? 0 : n - pitch;
    double preserve = p[Flex] * std::max(0., 1 - std::abs(distance) / .5);
    goal = std::clamp(distance, -3., 3.) * p[Amount] * (1 - preserve) *
           (1 - p[Human] * std::clamp((held - .15) * 3, 0., 1.));
    double tau = n < 0
                     ? .004
                     : .4 * p[Speed] + .12 * p[Human] *
                                           std::clamp((held - .15) * 3, 0., 1.);
    // Follow developing drift more quickly, easing back near the target.
    // Flex, Humanize and positive vibrato preservation soften that response.
    if (settled && held >= .14) {
      double urgency = std::clamp((std::abs(distance) - .12) / .32, 0., 1.);
      tau *= 1 - .70 * urgency * (1 - p[Flex]) * (1 - p[Human]) *
                     std::min(1., 2 * (1 - p[Natural])) *
                     std::clamp((.25 - p[Speed]) / .20, 0., 1.);
    }
    if (p[Classic] >= .5 && n >= 0) {
      goal = std::clamp(distance, -3., 3.) * p[Amount];
      tau = .1 * p[Speed];
    }
    if (n >= 0 && !manual) {
      double amount = 2 * p[Natural] - 1;
      if (amount >= 0)
        goal += modulation * amount * std::clamp(held * 12., 0., 1.);
      else {
        goal += (-amount) * (std::clamp(distance, -3., 3.) - goal);
        tau *= 1 + amount;
      }
      vphase += .005 * (2 + choice(p, Rate));
      vphase -= std::floor(vphase);
      goal += p[Depth] * std::sin(6.283185307 * vphase) *
              std::clamp((held - p[Onset]) * 12., 0., 1.);
    }
    if (live) {
      goal = std::clamp(distance, -12., 12.);
      tau = .003;
    }
    if (manual) {
      goal = std::clamp(manual - pitch, -3., 3.);
      tau = .003;
    }
    smooth = tau > 0 ? 1 - std::exp(-1 / (rate * tau)) : 1;
  }

public:
  void note(int key, bool on, Graph *graph) {
    if (key < 0 || key > 127)
      return;
    if (on) {
      if (!counts[key])
        ++midiHeld;
      counts[key] = 1;
      midiPitch = key;
    } else if (counts[key]) {
      counts[key] = 0;
      --midiHeld;
      if (key == midiPitch && midiHeld)
        for (int k = 0; k < 128; k++)
          if (counts[k])
            midiPitch = k;
    }
    if (graph && graph->learning && on)
      graph->midiMask = graph->midiMask | (1 << (key % 12));
  }
  double pitch = 0, meterMix = 0;
  double correction() const { return shift * meterMix; }
  int latency() const { return int(rate * .015); }
  void reset(double r) {
    for (auto &g : grains)
      g = {};
    center = slow = fast = modulation = vphase = trans = gains[0] = gains[1] =
        0;
    safetyGain = peakTarget = 1;
    peakHold = slipHops = centeredHops = 0;
    anchorAge = 100;
    priorAuto = false;
    meterMix = 0;
    confidence = 0;
    midiHeld = 0;
    midiPitch = -1;
    std::fill_n(counts, 128, 0);
    color = 1;
    rate = r;
    pos = until = 0;
    pitch = shift = goal = held = wet = 0;
    last = -1;
    for (auto &ch : ring)
      std::fill_n(ch, mask + 1, 0.f);
  }
  void tick(const Values &p, float *const *in, float *const *out, int channels,
            int i, Graph *graph = nullptr, double timeline = 0) {
    double peak = 0;
    for (int c = 0; c < channels; c++) {
      ring[c][pos] = std::isfinite(in[c][i]) ? in[c][i] : 0;
      peak = std::max(peak, std::abs(double(ring[c][pos])));
    }
    // Reuse the pitch lookahead for stereo-linked peak protection. No make-up
    // gain.
    constexpr double ceiling = .94;
    if (peakHold > 0)
      --peakHold;
    else
      peakTarget = 1;
    if (peak > ceiling) {
      double needed = ceiling / peak;
      if (needed <= peakTarget) {
        peakTarget = needed;
        peakHold = 3 * latency() + 2;
      }
    }
    safetyGain += (peakTarget - safetyGain) *
                  std::min(1., (peakTarget < safetyGain ? 1800. : 12.) / rate);
    if (--until <= 0)
      analyze(p, graph,
              graph ? graph->index((timeline - latency()) / rate) : -1);
    shift += smooth * (goal - shift);
    // Fade through low-confidence consonants instead of switching abruptly.
    double clarity =
        std::clamp((confidence - (.94 - .44 * p[Tracking])) / .10, 0., 1.);
    wet += std::clamp((pitch && last >= 0 ? p[Mix] * clarity : 0) - wet,
                      -185 / rate, 155 / rate);
    // Two overlapping grains, spaced by the target period. Source positions
    // advance in whole input periods. Local read speed moves the envelope.
    meterMix = p[Bypass] >= .5 ? 0 : wet;
    double response = std::min(1., 200 / rate);
    trans += (choice(p, Transpose) - 12 - trans) * response;
    color += ((p[FormOn] >= .5 ? std::exp2((p[Formant] - .5) * 8 / 12) : 1.) -
              color) *
             response;
    double sum[2]{}, total = 0;
    for (int voice = 0; voice < 3; voice++) {
      int interval = voice ? choice(p, voice == 1 ? PartA : PartB) - 12 : 0;
      double gain = 1;
      if (voice) {
        double &g = gains[voice - 1];
        g += ((p[Harmony] >= .5 && interval ? p[Level] : 0.) - g) * response;
        if (g < 1e-5) {
          grains[voice] = {};
          continue;
        }
        gain = g;
      }
      total += gain;
      auto &grain = grains[voice];
      if (!wet)
        grain = {};
      auto &[phase, older, newer, drift] = grain;
      double ratio =
          std::exp2(std::clamp(shift + trans + interval, -12., 12.) / 12);
      double w = phase * phase * (3 - 2 * phase);
      for (int c = 0; c < channels; c++)
        sum[c] += gain * (sample(c, latency() + older) * (1 - w) +
                          sample(c, latency() + newer) * w);
      // Large intervals need some resampling to keep adjacent grains coherent.
      double speed =
          color *
          (p[FormOn] < .5 ? ratio : std::clamp(1., ratio * .82, ratio * 1.18));
      older += 1 - speed;
      newer += 1 - speed;
      drift += 1 - ratio;
      phase += ratio / period;
      if (phase >= 1) {
        phase -= 1;
        older = newer;
        drift -= period * std::round(drift / period);
        newer = drift + (speed - ratio) * period / ratio;
      }
      older = std::clamp(older, -.96 * latency(), 2. * latency());
      newer = std::clamp(newer, -.96 * latency(), 2. * latency());
    }
    double mixed[2]{}, maxSample = 0;
    for (int c = 0; c < channels; c++) {
      double dry = sample(c, latency());
      mixed[c] = dry + meterMix * (sum[c] / total - dry);
      maxSample = std::max(maxSample, std::abs(mixed[c]));
    }
    if (maxSample * safetyGain > ceiling)
      safetyGain = ceiling / maxSample;
    for (int c = 0; c < channels; c++)
      out[c][i] =
          float(mixed[c] * ((p[Bypass] >= .5 || p[Mix] == 0) ? 1 : safetyGain));
    pos = (pos + 1) & mask;
  }
};
} // namespace intona
