// The app's window on Windows: what app/shell.mm is on the Mac, behind the same interface (shell.h).
//
// One window of ours holds two children. The page (WebView2, Windows' own web view) lies across all of it; over
// the page's canvas element lies the stage's window, the one raylib opened, made a child of ours. The stage
// keeps drawing as it always has: this file only decides where its window sits. The chat server is started as
// a child with no window of its own, in a job that ends with this process, and talks to the stage over the
// stage's own stdin and stdout.
//
// windows.h is included here and never beside raylib: the two name things alike (Rectangle, CloseWindow).
#include <windows.h>
#include <dwmapi.h>
#include <shellscalingapi.h>
#include <fcntl.h>
#include <io.h>
#include <shellapi.h>
#include <shlwapi.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <functional>
#include <string>
#include <vector>
#include "WebView2.h"
#include "../third_party/json.hpp"
#include "shell.h"

using nlohmann::json;

static HWND gHost, gStage;
static ICoreWebView2Controller *gController;
static ICoreWebView2 *gWeb;
static std::wstring gNoWeb;                   // why there is no page to show, when there is none
static std::wstring gNoticeTitle, gNoticeDetail, gWantedUrl; // what the page is to show once there is one
static int gMoved, gPort;
static bool gTest;                            // a run nobody watches: the window is never shown

static std::wstring wide(const char *s) {
  if (!s || !*s) return L"";
  std::wstring w((size_t)MultiByteToWideChar(CP_UTF8, 0, s, -1, nullptr, 0), L'\0');
  MultiByteToWideChar(CP_UTF8, 0, s, -1, w.data(), (int)w.size());
  w.resize(w.size() - 1);
  return w;
}
static std::string narrow(const wchar_t *w) {
  if (!w || !*w) return "";
  std::string s((size_t)WideCharToMultiByte(CP_UTF8, 0, w, -1, nullptr, 0, nullptr, nullptr), '\0');
  WideCharToMultiByte(CP_UTF8, 0, w, -1, s.data(), (int)s.size(), nullptr, nullptr);
  s.resize(s.size() - 1);
  return s;
}
static std::wstring env(const wchar_t *name) {
  wchar_t buf[32768];
  DWORD n = GetEnvironmentVariableW(name, buf, 32768);
  return n > 0 && n < 32768 ? std::wstring(buf, n) : L"";
}

// ---------------------------------------------------------------- the page: WebView2
// WebView2 answers through COM objects of ours. One class is all of them: it is the interface asked for, and
// Invoke is a function. (An interface's id is written in WebView2.h as text; Microsoft's compiler reads it from
// there, this one is told it here.)
template <class I, class... A> struct Answer final : I {
  IID id;
  std::function<HRESULT(A...)> fn;
  ULONG refs = 1;
  Answer(const wchar_t *iid, std::function<HRESULT(A...)> f) : fn(std::move(f)) { IIDFromString(iid, &id); }
  HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void **out) override {
    if (!IsEqualIID(riid, IID_IUnknown) && !IsEqualIID(riid, id)) { *out = nullptr; return E_NOINTERFACE; }
    *out = static_cast<I *>(this);
    AddRef();
    return S_OK;
  }
  ULONG STDMETHODCALLTYPE AddRef() override { return ++refs; }
  ULONG STDMETHODCALLTYPE Release() override {
    const ULONG left = --refs;
    if (!left) delete this;
    return left;
  }
  HRESULT STDMETHODCALLTYPE Invoke(A... a) override { return fn(a...); }
};
using EnvMade = Answer<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler, HRESULT, ICoreWebView2Environment *>;
using ControllerMade = Answer<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler, HRESULT, ICoreWebView2Controller *>;
using PageSaid = Answer<ICoreWebView2WebMessageReceivedEventHandler, ICoreWebView2 *, ICoreWebView2WebMessageReceivedEventArgs *>;
using PageLeaves = Answer<ICoreWebView2NavigationStartingEventHandler, ICoreWebView2 *, ICoreWebView2NavigationStartingEventArgs *>;
using PageArrives = Answer<ICoreWebView2ContentLoadingEventHandler, ICoreWebView2 *, ICoreWebView2ContentLoadingEventArgs *>;
using PageOpens = Answer<ICoreWebView2NewWindowRequestedEventHandler, ICoreWebView2 *, ICoreWebView2NewWindowRequestedEventArgs *>;
using ScriptRan = Answer<ICoreWebView2ExecuteScriptCompletedHandler, HRESULT, LPCWSTR>;
using PictureTaken = Answer<ICoreWebView2CapturePreviewCompletedHandler, HRESULT>;
static const wchar_t *kEnvMade = L"{4e8a3389-c9d8-4bd2-b6b5-124fee6cc14d}", *kControllerMade = L"{6c4819f3-c9b7-4260-8127-c9f5bde7f68c}",
                     *kPageSaid = L"{57213f19-00e6-49fa-8e07-898ea01ecbd2}", *kPageLeaves = L"{9adbe429-f36d-432b-9ddc-f8881fbd76e3}",
                     *kPageArrives = L"{364471e7-f2be-4910-bdba-d72077d51c4b}", *kPageOpens = L"{d4c185fe-c81c-4989-97af-2d3fa7ab5651}",
                     *kScriptRan = L"{49511172-cc67-4bca-9923-137112f4c4cc}", *kPictureTaken = L"{697e05e9-3d8f-45fa-96f4-8ffe1ededaf5}",
                     *kController2 = L"{c979903e-d4ca-4228-92eb-47ee3fa96eab}";

