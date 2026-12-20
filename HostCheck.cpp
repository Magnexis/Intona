#include "pluginterfaces/vst/ivstaudioprocessor.h"
#define NOMINMAX
#include "Pitch.h"
#include "pluginterfaces/gui/iplugview.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
#include "pluginterfaces/vst/ivstprocesscontext.h"
#include "public.sdk/source/common/memorystream.h"
#include "public.sdk/source/vst/hosting/hostclasses.h"
#include <cstdio>
#include "public.sdk/source/vst/hosting/parameterchanges.h"
#include "public.sdk/source/vst/hosting/eventlist.h"
#include <windows.h>
using namespace Steinberg;
using namespace Steinberg::Vst;
#define CHECK(x)                                                               \
  if (!(x)) {                                                                  \
    printf("Failed at line %d\n", __LINE__);                                   \
    return 1;                                                                  \
  }
#include "pluginterfaces/vst/ivsttransportcontrol.h"
// Host owns this fixture for the full editor lifetime.
struct TransportHost final : IComponentHandler, ITransportControl {
  int calls = 0, last = -1;
  bool accept = true, support = true;
  uint32 PLUGIN_API addRef() override { return 1; }
  uint32 PLUGIN_API release() override { return 1; }
  tresult PLUGIN_API queryInterface(const TUID id, void **obj) override {
    QUERY_INTERFACE(id, obj, FUnknown::iid, IComponentHandler)
    QUERY_INTERFACE(id, obj, IComponentHandler::iid, IComponentHandler)
    QUERY_INTERFACE(id, obj, ITransportControl::iid, ITransportControl)
    *obj = nullptr;
    return kNoInterface;
  }
  tresult PLUGIN_API beginEdit(ParamID) override { return kResultOk; }
  tresult PLUGIN_API performEdit(ParamID, ParamValue) override { return kResultOk; }
  tresult PLUGIN_API endEdit(ParamID) override { return kResultOk; }
  tresult PLUGIN_API restartComponent(int32) override { return kResultOk; }
  tresult PLUGIN_API isActionSupported(int32 a) override {
    return support && (a == PlaybackStart || a == PlaybackStop) ? kResultOk : kResultFalse;
  }
  tresult PLUGIN_API requestAction(int32 a, TransportPosition *pos) override {
    ++calls;
    if (!accept || pos) return kResultFalse;
    last = a;
    return kResultOk;
  }
};
int wmain(int argc, wchar_t **argv) {
  CHECK(argc == 2 || argc == 4)
  auto lib = LoadLibraryW(argv[1]);
  CHECK(lib)
  auto init = (bool (*)())GetProcAddress(lib, "InitDll");
  auto get = (IPluginFactory * (*)()) GetProcAddress(lib, "GetPluginFactory");
  CHECK(init && get && init())
  auto f = get();
  CHECK(f)
  PClassInfo info{};
  IComponent *fx = nullptr;
  IEditController *ui = nullptr;
  for (int i = 0; i < f->countClasses(); i++) {
    CHECK(f->getClassInfo(i, &info) == kResultOk)
    if (!strcmp(info.category, kVstAudioEffectClass))
      f->createInstance(info.cid, IComponent::iid, (void **)&fx);
    else
      f->createInstance(info.cid, IEditController::iid, (void **)&ui);
  }
  HostApplication host;
  CHECK(fx && ui && fx->initialize(&host) == kResultOk &&
        ui->initialize(nullptr) == kResultOk)
  FUnknownPtr<IConnectionPoint> a(fx), b(ui);
  CHECK(a && b && a->connect(b) == kResultOk && b->connect(a) == kResultOk)
  bool snapshot = argc == 4 && !wcscmp(argv[2], L"--snapshot");
  if (argc == 4 && !snapshot) {
    // Render 44.1 kHz mono float32 with a stationary offline transport.
    FILE *source = nullptr;
    FILE *out = nullptr;
    CHECK(!_wfopen_s(&source, argv[2], L"rb") && source)
    CHECK(!_wfopen_s(&out, argv[3], L"wb") && out)
    fseek(source, 0, SEEK_END);
    long remaining = ftell(source) / sizeof(float);
    rewind(source);
    FUnknownPtr<IAudioProcessor> processor(fx);
    SpeakerArrangement mono = SpeakerArr::kMono;
    ProcessSetup setup{kOffline, kSample32, 8192, 44100};
    CHECK(processor &&
          processor->setBusArrangements(&mono, 1, &mono, 1) == kResultOk)
    CHECK(processor->setupProcessing(setup) == kResultOk &&
          fx->setActive(true) == kResultOk)
    processor->setProcessing(true);
    ProcessContext ctx{};
    ctx.sampleRate = 44100;
    ProcessData block;
    block.processContext = &ctx;
    block.processMode = kOffline;
    AudioBusBuffers bus{};
    bus.numChannels = 1;
    float samples[8192];
    float *channels[] = {samples};
    bus.channelBuffers32 = channels;
    block.numInputs = block.numOutputs = 1;
    block.inputs = block.outputs = &bus;
    block.numSamples = 8192;
    long skip = processor->getLatencySamples();
    int batch=0;
    while (remaining > 0) {
      // Some offline renderers drain one latency block after the first buffer.
      block.numSamples = batch++==1 ? int(processor->getLatencySamples()) : 8192;
      std::fill_n(samples, 8192, 0.f);
      fread(samples, sizeof(float), block.numSamples, source);
      CHECK(processor->process(block) == kResultOk)
      long count = std::min(remaining, block.numSamples - skip);
      CHECK(fwrite(samples + skip, sizeof(float), count, out) == size_t(count))
      remaining -= count;
      skip = 0;
    }
    fclose(source);
    fclose(out);
    processor->setProcessing(false);
    fx->setActive(false);
    processor = nullptr;
    a->disconnect(b);
    b->disconnect(a);
    a = nullptr;
    b = nullptr;
    ui->terminate();
    fx->terminate();
    ui->release();
    fx->release();
    f->release();
    return 0;
  }
  MemoryStream s;
  CHECK(fx->getState(&s) == kResultOk)
  s.seek(4 + 8 * intona::Speed, 0, nullptr);
  double v = .025;
  s.write(&v, 8, nullptr);
  s.seek(0, 0, nullptr);
  CHECK(fx->setState(&s) == kResultOk)
  MemoryStream saved;
  fx->getState(&saved);
  saved.seek(0, 0, nullptr);
  CHECK(ui->setComponentState(&saved) == kResultOk &&
        ui->getParamNormalized(intona::Speed) == .025)
  v = 2;
  s.seek(4, 0, nullptr);
  s.write(&v, 8, nullptr);
  s.seek(0, 0, nullptr);
  CHECK(fx->setState(&s) != kResultOk)
  auto parent =
      CreateWindowW(L"STATIC", L"Host test", WS_POPUP, 0, 0, 900, 536, nullptr,
                    nullptr, GetModuleHandle(nullptr), nullptr);
  TransportHost transport;
  CHECK(ui->setComponentHandler(&transport) == kResultOk)
  auto view = ui->createView(ViewType::kEditor);
  CHECK(parent && view &&
        view->attached(parent, kPlatformTypeHWND) == kResultOk)
  HWND child = GetWindow(parent, GW_CHILD);
  CHECK(child)
  SendMessage(child, WM_PAINT, 0, 0);
  // Ask this plug-in instance to paint into memory. No screen capture.
  HDC dc = CreateCompatibleDC(nullptr);
  BITMAPINFO bi{};
  auto &h = bi.bmiHeader;
  h.biSize = sizeof(h);
  h.biWidth = 900;
  h.biHeight = -536;
  h.biPlanes = 1;
  h.biBitCount = 32;
  void *pixels = nullptr;
  auto bitmap = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &pixels, nullptr, 0);
  CHECK(dc && bitmap && pixels)
  auto oldBitmap = SelectObject(dc, bitmap);
  SendMessage(child, WM_PRINTCLIENT, reinterpret_cast<WPARAM>(dc), PRF_CLIENT);
  GdiFlush();
  int amber = 0, cyan = 0;
  for (int y = 0; y < 26; ++y)
    for (int x = 8; x < 40; ++x) {
      auto pixel = static_cast<unsigned *>(pixels)[y * 900 + x];
      if ((pixel >> 16 & 255) > 225 && (pixel & 255) < 190) ++amber;
      if ((pixel & 255) > 195 && (pixel >> 8 & 255) > 135) ++cyan;
    }
  CHECK(amber >= 5 && cyan > 30)
  if (snapshot) {
    FILE *image = nullptr;
    CHECK(!_wfopen_s(&image, argv[3], L"wb") && image)
    CHECK(fwrite(pixels, 4, 900 * 536, image) == 900 * 536)
    fclose(image);
  }
  SelectObject(dc, oldBitmap);
  DeleteObject(bitmap);
  DeleteDC(dc);
  SendMessage(child, WM_LBUTTONDOWN, 0, MAKELPARAM(107, 386));
  CHECK(ui->getParamNormalized(intona::Notes) == 0 &&
        ui->getParamNormalized(intona::Scale) == 1)
  auto press = [&](int x, int y) {
    SendMessage(child, WM_LBUTTONDOWN, 0, MAKELPARAM(x, y));
  };
  // Wrap backward from Default to Neon Pulse and forward again.
  press(214, 12);
  CHECK(ui->getParamNormalized(intona::Classic) == 1 &&
        ui->getParamNormalized(intona::Depth) > .23)
  press(338, 12);
  CHECK(ui->getParamNormalized(intona::Classic) == 0 &&
        ui->getParamNormalized(intona::Depth) == 0)
  press(415, 48);
  CHECK(transport.last == ITransportControl::PlaybackStart)
  press(485, 48);
  CHECK(transport.last == ITransportControl::PlaybackStop)
  transport.accept = false;
  press(415, 48);
  CHECK(transport.calls == 3 && transport.last == ITransportControl::PlaybackStop)
  transport.support = false;
  press(415, 48);
  CHECK(transport.calls == 3)
  transport.support = transport.accept = true;
  printf("Transport play, pause, rejected and unsupported requests passed\n");
  press(620, 76);
  CHECK(ui->getParamNormalized(intona::Harmony) == 1)
  press(620, 76);
  CHECK(ui->getParamNormalized(intona::Harmony) == 0)
  press(770, 60);
  SendMessage(child, WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(770, 15));
  SendMessage(child, WM_LBUTTONUP, 0, MAKELPARAM(770, 15));
  CHECK(ui->getParamNormalized(intona::Transpose) == .75)
  press(648, 216);
  SendMessage(child, WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(648, 171));
  SendMessage(child, WM_LBUTTONUP, 0, MAKELPARAM(648, 171));
  CHECK(ui->getParamNormalized(intona::Natural) == .75)
  SendMessage(child, WM_LBUTTONDOWN, 0, MAKELPARAM(485, 75));
  SendMessage(child, WM_LBUTTONDOWN, 0, MAKELPARAM(60, 270));
  SendMessage(child, WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(265, 270));
  SendMessage(child, WM_LBUTTONUP, 0, MAKELPARAM(265, 270));
  MemoryStream edited;
  CHECK(fx->getState(&edited) == kResultOk)
  edited.seek(4 + 8 * intona::Detected, 0, nullptr);
  int16 enabled = 0, note = 0;
  edited.read(&enabled, 2, nullptr);
  edited.seek(4 * 50, 1, nullptr);
  edited.read(&note, 2, nullptr);
  CHECK(enabled == 1 && note == 7000)
  edited.seek(0, 0, nullptr);
  CHECK(fx->setState(&edited) == kResultOk) {
    FUnknownPtr<IAudioProcessor> processor(fx);
    ProcessSetup setup{kRealtime, kSample32, 480, 48000};
    CHECK(processor && processor->setupProcessing(setup) == kResultOk)
    CHECK(fx->setActive(true) == kResultOk)
    processor->setProcessing(true);
    ProcessContext context{};
    context.sampleRate = 48000;
    context.state = ProcessContext::kPlaying;
    float left[480], right[480];
    float *stereo[] = {left, right};
    AudioBusBuffers bus{};
    bus.numChannels = 2;
    bus.channelBuffers32 = stereo;
    ProcessData block;
    block.numInputs = block.numOutputs = 1;
    block.inputs = block.outputs = &bus;
    block.numSamples = 480;
    block.processContext = &context;
    for (int seconds : {0, 4, 0}) {
      int crossings = 0;
      float prev = 0;
      for (int k = 0; k < 90; k++) {
        context.projectTimeSamples = seconds * 48000 + k * 480;
        for (int i = 0; i < 480; i++)
          left[i] = right[i] =
              float(.4 * sin(6.283185307 * 447 * (k * 480 + i) / 48000));
        CHECK(processor->process(block) == kResultOk)
        if (k >= 40)
          for (float y : left) {
            if (prev < 0 && y >= 0)
              crossings++;
            prev = y;
          }
      }
      printf("At %d s measured %d Hz\n", seconds, 2 * crossings);
      CHECK(std::abs(crossings * 2 - (seconds ? 440 : 466)) <= 3)
    }
    ParameterChanges params(3);
    EventList list(2);
    block.inputParameterChanges = &params;
    block.inputEvents = &list;
    for (int pass = 0; pass < 2; pass++) {
      int32 index = 0;
      params.clearQueue();
      params.addParameterData(intona::Transpose, index)
          ->addPoint(0, pass ? .5 : .75, index);
      params.addParameterData(intona::Midi, index)->addPoint(0, pass, index);
      if (pass) {
        Event event{};
        event.type = Event::kNoteOnEvent;
        event.noteOn.pitch = 72;
        event.noteOn.velocity = 1;
        list.addEvent(event);
      }
      int count = 0;
      float prev = 0;
      for (int k = 0; k < 90; k++) {
        context.projectTimeSamples = (10 + pass) * 48000 + k * 480;
        for (int i = 0; i < 480; i++)
          left[i] = right[i] =
              float(.4 * sin(6.283185307 * 447 * (k * 480 + i) / 48000));
        CHECK(processor->process(block) == kResultOk)
        list.clear();
        params.clearQueue();
        if (k >= 40)
          for (float value : left) {
            if (prev < 0 && value >= 0)
              count++;
            prev = value;
          }
      }
      printf("Host %s measured %d Hz\n", pass ? "MIDI" : "transpose",
             count * 2);
      CHECK(std::abs(count * 2 - (pass ? 523 : 622)) <= 3)
    }
    processor->setProcessing(false);
    fx->setActive(false);
    // Recreate offline hosts that repeat the same project timestamp on every
    // block.
    setup.maxSamplesPerBlock = 8192;
    CHECK(processor->setupProcessing(setup) == kResultOk)
    CHECK(fx->setActive(true) == kResultOk)
    processor->setProcessing(true);
    context.state = 0;
    context.projectTimeSamples = 0;
    float a8192[8192], b8192[8192];
    float *large[] = {a8192, b8192};
    bus.channelBuffers32 = large;
    block.numSamples = 8192;
    int32 indexForBlock = 0;
    params.addParameterData(intona::Midi, indexForBlock)
        ->addPoint(0, 0, indexForBlock);
    params.addParameterData(intona::Bypass, indexForBlock)
        ->addPoint(0, 1, indexForBlock);
    for (int i = 0; i < 10; i++) {
      for (int j = 0; j < 8192; j++) {
        a8192[j] = float(.25 + .1 * std::sin((i * 8192 + j) * .037));
        b8192[j] = -a8192[j];
      }
      CHECK(processor->process(block) == kResultOk)
      for (int j = 0; j < 8192; j++) {
        int t = i * 8192 + j - int(processor->getLatencySamples());
        CHECK(a8192[j] ==
                  (t < 0 ? 0.f : float(.25 + .1 * std::sin(t * .037))) &&
              a8192[j] == -b8192[j])
      }
    }
    printf("Repeated clock: 10 blocks sample-exact after latency\n");
    processor->setProcessing(false);
    fx->setActive(false);
  }
  CHECK(view->removed() == kResultOk)
  view->release();
  DestroyWindow(parent);
  a->disconnect(b);
  b->disconnect(a);
  a = nullptr;
  b = nullptr;
  ui->terminate();
  fx->terminate();
  ui->release();
  fx->release();
  f->release();
  auto done = (bool (*)())GetProcAddress(lib, "ExitDll");
  CHECK(done && done())
  FreeLibrary(lib);
  printf("Editor, custom scale and state checks passed.\n");
}
