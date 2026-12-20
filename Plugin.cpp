#define NOMINMAX
#include "Pitch.h"
#include "base/source/fstreamer.h"
#include "pluginterfaces/base/ustring.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"
#include "public.sdk/source/common/pluginview.h"
#include "public.sdk/source/main/pluginfactory.h"
#include "public.sdk/source/vst/vstaudioeffect.h"
#include "public.sdk/source/vst/vsteditcontroller.h"
#include <windows.h>
#include <commctrl.h>
#include <string>
#include <cstdio>
#include "pluginterfaces/vst/ivstevents.h"
#include <memory>
#include <mutex>
#include <map>
#include "pluginterfaces/vst/ivstprocesscontext.h"
#include "pluginterfaces/vst/ivstmessage.h"

using namespace Steinberg;
using namespace Steinberg::Vst;
using namespace intona;
#include "pluginterfaces/vst/ivsttransportcontrol.h"
#include "Editor.h"
static const FUID fxID(0x94ED50B2, 0x95414599, 0xB87286CE, 0x2A4A1613);
static const FUID uiID(0x48FBD234, 0x74104B69, 0xA5700B34, 0x59D47B23);
// Pair in-process VST3 peers by opaque IDs, never by host-provided pointers.
static std::mutex linkMutex;
static std::map<int64, std::weak_ptr<Graph>> links;
static std::atomic<int64> sequence{0};
static bool loadState(IBStream *s, Values &p, Graph *graph = nullptr) {
  if (!s)
    return false;
  IBStreamer r(s, kLittleEndian);
  int32 v;
  Values tmp = defaults();
  if (!r.readInt32(v) || (v < 1 || v > 3))
    return false;
  for (int i = 0; i < Detected; i++)
    if (!r.readDouble(tmp[i]) || !(tmp[i] >= 0 && tmp[i] <= 1))
      return false;
  auto data = std::make_unique<Graph>();
  if (v >= 2) {
    int16 enabled;
    if (!r.readInt16(enabled) || enabled < 0 || enabled > 1)
      return false;
    data->active = enabled;
    for (int i = 0; i < Frames; i++) {
      int16 note, trace;
      if (!r.readInt16(note) || !r.readInt16(trace) || note < 0 ||
          note > 12700 || trace < 0 || trace > 12700)
        return false;
      data->edit[i] = note;
      data->trace[i] = trace;
    }
  }
  if (v == 3)
    for (int i = Tracking; i < Count; i++)
      if (!r.readDouble(tmp[i]) || !(tmp[i] >= 0 && tmp[i] <= 1))
        return false;
  if (graph) {
    for (int i = 0; i < Frames; i++) {
      graph->edit[i] = data->edit[i].load();
      graph->trace[i] = data->trace[i].load();
    }
    graph->active = data->active.load();
    graph->cursor = 0;
  }
  p = tmp;
  return true;
}
class Fx final : public AudioEffect {
  Engine dsp;
  Values p = defaults();

public:
  std::shared_ptr<Graph> graph = std::make_shared<Graph>();
  int64 token = ++sequence;
  double next = 0, previousPosition = -1;
  bool haveTime = false;
  Fx() {
    setControllerClass(uiID);
    processContextRequirements.needTransportState();
    std::lock_guard<std::mutex> lock(linkMutex);
    links[token] = graph;
  }
  ~Fx() {
    std::lock_guard<std::mutex> lock(linkMutex);
    links.erase(token);
  }
  tresult PLUGIN_API connect(IConnectionPoint *peer) override {
    auto result = AudioEffect::connect(peer);
    if (result == kResultOk) {
      if (auto m = allocateMessage()) {
        m->setMessageID("Intona.Graph.2");
        m->getAttributes()->setInt("instance", token);
        sendMessage(m);
        m->release();
      }
    }
    return result;
  }
  static FUnknown *make(void *) {
    return static_cast<IAudioProcessor *>(new Fx);
  }
  tresult PLUGIN_API initialize(FUnknown *h) override {
    auto r = AudioEffect::initialize(h);
    if (r != kResultOk)
      return r;
    addEventInput(STR16("Notes"));
    addAudioInput(STR16("Vocal"), SpeakerArr::kStereo);
    addAudioOutput(STR16("Output"), SpeakerArr::kStereo);
    return r;
  }
  tresult PLUGIN_API setBusArrangements(SpeakerArrangement *a, int32 na,
                                        SpeakerArrangement *b,
                                        int32 nb) override {
    if (na != 1 || nb != 1 || *a != *b ||
        (*a != SpeakerArr::kMono && *a != SpeakerArr::kStereo))
      return kResultFalse;
    return AudioEffect::setBusArrangements(a, na, b, nb);
  }
  tresult PLUGIN_API setupProcessing(ProcessSetup &s) override {
    if (!(s.sampleRate >= 1000 && s.sampleRate <= 1300000))
      return kResultFalse;
    dsp.reset(s.sampleRate);
    return AudioEffect::setupProcessing(s);
  }
  tresult PLUGIN_API setActive(TBool active) override {
    next = 0;
    haveTime = false;
    if (active && processSetup.sampleRate >= 1000)
      dsp.reset(processSetup.sampleRate);
    return AudioEffect::setActive(active);
  }
  uint32 PLUGIN_API getLatencySamples() override { return dsp.latency(); }
  uint32 PLUGIN_API getTailSamples() override { return dsp.latency() * 2; }
  tresult PLUGIN_API getState(IBStream *s) override {
    if (!s)
      return kResultFalse;
    IBStreamer w(s, kLittleEndian);
    if (!w.writeInt32(3))
      return kResultFalse;
    for (int i = 0; i < Detected; i++)
      if (!w.writeDouble(p[i]))
        return kResultFalse;
    if (!w.writeInt16(graph->active))
      return kResultFalse;
    for (int i = 0; i < Frames; i++)
      if (!w.writeInt16(graph->edit[i]) || !w.writeInt16(graph->trace[i]))
        return kResultFalse;
    for (int i = Tracking; i < Count; i++)
      if (!w.writeDouble(p[i]))
        return kResultFalse;
    return kResultOk;
  }
  tresult PLUGIN_API setState(IBStream *s) override {
    return loadState(s, p, graph.get()) ? kResultOk : kResultFalse;
  }
  tresult PLUGIN_API process(ProcessData &d) override {
    if (auto changes = d.inputParameterChanges)
      for (int i = 0; i < changes->getParameterCount(); i++) {
        auto q = changes->getParameterData(i);
        int32 offset;
        double v;
        if (q && q->getParameterId() < Count && writable(q->getParameterId()) &&
            q->getPointCount() &&
            q->getPoint(q->getPointCount() - 1, offset, v) == kResultTrue &&
            v >= 0 && v <= 1)
          p[q->getParameterId()] = v;
      }
    if (!d.numInputs || !d.numOutputs || d.numSamples <= 0)
      return kResultOk;
    int ch = d.inputs[0].numChannels;
    if (ch < 1 || ch > 2 || ch != d.outputs[0].numChannels ||
        d.symbolicSampleSize != kSample32)
      return kResultFalse;
    // Offline hosts sometimes send a constant project clock for every block.
    // A stale timestamp must not erase the delay line or restart the graph.
    double position = next;
    if (d.processContext) {
      double stamp = double(d.processContext->projectTimeSamples);
      if (!haveTime || stamp != previousPosition)
        position = stamp;
      previousPosition = stamp;
      haveTime = true;
    } else
      haveTime = false;
    // Only the transport coordinate changes on a seek. Keep continuous audio
    // history until the host deactivates the stream, including at loop points.
    next = position + d.numSamples;
    d.outputs[0].silenceFlags = 0;
    int ev = 0, total = d.inputEvents ? d.inputEvents->getEventCount() : 0;
    Event event{};
    auto fetch = [&]() {
      while (ev < total && d.inputEvents->getEvent(ev, event) != kResultOk)
        ++ev;
    };
    fetch();
    for (int i = 0; i < d.numSamples; i++) {
      while (ev < total && event.sampleOffset <= i) {
        if (event.type == Event::kNoteOnEvent)
          dsp.note(event.noteOn.pitch, event.noteOn.velocity > 0, graph.get());
        if (event.type == Event::kNoteOffEvent)
          dsp.note(event.noteOff.pitch, false, graph.get());
        ++ev;
        fetch();
      }
      dsp.tick(p, d.inputs[0].channelBuffers32, d.outputs[0].channelBuffers32,
               ch, i, graph.get(), position + i);
    }
    graph->publish(dsp.pitch, dsp.correction());
    if (d.outputParameterChanges)
      for (ParamID id = Detected; id <= Delta; id++) {
        int32 index = 0;
        if (auto q = d.outputParameterChanges->addParameterData(id, index))
          q->addPoint(d.numSamples - 1,
                      std::clamp(id == Detected ? dsp.pitch / 128
                                                : .5 + dsp.correction() / 6,
                                 0., 1.),
                      index);
      }
    return kResultOk;
  }
};
class UI final : public EditController {
public:
  std::shared_ptr<Graph> graph;
  tresult PLUGIN_API notify(IMessage *m) override {
    if (m && m->getMessageID() &&
        !strcmp(m->getMessageID(), "Intona.Graph.2")) {
      int64 token;
      if (m->getAttributes()->getInt("instance", token) != kResultOk)
        return kResultFalse;
      std::lock_guard<std::mutex> lock(linkMutex);
      auto it = links.find(token);
      if (it == links.end())
        return kResultFalse;
      graph = it->second.lock();
      return graph ? kResultOk : kResultFalse;
    }
    return EditController::notify(m);
  }
  static FUnknown *make(void *) {
    return static_cast<IEditController *>(new UI);
  }
  tresult PLUGIN_API initialize(FUnknown *h) override {
    auto r = EditController::initialize(h);
    if (r != kResultOk)
      return r;
    for (int i = 0; i < Count; i++) {
      String128 title{};
      char name[48]{};
      if (i >= Octave)
        std::snprintf(name, sizeof(name), "Note override %s%d",
                      names[Notes + (i - Octave) % 12], 2 + (i - Octave) / 12);
      else if (i >= Pass)
        std::snprintf(name, sizeof(name), "Bypass %s", names[Notes + i - Pass]);
      UString(title, 128).fromAscii(i >= Pass ? name : names[i]);
      if (i <= Voice) {
        auto list = new StringListParameter(title, i);
        for (int k = 0; k <= limits[i]; k++) {
          String128 item{};
          UString(item, 128).fromAscii(i == Root    ? names[Notes + k]
                                       : i == Scale ? scales[k]
                                                    : voices[k]);
          list->appendString(item);
        }
        parameters.addParameter(list);
      } else if (i == Detected || i == Delta)
        parameters.addParameter(title, nullptr, 0, defaults()[i],
                                ParameterInfo::kIsReadOnly, i);
      else if (i >= Octave)
        parameters.addParameter(title, nullptr, 3, 0,
                                ParameterInfo::kCanAutomate, i);
      else if (toggleParam(i))
        parameters.addParameter(
            title, nullptr, 1, defaults()[i],
            ParameterInfo::kCanAutomate |
                (i == Bypass ? ParameterInfo::kIsBypass : 0),
            i);
      else {
        int base = minimum(i);
        auto range = new RangeParameter(
            title, i,
            i == Ref || i == Rate ? STR16("Hz")
            : i == Depth          ? STR16("ct")
            : i == Formant || i == Transpose || i == PartA || i == PartB
                ? STR16("st")
            : i == Speed || i == Onset ? STR16("ms")
                                       : STR16("%"),
            base, base + limits[i], base + limits[i] * defaults()[i],
            stepped(i) ? limits[i] : 0);
        range->setPrecision(1);
        parameters.addParameter(range);
      }
    }
    return r;
  }
  tresult PLUGIN_API setComponentState(IBStream *s) override {
    Values p;
    if (!loadState(s, p))
      return kResultFalse;
    for (int i = 0; i < Count; i++)
      if (writable(i))
        setParamNormalized(i, p[i]);
    return kResultOk;
  }
  IPlugView *PLUGIN_API createView(FIDString name) override {
    return name && !strcmp(name, ViewType::kEditor) ? new Editor(this, graph)
                                                    : nullptr;
  }
};
BEGIN_FACTORY_DEF("Magnexis", "", "")
DEF_CLASS2(INLINE_UID_FROM_FUID(fxID), PClassInfo::kManyInstances,
           kVstAudioEffectClass, "Intona", 0, "Fx|Pitch Shift", "0.4.1",
           kVstVersionString, Fx::make)
DEF_CLASS2(INLINE_UID_FROM_FUID(uiID), PClassInfo::kManyInstances,
           kVstComponentControllerClass, "Intona Controller", 0, "", "0.4.1",
           kVstVersionString, UI::make)
END_FACTORY