// What the page finds as it loads. It is written for the Mac's web view, which it speaks to through
// window.webkit.messageHandlers: the same names are given here, over WebView2's own channel. There is no `mic`
// among them, so the page records a spoken question itself, as it does in a browser. And the window has
// Windows' own title bar: the strip the page keeps clear under the Mac's is not kept.
static const wchar_t *kAtPageStart =
    L"window.tutorApp = true;"
    L"window.webkit = { messageHandlers: {"
    L"  canvas: { postMessage: (body) => window.chrome.webview.postMessage({ name: 'canvas', body }) },"
    L"  ping: { postMessage: (body) => window.chrome.webview.postMessage({ name: 'ping', body }) } } };"
    L"addEventListener('DOMContentLoaded', () => { const s = document.createElement('style');"
    L"  s.textContent = 'body.app { --strip: 0px !important; }'; document.head.appendChild(s); });";

// The display's scale where a window lies, asked of the screen itself: the page (WebView2) and the stage (GLFW) both
// go by the screen, and a window's own idea of its scale is not kept up for one that is hidden, or for the stage's
// once the scale changes while the app is open (tried: the stage was then placed half as large again).
static double screenScale(HWND w) {
  UINT x = 96, y = 96;
  if (FAILED(GetDpiForMonitor(MonitorFromWindow(w, MONITOR_DEFAULTTONEAREST), MDT_EFFECTIVE_DPI, &x, &y)) || !x) return GetDpiForWindow(w) / 96.0;
  return x / 96.0;
}
static double scale() { return gHost ? screenScale(gHost) : 1.0; } // the page's pixels to the screen's
static void run(const wchar_t *js) { if (gWeb) gWeb->ExecuteScript(js, nullptr); }
static bool stageShown() { return gStage && (GetWindowLongPtrW(gStage, GWL_STYLE) & WS_VISIBLE); }
static void hideStage() { if (gStage) ShowWindow(gStage, SW_HIDE); }

static std::string gPump;
// the page says where its canvas element is ({x, y, w, h} in its own pixels from the top left; show: false = not on this page)
static void pageSaid(const json &m) {
  const std::string name = m.value("name", "");
  const json body = m.contains("body") ? m["body"] : json();
  if (name == "ping") { // the pump test: answer at once, or take its result
    if (body.is_object()) {
      char said[64];
      std::snprintf(said, sizeof said, "%.1f %.1f", body.value("median", 0.0), body.value("worst", 0.0));
      gPump = said;
    } else run(L"window.__pong && window.__pong()");
    return;
  }
  if (name != "canvas" || !body.is_object()) return;
  const double w = body.value("w", 0.0), h = body.value("h", 0.0), k = scale();
  if (!body.value("show", true) || w < 8 || h < 8) { hideStage(); return; }
  SetWindowPos(gStage, HWND_TOP, (int)std::lround(body.value("x", 0.0) * k), (int)std::lround(body.value("y", 0.0) * k), (int)std::lround(w * k),
               (int)std::lround(h * k), SWP_NOACTIVATE | SWP_SHOWWINDOW);
  gMoved = 1;
}

static std::wstring noticePage() {
  auto esc = [](std::wstring s) {
    for (auto [from, to] : {std::pair{L"&", L"&amp;"}, {L"<", L"&lt;"}, {L">", L"&gt;"}})
      for (size_t at = 0; (at = s.find(from, at)) != std::wstring::npos; at += wcslen(to)) s.replace(at, 1, to);
    return s;
  };
  return L"<body style='margin:0;height:100vh;display:flex;flex-direction:column;align-items:center;justify-content:center;"
         L"background:#12141a;color:#b4b8c4;font:14px \"Segoe UI\",sans-serif'><div style='font-size:16px;color:#e8e9ee'>" + esc(gNoticeTitle) +
         L"</div><pre style='max-width:80vw;white-space:pre-wrap;color:#7d8394;font-size:12px;margin-top:14px'>" + esc(gNoticeDetail) + L"</pre></body>";
}
static void showWanted() { // the page asked for, or what the window says in its place
  if (!gWeb) { if (gHost) InvalidateRect(gHost, nullptr, TRUE); return; }
  if (!gWantedUrl.empty()) gWeb->Navigate(gWantedUrl.c_str());
  else gWeb->NavigateToString(noticePage().c_str());
}

