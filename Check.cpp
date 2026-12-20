#include "Controls.h"
#include <vector>
#include <cstdlib>
#include <iostream>
using namespace intona;
void verify(bool ok, int line) {
  if (!ok)
    std::cerr << "Check failed at " << line << "\n";
  if (!ok)
    std::exit(1);
}
#define check(x) verify(x, __LINE__)
int main() {
  static Engine engine;
  Controls library;
  auto patch = defaults();
  patch[Root] = 3./11;
  patch[Mix] = .8;
  patch[Scale] = 2./6;
  patch[Voice] = 1;
  for (int i=0;i<presetCount;++i) {
    library.apply(patch,nullptr,PresetFirst+i);
    check(matchedPreset(patch)==i);
    check(patch[Root]==3./11 && patch[Voice]==1 && patch[Mix]==.8 && patch[Scale]==2./6);
    for (auto v:patch) check(v>=0 && v<=1);
  }
  library.apply(patch,nullptr,NextPreset);
  check(matchedPreset(patch)==0);
  library.apply(patch,nullptr,Undo);
  check(matchedPreset(patch)==presetCount-1);
  library.apply(patch,nullptr,Redo);
  check(matchedPreset(patch)==0);
  library.apply(patch,nullptr,PrevPreset);
  check(matchedPreset(patch)==presetCount-1);
  // A brief shallow slip on a centered A4 should stay on A4. Sustained
  // motion and a clear deliberate semitone must still change targets.
  for (double direction : {-1., 1.}) {
    auto settings = defaults();
    engine.reset(48000);
    float x, y;
    float *in[] = {&x}, *out[] = {&y};
    double phase = 0;
    auto sing = [&](double cents, int ms) {
      for (int i = 0; i < 48 * ms; ++i) {
        phase += 6.283185307 * 440 * std::exp2(direction * cents / 1200) / 48000;
        x = float(.5 * sin(phase));
        engine.tick(settings, in, out, 1, 0);
        check(std::abs(y) <= .51);
      }
      return direction * (engine.pitch + engine.correction() - 69);
    };
    check(std::abs(sing(0, 350)) < .03);
    check(std::abs(sing(70, 45)) < .08);
    check(std::abs(sing(0, 300)) < .03);
    check(std::abs(sing(70, 165) - 1) < .05);
    check(std::abs(sing(0, 300)) < .03);
    check(std::abs(sing(100, 50) - 1) < .08);
  }
  Values p = defaults();
  p[Scale] = 1. / 6;
  check(!allowed(p, 1) && allowed(p, 4) && target(p, 61.2) == 62);
  p[Scale] = 1;
  std::fill(p.begin() + Notes, p.begin() + Detected, 0);
  check(target(p, 69) == -1);
  for (int rate : {44100, 48000, 96000, 192000})
    for (double hz : {108., 218., 447., 675.}) {
      p = defaults();
      p[Speed] = 0;
      engine.reset(rate);
      int count = 0;
      float prev = 0, x, y;
      float *in[] = {&x};
      float *out[] = {&y};
      for (int i = 0; i < rate; i++) {
        x = float(.5 * sin(6.283185307 * hz * i / rate));
        engine.tick(p, in, out, 1, 0);
        check(std::isfinite(y) && std::abs(y) < .51);
        if (i > rate / 2 && prev < 0 && y >= 0)
          count++;
        prev = y;
      }
      double expected =
          440 * std::exp2(std::round(12 * std::log2(hz / 440)) / 12);
      std::cout << rate << " " << hz << " -> " << count * 2 << " expected "
                << expected << "\n";
      check(std::abs(count * 2 - expected) < 2.5);
    }
  engine.reset(48000);
  p[Bypass] = 1;
  for (int i = 0; i < 4000; i++) {
    float a = i == 0 ? 1.f : 0.f, b = -a;
    float *buf[] = {&a, &b};
    engine.tick(p, buf, buf, 2, 0);
    check(a == (i == 720 ? 1.f : 0.f) && b == -a);
  }
  check(!engine.pitch);
  // Stereo gain linking and ceiling for over-range floating point speech peaks.
  p = defaults();
  engine.reset(48000);
  double maximum = 0;
  for (int i = 0; i < 9000; i++) {
    float a = i % 1300 < 100 ? 1.6f : .01f, b = -.5f * a;
    float *buf[] = {&a, &b};
    engine.tick(p, buf, buf, 2, 0);
    maximum = std::max(maximum, std::abs(double(a)));
    check(b == -.5f * a);
  }
  check(maximum > .9 && maximum <= .94001);
  static Graph graph;
  Controls ui;
  p = defaults();
  ui.command(p, &graph, AutoKey);
  check(!choice(p, Scale));
  int frame = 0;
  for (int n : {60, 60, 62, 64, 65, 67, 69, 71, 72, 72})
    for (int i = 0; i < 35; i++)
      graph.trace[frame++] = n * 100;
  ui.command(p, &graph, AutoKey);
  check(choice(p, Root) == 0 && choice(p, Scale) == 1);
  ui.command(p, &graph, LearnRange);
  check(choice(p, Voice) == 2);
  ui.command(p, &graph, LearnScale);
  check(choice(p, Scale) == 6 && !allowed(p, 61) && allowed(p, 60));
  ui.command(p, &graph, MidiLearn);
  engine.note(62, true, &graph);
  engine.note(65, true, &graph);
  ui.command(p, &graph, MidiLearn);
  check(allowed(p, 62) && allowed(p, 65) && !allowed(p, 60));
  ui.command(p, &graph, AllSet);
  ui.command(p, &graph, ToggleOctave);
  ui.command(p, &graph, Keyboard + 24);
  check(!allowed(p, 60) && allowed(p, 72));
  ui.command(p, &graph, BypassMode);
  ui.command(p, &graph, Keyboard + 24);
  check(bypassed(p, 60) && !bypassed(p, 72));
  constexpr double pi2 = 6.283185307179586;
  std::vector<float> result(48000);
  auto render = [&](double wobble = 0, double noise = 0) {
    engine.reset(48000);
    double phase = 0, sum = 0;
    unsigned seed = 123;
    if (p[Midi])
      engine.note(70, true, &graph);
    for (int i = 0; i < 48000; i++) {
      seed = 1664525u * seed + 1013904223u;
      phase += pi2 * (440 + wobble * std::sin(pi2 * 5 * i / 48000)) / 48000;
      float x = float(.5 * sin(phase) + noise * (seed / 4294967296. - .5));
      float *a[] = {&x};
      engine.tick(p, a, a, 1, 0);
      check(std::isfinite(x) && std::abs(x) <= 1.01);
      result[i] = x;
      if (i > 24000)
        sum += std::abs(engine.correction());
    }
    return sum / 24000;
  };
  auto magnitude = [&](double hz) {
    double x = 0, y = 0;
    for (int i = 24000; i < 48000; i++) {
      x += result[i] * cos(pi2 * hz * i / 48000);
      y += result[i] * sin(pi2 * hz * i / 48000);
    }
    return sqrt(x * x + y * y) / 12000;
  };
  p = defaults();
  p[Speed] = 0;
  p[Transpose] = 19. / 24;
  render();
  std::cout << "Transpose 659 Hz " << magnitude(659.255) << "\n";
  check(magnitude(659.255) > .38 && magnitude(440) < .01);
  p[Transpose] = 0;
  render();
  std::cout << "Octave down " << magnitude(220) << "\n";
  check(magnitude(220) > .33);
  p[Transpose] = 1;
  render();
  std::cout << "Octave up " << magnitude(880) << "\n";
  check(magnitude(880) > .33);
  p[Transpose] = .5;
  p[Harmony] = 1;
  render();
  std::cout << "Harmony " << magnitude(440) << " " << magnitude(554.36) << " "
            << magnitude(659.255) << "\n";
  check(magnitude(440) > .20 && magnitude(554.36) > .06 &&
        magnitude(659.255) > .06);
  p[Harmony] = 0;
  p[Midi] = 1;
  render();
  check(magnitude(466.16) > .37);
  p[Midi] = 0;
  p[Tracking] = 0;
  render(0, .75);
  double strict = engine.pitch;
  p[Tracking] = 1;
  render(0, .75);
  std::cout << "Tracking " << strict << " " << engine.pitch << "\n";
  check(!strict && engine.pitch);
  p = defaults();
  p[Speed] = 0;
  auto normal = render(6);
  p[Natural] = 1;
  auto expressive = render(6);
  std::cout << "Vibrato correction " << normal << " " << expressive << "\n";
  check(expressive < normal * .8);
  p = defaults();
  p[Depth] = .5;
  p[Speed] = 0;
  check(render() > .2);
}
