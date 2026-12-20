#pragma once
#include "Panel.h"
class Editor final : public CPluginView {
  IPtr<EditController> owner;
  HWND hwnd = nullptr;
  std::shared_ptr<Graph> graph;
  Panel panel;
  Values p{};
  int drag = -1, start = 0, focus = 0;
  double base = 0;
  // Only use a shortcut in a known in-process host without VST transport.
  // Never target the foreground window, another application or a modal host.
  enum class Host { Other, Audacity, FL };
  Host host = Host::Other;
  HWND projectWindow() const {
    HWND root = GetAncestor(hwnd, GA_ROOTOWNER);
    DWORD pid = 0;
    if (!root || !GetWindowThreadProcessId(root, &pid) ||
        pid != GetCurrentProcessId() || !IsWindowEnabled(root) ||
        !IsWindowVisible(root))
      return nullptr;
    wchar_t title[512]{};
    GetWindowTextW(root, title, 512);
    if (host == Host::Audacity && wcsstr(title, L"Audacity"))
      return root;
    if (host == Host::FL && wcsstr(title, L"FL Studio"))
      return root;
    return nullptr;
  }
  void setupTransport() {
    wchar_t path[MAX_PATH]{};
    if (GetModuleFileNameW(nullptr, path, MAX_PATH) < MAX_PATH) {
      const wchar_t *name = wcsrchr(path, L'\\');
      if (name && !_wcsicmp(name + 1, L"Audacity4.exe"))
        host = Host::Audacity;
      if (name && !_wcsicmp(name + 1, L"FL64.exe"))
        host = Host::FL;
    }
    FUnknownPtr<ITransportControl> control(owner->getComponentHandler());
    if (control) {
      panel.canPlay = control->isActionSupported(ITransportControl::PlaybackStart) == kResultOk;
      panel.canPause = control->isActionSupported(ITransportControl::PlaybackStop) == kResultOk;
    } else if (host != Host::Other) {
      panel.toggleSong = host == Host::Audacity;
      panel.canPlay = panel.canPause = true;
    }
    if (!panel.canPlay && !panel.canPause)
      panel.status = "Host transport unavailable";
  }
  void requestTransport(bool play) {
    FUnknownPtr<ITransportControl> control(owner->getComponentHandler());
    if (control) {
      int action = play ? ITransportControl::PlaybackStart : ITransportControl::PlaybackStop;
      panel.status = control->isActionSupported(action) == kResultOk &&
                     control->requestAction(action) == kResultOk ? "" : "Host declined transport";
    } else {
      HWND root = projectWindow();
      if (!root || (GetKeyState(VK_CONTROL) & 0x8000) ||
          (GetKeyState(VK_MENU) & 0x8000) || (GetKeyState(VK_SHIFT) & 0x8000)) {
        panel.status = "Use realtime track FX";
      } else {
        UINT key = host == Host::Audacity ? 'P' : (play ? VK_SPACE : VK_PAUSE);
        LPARAM data = 1 | (MapVirtualKeyW(key, MAPVK_VK_TO_VSC) << 16);
        bool sent = PostMessageW(root, WM_KEYDOWN, key, data) &&
                    PostMessageW(root, WM_KEYUP, key, data | 0xc0000000u);
        panel.status = sent ? "Host shortcut sent" : "Transport unavailable";
      }
    }
    InvalidateRect(hwnd, nullptr, FALSE);
  }
  unsigned serial = 0;
  ULONGLONG lastUpdate = 0;
  void sync() {
    Values v;
    for (int i = 0; i < Count; i++)
      v[i] = std::clamp(owner->getParamNormalized(i), 0., 1.);
    if (graph) {
      unsigned current = graph->meterSerial.load(std::memory_order_acquire);
      auto now = GetTickCount64();
      if (current != serial) {
        serial = current;
        lastUpdate = now;
      }
      if (current) {
        unsigned pair = graph->meter.load(std::memory_order_relaxed);
        bool fresh = now - lastUpdate < 250;
        v[Detected] = fresh ? (pair & 65535u) / 32768. : 0.;
        v[Delta] = fresh ? .5 + (int(pair >> 16) - 32768) / 24576. : .5;
      }
    }
    if (v != p || (graph && graph->active)) {
      p = v;
      InvalidateRect(hwnd, nullptr, FALSE);
    }
  }
  void send(int i, double value) {
    if (stepped(i))
      value = std::round(value * limits[i]) / limits[i];
    if (drag != i)
      owner->beginEdit(i);
    owner->setParamNormalized(i, value);
    owner->performEdit(i, value);
    if (drag != i)
      owner->endEdit(i);
    sync();
  }
  void click(int id, int y, int x = 0) {
    if (id == PresetMenu) {
      HMENU menu = CreatePopupMenu();
      if (!menu) return;
      int current = matchedPreset(p);
      for (int i = 0; i < presetCount; ++i)
        AppendMenuA(menu, i == current ? MF_CHECKED : MF_STRING,
                    PresetFirst + i, bank[i].name);
      POINT anchor{230, 24};
      ClientToScreen(hwnd, &anchor);
      int picked = TrackPopupMenu(menu, TPM_RETURNCMD, anchor.x, anchor.y, 0, hwnd, nullptr);
      DestroyMenu(menu);
      if (!picked) return;
      id = picked;
    }
    if (id == Panel::PlaySong || id == Panel::PauseSong) {
      requestTransport(id == Panel::PlaySong);
      return;
    }
    if (id < 0)
      return;
    if (id >= MajorSet || toggleParam(id) ||
        ((id == Undo || id == Redo) && (!graph || !graph->active))) {
      Values v = p;
      panel.apply(v, graph.get(), id);
      for (int j = Count - 1; j >= 0; --j)
        if (writable(j) && p[j] != v[j])
          send(j, v[j]);
      InvalidateRect(hwnd, nullptr, FALSE);
      return;
    }
    if (id >= AutoMode) {
      if (graph) {
        panel.tools.action(*graph, id, x, y);
        if (id == Canvas) {
          drag = Canvas;
          SetCapture(hwnd);
        }
        owner->setDirty(true);
        InvalidateRect(hwnd, nullptr, FALSE);
      }
      return;
    }
    focus = id;
    SetFocus(hwnd);
    if (id <= Voice) {
      auto menu = CreatePopupMenu();
      for (int j = 0; j <= limits[id]; j++)
        AppendMenuA(menu, j == choice(p, id) ? MF_CHECKED : MF_STRING, j + 1,
                    id == Root    ? names[Notes + j]
                    : id == Scale ? scales[j]
                                  : voices[j]);
      POINT pt;
      GetCursorPos(&pt);
      int result =
          TrackPopupMenu(menu, TPM_RETURNCMD, pt.x, pt.y, 0, hwnd, nullptr);
      DestroyMenu(menu);
      if (result) {
        panel.mark(p);
        send(id, double(result - 1) / limits[id]);
      }
    } else {
      panel.mark(p);
      drag = id;
      start = y;
      base = p[id];
      SetCapture(hwnd);
      owner->beginEdit(id);
    }
  }
  void paint(HDC target = nullptr) {
    PAINTSTRUCT ps{};
    auto dest = target ? target : BeginPaint(hwnd, &ps);
    auto dc = CreateCompatibleDC(dest);
    auto bmp = CreateCompatibleBitmap(dest, W, H);
    auto prev = SelectObject(dc, bmp);
    SetBkMode(dc, TRANSPARENT);
    SetTextAlign(dc, TA_CENTER | TA_TOP);
    SelectObject(dc, GetStockObject(DC_BRUSH));
    SelectObject(dc, GetStockObject(DC_PEN));
    panel.draw(p);
    HFONT fonts[42]{};
    for (int i = 0; i < panel.size; i++) {
      auto &o = panel.ops[i];
      auto c = RGB(o.color >> 16, o.color >> 8, o.color);
      SetDCPenColor(dc, c);
      SetDCBrushColor(dc, c);
      switch (o.kind) {
      case 6:
      case 5: {
        panel.skin.build();
        BITMAPINFO bi{};
        bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth = W;
        bi.bmiHeader.biHeight = -H;
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        bi.bmiHeader.biCompression = BI_RGB;
        if (o.kind == 5)
          SetDIBitsToDevice(dc, 0, 0, W, H, 0, 0, 0, H, panel.skin.pixels, &bi,
                            DIB_RGB_COLORS);
        else {
          bi.bmiHeader.biHeight = -72;
          StretchDIBits(dc, o.x, o.y, 72, 72, 0, 0, 72, 72,
                        panel.skin.pixels + W * H, &bi, DIB_RGB_COLORS,
                        SRCCOPY);
        }
        break;
      }
      case 4: {
        for (int j = 0; j < o.b; j++) {
          auto ramp = [&](int start, int channel) {
            return start +
                   (int((unsigned char)o.label[channel]) - start) * j / o.b;
          };
          SetDCBrushColor(dc, RGB(ramp(GetRValue(c), 0), ramp(GetGValue(c), 1),
                                  ramp(GetBValue(c), 2)));
          RECT row{o.x, o.y + j, o.x + o.a, o.y + j + 1};
          FillRect(dc, &row, (HBRUSH)GetStockObject(DC_BRUSH));
        }
        break;
      }
      case 0:
        Rectangle(dc, o.x, o.y, o.x + o.a, o.y + o.b);
        break;
      case 1:
        Ellipse(dc, o.x - o.a, o.y - o.a, o.x + o.a, o.y + o.a);
        break;
      case 2:
        MoveToEx(dc, o.x, o.y, nullptr);
        LineTo(dc, o.a, o.b);
        break;
      case 3: {
        auto &font = fonts[o.a];
        if (!font)
          font = CreateFontA(-o.a, 0, 0, 0, FW_MEDIUM, 0, 0, 0, DEFAULT_CHARSET,
                             0, 0, CLEARTYPE_QUALITY, 0, "Segoe UI");
        SelectObject(dc, font);
        SetTextColor(dc, c);
        TextOutA(dc, o.x, o.y - o.a * 3 / 5, o.label, int(strlen(o.label)));
        break;
      }
      }
    }
    BitBlt(dest, 0, 0, W, H, dc, 0, 0, SRCCOPY);
    SelectObject(dc, prev);
    DeleteObject(bmp);
    DeleteDC(dc);
    for (auto font : fonts)
      if (font)
        DeleteObject(font);
    if (!target) EndPaint(hwnd, &ps);
  }
  static LRESULT CALLBACK proc(HWND h, UINT msg, WPARAM w, LPARAM l, UINT_PTR,
                               DWORD_PTR ptr) {
    auto &e = *reinterpret_cast<Editor *>(ptr);
    int y = short(HIWORD(l));
    switch (msg) {
    case WM_PRINTCLIENT:
      if (w) e.paint(reinterpret_cast<HDC>(w));
      return 0;
    case WM_PAINT:
      e.paint();
      return 0;
    case WM_ERASEBKGND:
      return 1;
    case WM_TIMER:
      e.sync();
      return 0;
    case WM_LBUTTONDOWN:
      e.panel.draw(e.p, short(LOWORD(l)), y);
      e.click(e.panel.hit, y, short(LOWORD(l)));
      return 0;
    case WM_MOUSEMOVE:
      if (e.drag == Canvas) {
        e.panel.tools.action(*e.graph, Canvas, short(LOWORD(l)), y, true);
        InvalidateRect(h, nullptr, FALSE);
      } else if (e.drag >= 0)
        e.send(e.drag, std::clamp(e.base + (e.start - y) /
                                               (w & MK_SHIFT ? 1500. : 180.),
                                  0., 1.));
      return 0;
    case WM_LBUTTONUP:
      if (GetCapture() == h)
        ReleaseCapture();
      return 0;
    case WM_CAPTURECHANGED:
      if (e.drag == Canvas)
        e.owner->setDirty(true);
      else if (e.drag >= 0)
        e.owner->endEdit(e.drag);
      e.drag = -1;
      break;
    case WM_KEYDOWN:
      if (w == VK_UP || w == VK_DOWN) {
        int id = e.focus;
        if (toggleParam(id))
          e.click(id, 0);
        else
          e.send(id, std::clamp(e.p[id] + (w == VK_UP ? 1. : -1.) / limits[id],
                                0., 1.));
        return 0;
      }
      break;
    case WM_NCDESTROY:
      RemoveWindowSubclass(h, proc, 1);
      e.hwnd = nullptr;
      break;
    }
    return DefSubclassProc(h, msg, w, l);
  }

public:
  Editor(EditController *c, std::shared_ptr<Graph> link)
      : owner(c), graph(link) {
    panel.graph = graph.get();
    setRect(ViewRect(0, 0, W, H));
  }
  ~Editor() {
    if (hwnd)
      removed();
  }
  tresult PLUGIN_API isPlatformTypeSupported(FIDString t) override {
    return t && !strcmp(t, kPlatformTypeHWND) ? kResultTrue : kResultFalse;
  }
  tresult PLUGIN_API attached(void *parent, FIDString t) override {
    if (!parent || hwnd || isPlatformTypeSupported(t) != kResultTrue)
      return kResultFalse;
    hwnd = CreateWindowExW(
        0, L"STATIC", L"Intona", WS_CHILD | SS_NOTIFY | WS_TABSTOP, 0, 0, W, H,
        (HWND)parent, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (!hwnd || !SetWindowSubclass(hwnd, proc, 1, (DWORD_PTR)this)) {
      if (hwnd)
        DestroyWindow(hwnd);
      hwnd = nullptr;
      return kResultFalse;
    }
    setupTransport();
    sync();
    SetTimer(hwnd, 1, 33, nullptr);
    ShowWindow(hwnd, SW_SHOW);
    return CPluginView::attached(parent, t);
  }
  tresult PLUGIN_API removed() override {
    if (hwnd)
      DestroyWindow(hwnd);
    return CPluginView::removed();
  }
};