static void webMade(ICoreWebView2Controller *c) {
  gController = c;
  c->AddRef();
  c->get_CoreWebView2(&gWeb);
  if (ICoreWebView2Settings *s = nullptr; SUCCEEDED(gWeb->get_Settings(&s)) && s) {
    s->put_IsStatusBarEnabled(FALSE);
    s->put_IsZoomControlEnabled(FALSE);                         // Control and the wheel is the stage's closer look, not a larger page
    s->put_AreDevToolsEnabled(env(L"TUTOR_DATA").empty());      // a developer's run has them, an installed app does not
    s->Release();
  }
  IID two;
  IIDFromString(kController2, &two);
  if (ICoreWebView2Controller2 *c2 = nullptr; SUCCEEDED(c->QueryInterface(two, (void **)&c2)) && c2) {
    c2->put_DefaultBackgroundColor(COREWEBVIEW2_COLOR{255, 0x12, 0x14, 0x1a}); // no white flash before the page paints
    c2->Release();
  }
  RECT all;
  GetClientRect(gHost, &all);
  c->put_Bounds(all);
  c->put_IsVisible(TRUE);
  gWeb->AddScriptToExecuteOnDocumentCreated(kAtPageStart, nullptr);
  EventRegistrationToken t;
  auto *said = new PageSaid(kPageSaid, [](ICoreWebView2 *, ICoreWebView2WebMessageReceivedEventArgs *a) {
    LPWSTR text = nullptr;
    if (SUCCEEDED(a->get_WebMessageAsJson(&text)) && text) {
      const json m = json::parse(narrow(text), nullptr, false);
      CoTaskMemFree(text);
      if (m.is_object()) pageSaid(m);
    }
    return S_OK;
  });
  gWeb->add_WebMessageReceived(said, &t);
  said->Release();
  // a link out of the app opens in the browser; the app itself only ever shows its own server
  auto *leaves = new PageLeaves(kPageLeaves, [](ICoreWebView2 *, ICoreWebView2NavigationStartingEventArgs *a) {
    LPWSTR to = nullptr;
    BOOL byHand = FALSE;
    a->get_IsUserInitiated(&byHand);
    if (FAILED(a->get_Uri(&to)) || !to) return S_OK;
    const std::wstring uri = to;
    CoTaskMemFree(to);
    const bool web = uri.rfind(L"http://", 0) == 0 || uri.rfind(L"https://", 0) == 0;
    const bool own = !web || uri.rfind(L"http://127.0.0.1", 0) == 0 || uri.rfind(L"http://localhost", 0) == 0;
    if (!own && byHand) {
      a->put_Cancel(TRUE);
      ShellExecuteW(nullptr, L"open", uri.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    }
    return S_OK;
  });
  gWeb->add_NavigationStarting(leaves, &t);
  leaves->Release();
  auto *opens = new PageOpens(kPageOpens, [](ICoreWebView2 *, ICoreWebView2NewWindowRequestedEventArgs *a) {
    LPWSTR to = nullptr;
    if (SUCCEEDED(a->get_Uri(&to)) && to) {
      const std::wstring uri = to;
      CoTaskMemFree(to);
      if (uri.rfind(L"http://", 0) == 0 || uri.rfind(L"https://", 0) == 0) ShellExecuteW(nullptr, L"open", uri.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    }
    a->put_Handled(TRUE); // never a second window of this app
    return S_OK;
  });
  gWeb->add_NewWindowRequested(opens, &t);
  opens->Release();
  // another page is on its way (a reload): the stage steps aside until that page places it
  auto *arrives = new PageArrives(kPageArrives, [](ICoreWebView2 *, ICoreWebView2ContentLoadingEventArgs *) { hideStage(); return S_OK; });
  gWeb->add_ContentLoading(arrives, &t);
  arrives->Release();
  SetWindowPos(gStage, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); // the stage above the page
  showWanted();
}

static void noWeb(const std::wstring &why) {
  gNoWeb = why;
  if (gHost) InvalidateRect(gHost, nullptr, TRUE);
}
static std::wstring programFolder() {
  wchar_t exe[32768];
  GetModuleFileNameW(nullptr, exe, 32768);
  std::wstring dir = exe;
  return dir.substr(0, dir.find_last_of(L"\\/"));
}
static void makeWeb() {
  typedef HRESULT(STDAPICALLTYPE * Create)(PCWSTR, PCWSTR, ICoreWebView2EnvironmentOptions *, ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler *);
  HMODULE loader = LoadLibraryExW((programFolder() + L"\\WebView2Loader.dll").c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
  Create create = loader ? (Create)(void *)GetProcAddress(loader, "CreateCoreWebView2EnvironmentWithOptions") : nullptr;
  if (!create) return noWeb(L"WebView2Loader.dll is missing from the folder this program is in.");
  // A window nobody sees is, to the web view, a window not worth drawing or laying out: a run that only looks at
  // the page (a test) asks it to work all the same.
  if (gTest) SetEnvironmentVariableW(L"WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS",
                                     L"--disable-features=CalculateNativeWinOcclusion --disable-backgrounding-occluded-windows --disable-renderer-backgrounding");
  wchar_t data[32768]; // what the web view keeps (its cache, a permission given): with the app's other caches
  GetFullPathNameW(L".tutor_cache\\webview2", 32768, data, nullptr);
  auto *made = new EnvMade(kEnvMade, [](HRESULT hr, ICoreWebView2Environment *e) {
    if (FAILED(hr) || !e) {
      noWeb(hr == HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND)
                ? L"This PC has no Microsoft Edge WebView2 Runtime, which draws this window.\nGet it from https://developer.microsoft.com/microsoft-edge/webview2 and open the app again."
                : L"The window's page could not be started (WebView2, error " + std::to_wstring((unsigned long)hr) + L").");
      return S_OK;
    }
    auto *got = new ControllerMade(kControllerMade, [](HRESULT hr2, ICoreWebView2Controller *c) {
      if (FAILED(hr2) || !c) noWeb(L"The window's page could not be started (WebView2, error " + std::to_wstring((unsigned long)hr2) + L").");
      else webMade(c);
      return S_OK;
    });
    e->CreateCoreWebView2Controller(gHost, got);
    got->Release();
    return S_OK;
  });
  const HRESULT hr = create(nullptr, data, nullptr, made);
  made->Release();
  if (FAILED(hr)) noWeb(L"The window's page could not be started (WebView2, error " + std::to_wstring((unsigned long)hr) + L").");
}

// ---------------------------------------------------------------- the window
static const COLORREF kGround = RGB(0x12, 0x14, 0x1a);
static LRESULT CALLBACK hostProc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
  switch (m) {
    case WM_SIZE:
      if (gController && wp != SIZE_MINIMIZED) {
        RECT all;
        GetClientRect(w, &all);
        gController->put_Bounds(all); // the page lays itself out again and says where the stage goes
      }
      return 0;
    case WM_MOVE:
      if (gController) gController->NotifyParentWindowPositionChanged();
      return 0;
    case WM_SETFOCUS: // the keyboard is the page's
      if (gController) gController->MoveFocus(COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC);
      return 0;
    case WM_GETMINMAXINFO: {
      MINMAXINFO *limits = (MINMAXINFO *)lp;
      const double k = GetDpiForWindow(w) / 96.0;
      if (gTest) limits->ptMaxTrackSize = POINT{32000, 32000}; // a test asks for sizes no screen has, and gets them
      else limits->ptMinTrackSize = POINT{(LONG)(720 * k), (LONG)(480 * k)};
      return 0;
    }
    case WM_DPICHANGED: { // moved to a screen of another scale: the size Windows proposes for it
      const RECT *to = (const RECT *)lp;
      SetWindowPos(w, nullptr, to->left, to->top, to->right - to->left, to->bottom - to->top, SWP_NOZORDER | SWP_NOACTIVATE);
      return 0;
    }
    case WM_CLOSE: // the stage's own loop ends the app, as when its window was the whole of it: the server stopped, the chat saved
      if (gStage) PostMessageW(gStage, WM_CLOSE, 0, 0);
      return 0;
    case WM_ERASEBKGND: {
      RECT all;
      GetClientRect(w, &all);
      HBRUSH ground = CreateSolidBrush(kGround);
      FillRect((HDC)wp, &all, ground);
      DeleteObject(ground);
      return 1;
    }
    case WM_PAINT: { // with no page to say it: why the window is empty. A window of this app is never left blank
      PAINTSTRUCT ps;
      HDC dc = BeginPaint(w, &ps);
      if (!gWeb) {
        RECT all;
        GetClientRect(w, &all);
        InflateRect(&all, -40, -40);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(0xe8, 0xe9, 0xee));
        NONCLIENTMETRICSW ncm{sizeof ncm};
        SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof ncm, &ncm, 0);
        HFONT font = CreateFontIndirectW(&ncm.lfMessageFont);
        HGDIOBJ before = SelectObject(dc, font);
        const std::wstring text = !gNoWeb.empty() ? gNoWeb : gNoticeTitle + (gNoticeDetail.empty() ? L"" : L"\n\n" + gNoticeDetail);
        DrawTextW(dc, text.c_str(), -1, &all, DT_CENTER | DT_WORDBREAK | DT_NOPREFIX);
        SelectObject(dc, before);
        DeleteObject(font);
      }
      EndPaint(w, &ps);
      return 0;
    }
  }
  return DefWindowProcW(w, m, wp, lp);
}

