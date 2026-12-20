extern "C" void __wasm_call_ctors();
#include "Panel.h"
using namespace intona;
static Panel panel;
static Graph graph;
static double position = 0, frequency = 48000;
static Engine dsp;
static Values values;
static float audio[2][128];
#define API extern "C" __attribute__((visibility("default")))
API int init(int rate) {
  if (rate < 8000 || rate > 384000)
    return 0;
  __wasm_call_ctors();
  dsp.reset(rate);
  frequency = rate;
  position = 0;
  panel.graph = &graph;
  values = defaults();
  return dsp.latency();
}
API double *params() { return values.data(); }
API float *samples() { return audio[0]; }
API void render(int channels) {
  float *buf[] = {audio[0], audio[1]};
  for (int i = 0; i < 128; i++)
    dsp.tick(values, buf, buf, channels == 2 ? 2 : 1, i, &graph, position++);
  values[Detected] = dsp.pitch / 128;
  values[Delta] = .5 + dsp.correction() / 6;
}
API int draw(int x, int y) {
  panel.draw(values, x, y);
  return panel.size;
}
API int bankSize() { return presetCount; }
API int currentPreset() { return matchedPreset(values); }
API const char *presetName(int i) { return i >= 0 && i < presetCount ? bank[i].name : ""; }
API int hit() { return panel.hit; }
API Op *ops() { return panel.ops; }
API void flip(int id) {
  if (toggleParam(id))
    toggle(values, id);
}
API unsigned short *curve() { return graph.edit; }
API unsigned short *contour() { return graph.trace; }
API int mode() { return graph.active; }
API void enable(int on) { graph.active = !!on; }
API void seek(int sample) {
  position = sample;
  dsp.reset(frequency);
}
API void head(int frame) { graph.cursor = std::clamp(frame, 0, Frames - 1); }
API void resetHistory() {
  panel.past = panel.future = 0;
  panel.tools.reset();
}
API void remember() { panel.mark(values); }
API void command(int action, int x, int y, int move) {
  if (action >= MajorSet || toggleParam(action) ||
      (!graph.active && (action == Undo || action == Redo)))
    panel.apply(values, &graph, action);
  else
    panel.tools.action(graph, action, x, y, move);
}
API int paramKind(int id) {
  return !writable(id) ? 0 : toggleParam(id) ? 1 : stepped(id) ? 2 : 3;
}
API void midiNote(int n, int on) { dsp.note(n, on, &graph); }
API int learning() { return graph.learning; }
API int meterTick() { return panel.skin.lastTick; }
API unsigned *plate() {
  panel.skin.build();
  return panel.skin.pixels;
}