static void serve(DWORD ms) { // the window's messages, for at most this long
  const ULONGLONG until = GetTickCount64() + ms;
  for (;;) {
    for (MSG m; PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE);) {
      TranslateMessage(&m);
      DispatchMessageW(&m);
    }
    const ULONGLONG now = GetTickCount64();
    if (now >= until) return;
    MsgWaitForMultipleObjectsEx(0, nullptr, (DWORD)(until - now), QS_ALLINPUT, MWMO_INPUTAVAILABLE);
  }
}

int shellOwnWindow(void) { return 1; }

// macOS brings an app that is opened twice forward by itself; Windows starts a second, whose server would take
// the port from the first. The first is found by the port it serves.
int shellAlreadyOpen(int port) {
  gPort = port;
  CreateMutexW(nullptr, FALSE, (L"Local\\com.danielsohel.dan." + std::to_wstring(port)).c_str()); // held until this process ends
  if (GetLastError() != ERROR_ALREADY_EXISTS) return 0;
  EnumWindows([](HWND w, LPARAM p) -> BOOL {
    wchar_t cls[32];
    if (!GetClassNameW(w, cls, 32) || wcscmp(cls, L"DanWindow") != 0 || (int)(INT_PTR)GetPropW(w, L"DanPort") != (int)p) return TRUE;
    if (IsWindowVisible(w)) { // (a run nobody watches stays unseen)
      if (IsIconic(w)) ShowWindow(w, SW_RESTORE);
      SetForegroundWindow(w);
    }
    return FALSE;
  }, port);
  return 1;
}

void shellRoomAtLeast(int, int) {} // (main.cpp's openWindow puts a window raylib misplaced back on its screen)
void shellRoomAsItIs(void) {}
// the window is this file's own, and is fitted into the screen's room where it is made (shellAttach)
void shellScreenRoom(int *x, int *y, int *w, int *h) { *x = *y = *w = *h = 0; }

void shellAttach(void *window) {
  gStage = (HWND)window;
  gTest = std::getenv("TUTOR_APP_SHOT") || std::getenv("TUTOR_TOUCH");
  CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED); // the web view speaks to the thread that made it
  RECT inside;
  GetClientRect(gStage, &inside);
  wchar_t title[256] = L"Dan";
  GetWindowTextW(gStage, title, 256);
  WNDCLASSEXW wc{};
  wc.cbSize = sizeof wc;
  wc.lpfnWndProc = hostProc;
  wc.hInstance = GetModuleHandleW(nullptr);
  wc.lpszClassName = L"DanWindow";
  wc.hCursor = LoadCursorW(nullptr, (LPCWSTR)IDC_ARROW);
  wc.hIcon = LoadIconW(wc.hInstance, MAKEINTRESOURCEW(2)); // the program's own (app/dan.rc), where it has one
  RegisterClassExW(&wc);
  // The size asked for, in the middle of the screen's free room, and no larger than that room. (Windows has
  // already cut the stage's own window to the screen: a test's size is read where the test gave it.)
  if (const char *e = std::getenv("TUTOR_APP_SIZE"); gTest && e) std::sscanf(e, "%ldx%ld", &inside.right, &inside.bottom);
  const DWORD style = WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN;
  RECT outer{0, 0, inside.right, inside.bottom}, room;
  AdjustWindowRectExForDpi(&outer, style, FALSE, 0, GetDpiForWindow(gStage));
  SystemParametersInfoW(SPI_GETWORKAREA, 0, &room, 0);
  int ww = outer.right - outer.left, wh = outer.bottom - outer.top;
  if (!gTest) { ww = std::min<int>(ww, room.right - room.left); wh = std::min<int>(wh, room.bottom - room.top); } // (a test asks for sizes no screen has)
  gHost = CreateWindowExW(gTest ? WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE : 0, L"DanWindow", title, style, room.left + (room.right - room.left - ww) / 2,
                          std::max<int>(room.top, room.top + (room.bottom - room.top - wh) / 2), ww, wh, nullptr, nullptr, wc.hInstance, nullptr);
  SetPropW(gHost, L"DanPort", (HANDLE)(INT_PTR)gPort);
  // the stage's window, opened hidden, becomes a pane of ours: nowhere until the page says where
  SetWindowLongPtrW(gStage, GWL_STYLE, WS_CHILD | WS_CLIPSIBLINGS);
  SetWindowLongPtrW(gStage, GWL_EXSTYLE, 0);
  SetParent(gStage, gHost);
  SetWindowPos(gStage, HWND_TOP, 0, 0, 16, 16, SWP_FRAMECHANGED | SWP_HIDEWINDOW | SWP_NOACTIVATE);
  if (std::getenv("TUTOR_APP_CLOAK")) { // a test that wants the window as Windows puts it together: shown to the system, to no one else
    BOOL yes = TRUE;
    DwmSetWindowAttribute(gHost, DWMWA_CLOAK, &yes, sizeof yes);
    ShowWindow(gHost, SW_SHOWNOACTIVATE);
  } else if (!gTest) {
    ShowWindow(gHost, SW_SHOW);
    SetForegroundWindow(gHost);
  }
  makeWeb();
  for (const ULONGLONG until = GetTickCount64() + 15000; !gWeb && gNoWeb.empty() && GetTickCount64() < until;) serve(20);
  if (!gWeb && gNoWeb.empty()) noWeb(L"The window's page did not start in fifteen seconds (WebView2).");
}

void shellNotice(const char *title, const char *detail) {
  hideStage();
  gNoticeTitle = wide(title);
  gNoticeDetail = wide(detail);
  gWantedUrl.clear();
  showWanted();
}
void shellLoad(const char *url) {
  gWantedUrl = wide(url);
  showWanted();
}

// The stage's window is a window of its own here: the pointer's place arrives measured from its own corner, and
// there is nothing to take off. Said once after each move, as on the Mac.
int shellCanvas(double *ox, double *oy) {
  *ox = *oy = 0;
  const int m = gMoved;
  gMoved = 0;
  return m;
}

// ---- looking at the window with no eyes on the screen
static std::string gEval;
void shellEval(const char *js) {
  gEval.clear();
  if (!gWeb) { gEval = "error: there is no page"; return; }
  auto *ran = new ScriptRan(kScriptRan, [](HRESULT hr, LPCWSTR result) {
    const json v = FAILED(hr) ? json() : json::parse(narrow(result), nullptr, false); // what the script returned, as JSON
    gEval = FAILED(hr) ? "error: the script did not run" : v.is_string() ? v.get<std::string>() : v.is_null() || v.is_discarded() ? "(nothing)" : v.dump();
    return S_OK;
  });
  gWeb->ExecuteScript(wide(js).c_str(), ran);
  ran->Release();
}
const char *shellEvalResult(void) { return gEval.c_str(); }

// The window as Windows has put it together, the stage over the page: a picture beside the page's own, for a run
// that is shown to the system and to nobody else (TUTOR_APP_CLOAK).
static void windowPicture(const std::wstring &bmp) {
  RECT all;
  GetClientRect(gHost, &all);
  const int w = all.right, h = all.bottom;
  if (w <= 0 || h <= 0) return;
  HDC screen = GetDC(nullptr), dc = CreateCompatibleDC(screen);
  BITMAPINFO bi{};
  bi.bmiHeader = {sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB, 0, 0, 0, 0, 0};
  void *bits = nullptr;
  HBITMAP bm = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
  HGDIOBJ before = SelectObject(dc, bm);
  PrintWindow(gHost, dc, PW_CLIENTONLY | 0x2 /* PW_RENDERFULLCONTENT: what the screen would show, not only what GDI drew */);
  GdiFlush();
  BITMAPFILEHEADER fh{0x4d42, (DWORD)(sizeof fh + sizeof bi.bmiHeader + (size_t)w * h * 4), 0, 0, (DWORD)(sizeof fh + sizeof bi.bmiHeader)};
  if (FILE *f = _wfopen(bmp.c_str(), L"wb")) {
    std::fwrite(&fh, sizeof fh, 1, f);
    std::fwrite(&bi.bmiHeader, sizeof bi.bmiHeader, 1, f);
    std::fwrite(bits, 4, (size_t)w * h, f);
    std::fclose(f);
  }
  SelectObject(dc, before);
  DeleteObject(bm);
  DeleteDC(dc);
  ReleaseDC(nullptr, screen);
}

static int gSnapDone = 1;
void shellSnapshot(const char *pngPath) {
  const std::wstring png = wide(pngPath);
  if (std::getenv("TUTOR_APP_CLOAK")) windowPicture(png.substr(0, png.find_last_of(L"\\/") + 1) + L"window.bmp");
  IStream *to = nullptr;
  if (!gWeb || FAILED(SHCreateStreamOnFileEx(png.c_str(), STGM_CREATE | STGM_WRITE | STGM_SHARE_EXCLUSIVE, FILE_ATTRIBUTE_NORMAL, TRUE, nullptr, &to))) return;
  gSnapDone = 0;
  auto *taken = new PictureTaken(kPictureTaken, [to](HRESULT) {
    to->Commit(STGC_DEFAULT);
    to->Release();
    gSnapDone = 1;
    return S_OK;
  });
  if (FAILED(gWeb->CapturePreview(COREWEBVIEW2_CAPTURE_PREVIEW_IMAGE_FORMAT_PNG, to, taken))) {
    to->Release();
    gSnapDone = 1;
  }
  taken->Release();
}
int shellSnapshotDone(void) { return gSnapDone; }
void shellPlace(char *out, int size) {
  RECT s{}, all{};
  GetWindowRect(gStage, &s);
  MapWindowPoints(nullptr, gHost, (POINT *)&s, 2);
  GetClientRect(gHost, &all);
  std::snprintf(out, (size_t)size, "%ld %ld %ld %ld %ld %ld%s", s.left, s.top, s.right - s.left, s.bottom - s.top, all.right, all.bottom, stageShown() ? "" : " hidden");
}

// ---- the trackpad and the keyboard, for the stage's closer look. Windows hands a pinch on a touchpad to a window
// like this one as the wheel with Control held; the key itself may not be down, so the wheel's own word is kept.
static WNDPROC gStagesOwn;
static bool gWheelZooms;
static LRESULT CALLBACK stageProc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
  if (m == WM_MOUSEWHEEL) gWheelZooms = (GET_KEYSTATE_WPARAM(wp) & MK_CONTROL) != 0;
  return CallWindowProcW(gStagesOwn, w, m, wp, lp);
}
void shellGestures(void *window) {
  if (!gStagesOwn) gStagesOwn = (WNDPROC)SetWindowLongPtrW((HWND)window, GWLP_WNDPROC, (LONG_PTR)stageProc);
}
double shellPinch(void) { return 0; }
int shellZoomKey(void) { return gWheelZooms || GetKeyState(VK_CONTROL) < 0; }

// Who has the keyboard. On Windows a click on a child window does not give it the keys, and the stage's window
// never asks for them: they stay the page's. shellStageClicked is the harder case all the same (the stage has
// them), so that handing them back between frames is tried as on the Mac.
const char *shellKeyboard(void) { return gStage && GetFocus() == gStage ? "stage" : "page"; }
void shellStageClicked(void) { if (gStage) SetFocus(gStage); }

// a mouse-moved message in the stage's own queue, as the system puts one there
// The place is given in the stage's own units, which at a display scale of 125% are not the screen's pixels: a real
// move carries the screen's pixels, so that is what the window is told.
void shellPointerAt(void *window, double x, double y) {
  const double k = screenScale((HWND)window);
  PostMessageW((HWND)window, WM_MOUSEMOVE, 0, MAKELPARAM((int)std::lround(x * k), (int)std::lround(y * k)));
}

void shellWait(double seconds) {
  if (gController && gStage && GetFocus() == gStage) gController->MoveFocus(COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC); // the keyboard is the page's
  if (seconds > 0) serve((DWORD)(seconds * 1000));
}

void shellPumpTest(void) {
  gPump.clear();
  run(L"(async () => { const ts = [];"
      L"for (let i = 0; i < 20; i++) { const t = performance.now();"
      L"  await new Promise((r) => { window.__pong = r; window.webkit.messageHandlers.ping.postMessage(0); });"
      L"  ts.push(performance.now() - t); await new Promise((r) => setTimeout(r, 37)); }" // 37 ms: out of step with the frames
      L"ts.sort((a, b) => a - b); window.webkit.messageHandlers.ping.postMessage({ median: ts[10], worst: ts[19] }); })()");
}
const char *shellPumpResult(void) { return gPump.c_str(); }

// ---------------------------------------------------------------- the chat server, as a child
static std::string gServerError;
static HANDLE gServer, gJob;
const char *shellServerError(void) { return gServerError.c_str(); }

static std::string lastError() {
  wchar_t *text = nullptr;
  FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, nullptr, GetLastError(), 0, (LPWSTR)&text, 0, nullptr);
  std::string said = narrow(text);
  LocalFree(text);
  while (!said.empty() && (said.back() == '\n' || said.back() == '\r')) said.pop_back();
  return said;
}
// one argument as CreateProcess's command line wants it (the rules of CommandLineToArgvW: backslashes count only before a quote)
static std::wstring quoted(const std::wstring &a) {
  if (!a.empty() && a.find_first_of(L" \t\n\v\"") == std::wstring::npos) return a;
  std::wstring q = L"\"";
  for (size_t i = 0;; i++) {
    size_t slashes = 0;
    while (i < a.size() && a[i] == L'\\') { i++; slashes++; }
    if (i == a.size()) { q.append(slashes * 2, L'\\'); break; }
    if (a[i] == L'"') q.append(slashes * 2 + 1, L'\\');
    else q.append(slashes, L'\\');
    q += a[i];
  }
  return q + L'"';
}
// One of this process's standard streams becomes the end of a pipe (the stage's side of the talk with the server:
// its ordinary stdin, stdout and stderr, so the live protocol needs no other change). Not handed on to any
// program the stage starts.
static void become(FILE *stream, HANDLE end, int how) {
  const int fd = _open_osfhandle((intptr_t)end, how | _O_BINARY);
  _dup2(fd, _fileno(stream));
  _close(fd);
  SetHandleInformation((HANDLE)_get_osfhandle(_fileno(stream)), HANDLE_FLAG_INHERIT, 0);
}

int shellStartServer(int port, const char *logPath, int mute, const char *script) {
  gServerError.clear();
  if (!gJob) { // everything the server starts (Claude, an engine drawing a cover) ends with this process, however it ends
    gJob = CreateJobObjectW(nullptr, nullptr);
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
    limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    SetInformationJobObject(gJob, JobObjectExtendedLimitInformation, &limits, sizeof limits);
  } else {
    TerminateJobObject(gJob, 1); // what a server that died left running
  }
  SECURITY_ATTRIBUTES handedOn{sizeof handedOn, nullptr, TRUE};
  HANDLE toStage[2] = {}, fromStage[2] = {}, stageErr[2] = {}; // [0] is read, [1] written
  if (!CreatePipe(&toStage[0], &toStage[1], &handedOn, 0) || !CreatePipe(&fromStage[0], &fromStage[1], &handedOn, 0) ||
      !CreatePipe(&stageErr[0], &stageErr[1], &handedOn, 0)) {
    gServerError = "no pipes: " + lastError();
    for (HANDLE h : {toStage[0], toStage[1], fromStage[0], fromStage[1], stageErr[0], stageErr[1]}) if (h) CloseHandle(h);
    return -1;
  }
  for (HANDLE ours : {toStage[0], fromStage[1], stageErr[1]}) SetHandleInformation(ours, HANDLE_FLAG_INHERIT, 0);
  // the log is added to, so what happened before a restart can still be read; started afresh once it is large
  const std::wstring logFile = wide(logPath);
  WIN32_FILE_ATTRIBUTE_DATA st{};
  const bool large = GetFileAttributesExW(logFile.c_str(), GetFileExInfoStandard, &st) && (st.nFileSizeHigh || st.nFileSizeLow > 512 * 1024);
  const DWORD shared = FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE;
  HANDLE log = CreateFileW(logFile.c_str(), FILE_APPEND_DATA, shared, &handedOn, large ? CREATE_ALWAYS : OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
  HANDLE nul = CreateFileW(L"NUL", GENERIC_READ, shared, &handedOn, OPEN_EXISTING, 0, nullptr);
  auto closeAll = [&] { for (HANDLE h : {toStage[0], toStage[1], fromStage[0], fromStage[1], stageErr[0], stageErr[1], log, nul}) if (h && h != INVALID_HANDLE_VALUE) CloseHandle(h); };
  if (log == INVALID_HANDLE_VALUE || nul == INVALID_HANDLE_VALUE) {
    gServerError = std::string("cannot write ") + logPath + ": " + lastError();
    closeAll();
    return -1;
  }
  auto logLine = [&](const std::string &s) { DWORD n; WriteFile(log, s.data(), (DWORD)s.size(), &n, nullptr); };
  const time_t now = time(nullptr);
  char when[32];
  strftime(when, sizeof when, "%Y-%m-%d %H:%M:%S", localtime(&now));
  logLine(std::string("---- ") + when + "  the app starts its server\n");
  wchar_t node[32768];
  if (!SearchPathW(nullptr, L"node.exe", nullptr, 32768, node, nullptr)) { // most often: node is not on the PATH this app was given
    gServerError = "node could not be started: it is not on the PATH\nPATH=" + narrow(env(L"PATH").c_str());
    logLine(gServerError + "\n");
    closeAll();
    return -1;
  }
  std::wstring line = quoted(node) + L" " + quoted(wide(script)) + L" --app --no-open --port " + std::to_wstring(port) + (mute ? L" --mute" : L"");
  // The server's descriptors, as its C library is told of them when it starts (a count, a byte of flags each, a
  // handle each): 0 nothing, 1 and 2 the log, 3 where it writes lines for the stage, 4 where it reads the stage's
  // events, 5 where it reads what the stage reports (lints, voice failures).
  const HANDLE fds[6] = {nul, log, log, toStage[1], fromStage[0], stageErr[0]};
  const unsigned char kOpen = 0x01, kPipe = 0x08, kAppend = 0x20, kDevice = 0x40;
  const unsigned char kinds[6] = {(unsigned char)(kOpen | kDevice), (unsigned char)(kOpen | kAppend), (unsigned char)(kOpen | kAppend),
                                  (unsigned char)(kOpen | kPipe), (unsigned char)(kOpen | kPipe), (unsigned char)(kOpen | kPipe)};
  std::vector<BYTE> told(sizeof(int) + 6 + 6 * sizeof(HANDLE));
  const int count = 6;
  memcpy(told.data(), &count, sizeof count);
  memcpy(told.data() + sizeof count, kinds, 6);
  memcpy(told.data() + sizeof count + 6, fds, sizeof fds);
  STARTUPINFOEXW si{};
  si.StartupInfo.cb = sizeof si;
  si.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
  si.StartupInfo.hStdInput = nul;
  si.StartupInfo.hStdOutput = si.StartupInfo.hStdError = log;
  si.StartupInfo.cbReserved2 = (WORD)told.size();
  si.StartupInfo.lpReserved2 = told.data();
  HANDLE given[5] = {nul, log, toStage[1], fromStage[0], stageErr[0]}; // these and nothing else of ours reach it
  // CREATE_NO_WINDOW: a console that has no window. What the server starts (Claude Code, itself a console program)
  // shares it, and no black window opens for any of them.
  SIZE_T size = 0;
  InitializeProcThreadAttributeList(nullptr, 1, 0, &size);
  std::vector<BYTE> attrs(size);
  si.lpAttributeList = (LPPROC_THREAD_ATTRIBUTE_LIST)attrs.data();
  PROCESS_INFORMATION pi{};
  const bool started = InitializeProcThreadAttributeList(si.lpAttributeList, 1, 0, &size) &&
                       UpdateProcThreadAttribute(si.lpAttributeList, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, given, sizeof given, nullptr, nullptr) &&
                       CreateProcessW(node, line.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW | CREATE_SUSPENDED | EXTENDED_STARTUPINFO_PRESENT, nullptr, nullptr,
                                      &si.StartupInfo, &pi);
  if (!started) {
    gServerError = "node could not be started: " + lastError();
    logLine(gServerError + "\n");
    closeAll();
    return -1;
  }
  DeleteProcThreadAttributeList(si.lpAttributeList);
  AssignProcessToJobObject(gJob, pi.hProcess);
  ResumeThread(pi.hThread);
  CloseHandle(pi.hThread);
  for (HANDLE its : {log, nul, toStage[1], fromStage[0], stageErr[0]}) CloseHandle(its);
  become(stdin, toStage[0], _O_RDONLY);
  become(stdout, fromStage[1], 0);
  become(stderr, stageErr[1], 0);
  gServer = pi.hProcess;
  return (int)pi.dwProcessId;
}

int shellServerAlive(void) {
  if (!gServer) return 0;
  if (WaitForSingleObject(gServer, 0) == WAIT_TIMEOUT) return 1;
  CloseHandle(gServer);
  gServer = nullptr;
  return 0;
}

// A process with no window cannot be asked to stop. The server leaves by itself when the stage's events end
// ("the app closed": chat/server.mjs), stopping Claude and saving the chat on the way: so the stage stops
// talking, and waits for it. What is still running after that ends with the job.
void shellStopServer(void) {
  if (!gServer) return;
  for (FILE *stream : {stdout, stderr}) {
    const int nowhere = _open("NUL", _O_WRONLY);
    _dup2(nowhere, _fileno(stream));
    _close(nowhere);
  }
  if (WaitForSingleObject(gServer, 3000) != WAIT_OBJECT_0) TerminateJobObject(gJob, 1);
  CloseHandle(gServer);
  gServer = nullptr;
  if (gJob) TerminateJobObject(gJob, 0);
}
