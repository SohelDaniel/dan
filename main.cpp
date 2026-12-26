// tutor: reads an explanation written in the markup and plays it.
//
//   ./tutor scripts/bank.dan                 play it (hot-reloads when the file changes)
//   ./tutor scripts/bank.dan                 narrated by Inworld TTS (streamed) when an API key is found
//   ./tutor scripts/bank.dan --mute          no voice: estimated word timing
//   ./tutor scripts/bank.dan --voice-id Ashley --rate 1.1    another voice, asked to speak a little faster
//   ./tutor scripts/bank.dan --speed 1.5     played at one and a half times the speed, as a video is (pitch kept)
//   ./tutor scripts/bank.dan --record out.mp4
//   ./tutor scripts/bank.dan --readback      no window: run to the end, print the scene as markup
//   ./tutor scripts/bank.dan --board         no window: every formula the stage writes and the sentence it comes in, as JSON
//   ./tutor scripts/bank.dan --says          no window: every sentence as the voice says it, its {values} worked out
//   ./tutor scripts/bank.dan --check         no window: decodability test (readback -> parse -> same scene)
//   ./tutor s.dan --snapshot out --at 2,5.5,end   frames at those times -> out_2.png ... (hidden window, muted)
//   ./tutor s.dan --snapshot out --cover     a lesson's cover: the picture alone (no keys, no caption band), half size
//   ./tutor s.dan --layout-report out.json  no window: play it, check the layout every 0.5 s, write scores (and the timeline)
//   ./tutor s.dan --feature names           with a change that is still being proven switched on (markup/engine.hpp,
//                                            Features; also TUTOR_FEATURES=a,b and, live, "#!feature NAME on|off")
//   ./tutor s.dan --layout-report out.json --trace out.trace   and write down ten times a second what changed on the
//                                            stage (markup/trace.hpp), for tools/transitions.mjs
//   ./tutor s.dan --layout-report out.json --written 3.5       the script arriving a beat at a time, as in a lesson
//                                            being given: the tutor writing 3.5 times as fast as the voice speaks
//   ./tutor s.dan --placer old               labels at their old fixed offsets (also TUTOR_PLACER=old); default: placed
//   ./tutor live.dan --stdin                 live: lines arriving on stdin continue the running script
//                                            (no restart); a line "#!load <file>" reloads from scratch
//   ./tutor --app [--port 4747]              the app: one window with the interface and the stage in it; it starts
//                                            the chat server itself (in $TUTOR_HOME, or here) and stops it on quit
#include "markup/engine.hpp"
#include "markup/trace.hpp"
#include "rm/raymanim.hpp"
#include "rm/os.hpp"
#include "app/shell.h"
#include <csignal>
#include <unistd.h>
#ifdef __APPLE__
#include <objc/message.h>
#include <objc/runtime.h>
#endif
#include <cctype>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <system_error>
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <set>
#include <iostream>
#include <mutex>
#include <string>
#include <chrono>
#include <thread>

// live: the stage keeps talking and drawing even when it is behind other windows. macOS would
// otherwise throttle an occluded app (App Nap), and the conversation would stall.
static void keepAwake() {
#ifdef __APPLE__
  using Cls = id (*)(Class, SEL);
  id info = ((Cls)objc_msgSend)(objc_getClass("NSProcessInfo"), sel_registerName("processInfo"));
  id reason = ((id (*)(Class, SEL, const char *))objc_msgSend)(objc_getClass("NSString"),
                                                              sel_registerName("stringWithUTF8String:"), "live tutor stage");
  // NSActivityUserInitiated | NSActivityLatencyCritical
  id act = ((id (*)(id, SEL, unsigned long long, id))objc_msgSend)(info, sel_registerName("beginActivityWithOptions:reason:"),
                                                                   0x00FFFFFFULL | 0xFF00000000ULL, reason);
  ((id (*)(id, SEL))objc_msgSend)(act, sel_registerName("retain")); // held for the life of the process
#endif
}

static int usage() {
  std::fprintf(stderr,
               "usage: tutor <script.dan> [--mute] [--voice-id Harry] [--rate 1.0] [--speed 1.0] [--model inworld-tts-2]\n"
               "             [--inworld-key KEY] [--record out.mp4] [--readback] [--check] [--prepare-voice] [--font file.ttf]\n"
               "             [--theme NAME[:day|:night]] [--print-theme] [--layout-report out.json [--trace out.trace] [--written PACE]]\n"
               "voice: Inworld TTS; key from --inworld-key, $INWORLD_API_KEY or ./.inworld_key\n");
  return 2;
}

#ifdef __APPLE__
#include <IOKit/pwr_mgt/IOPMLib.h>
// what `caffeinate -u` does: declare user activity, which wakes the display for a few seconds
static void wakeDisplay() {
  IOPMAssertionID id;
  if (IOPMAssertionDeclareUserActivity(CFSTR("tutor snapshot"), kIOPMUserActiveLocal, &id) == kIOReturnSuccess)
    IOPMAssertionRelease(id);
}
#else
static void wakeDisplay() {}
#endif

// An installed app (Dan.app: put in place by the install command, replaced whole by an update) carries what it
// runs: the tutor's files in Contents/Resources/home, node and python in Contents/Resources/bin. Its home, or "".
static volatile std::sig_atomic_t gAskedToQuit = 0; // set by SIGTERM in the app

// Every window is opened through this: raylib 6.0 puts a window that is larger than the screen's free room two
// thousand million points away. macOS ends the app for it, so there it must not happen at all (app/shell.h,
// shellRoomAtLeast). Windows lets the window lie there, where nobody will ever see it (a 1280 by 830 stage on a
// laptop 768 high): a window that is nowhere on its screen is brought back to the screen's corner, its title
// bar in reach.
static void openWindow(int w, int h, const char *title) {
  shellRoomAtLeast(w, h);
  InitWindow(w, h, title);
  shellRoomAsItIs();
  if (!IsWindowReady()) return;
  const int m = GetCurrentMonitor();
  const Vector2 at = GetWindowPosition(), screen = GetMonitorPosition(m);
  const bool nowhere = at.x + w <= screen.x || at.x >= screen.x + GetMonitorWidth(m) || at.y + h <= screen.y || at.y >= screen.y + GetMonitorHeight(m);
  if (nowhere) SetWindowPosition((int)screen.x, (int)screen.y + 32);
}

static std::string installedHome() {
  const std::string home = rm::os::carried(rm::exePath()); // where an installed app would carry them, on this system
  return !home.empty() && FileExists((home + "/chat/server.mjs").c_str()) ? home : "";
}

// Which version this is: the line in VERSION, which a release writes into the app. From the repository: "dev".
static std::string version() {
  std::ifstream f(rm::ownFile("VERSION"));
  std::string v;
  return f && std::getline(f, v) && !v.empty() ? v : "dev";
}

int main(int argc, char **argv) {
  rm::os::init();
  std::string path, record, font, key, snapshot, at = "end", layoutReport, tracePath, themeSpec;
  float writtenPace = 0; // --written: the script arrives as it is written, this many times as fast as it is spoken
  std::string features;                                                                 // asked for by --feature
  std::string handedOn = std::getenv("TUTOR_FEATURES") ? std::getenv("TUTOR_FEATURES") : ""; // and by whoever started us
  bool printTheme = false;
  int windowX = -1, windowY = -1; // --window-pos X,Y: where the window opens (a side explanation beside the lesson)
  bool mute = false;
  bool readbackOnly = false, check = false, board = false, says = false, live = false, prepareVoice = false, app = false, cover = false;
  int port = 4747;
  mk::EngineOptions opt;
  if (const char *v = std::getenv("TUTOR_VOICE"); v && *v) opt.tts.voiceId = v; // --voice-id wins
  for (int i = 1; i < argc; i++) {
    std::string a = argv[i];
    if (a == "--voice") mute = false;
    else if (a == "--verbose" || a == "-v") opt.verbose = true;
    else if (a == "--mute" || a == "--no-voice") mute = true;
    else if (a == "--voice-id" && i + 1 < argc) opt.tts.voiceId = argv[++i];
    else if (a == "--rate" && i + 1 < argc) opt.tts.speakingRate = std::clamp((float)std::atof(argv[++i]), 0.5f, 1.5f); // how fast the voice is asked to speak
    else if (a == "--speed" && i + 1 < argc) opt.speed = std::clamp((float)std::atof(argv[++i]), 0.5f, 2.f); // how fast the lesson is played
    else if (a == "--model" && i + 1 < argc) opt.tts.modelId = argv[++i];
    else if (a == "--inworld-key" && i + 1 < argc) key = argv[++i];
    else if (a == "--wpm" && i + 1 < argc) opt.wpm = (float)std::atof(argv[++i]);
    else if (a == "--record" && i + 1 < argc) record = argv[++i];
    else if (a == "--readback") readbackOnly = true;
    else if (a == "--check") check = true;
    else if (a == "--board") board = true;
    else if (a == "--says") says = true;
    else if (a == "--prepare-voice") prepareVoice = true;
    else if (a == "--stdin") live = true;
    else if (a == "--app") app = live = true;
    else if (a == "--port" && i + 1 < argc) port = std::atoi(argv[++i]);
    else if (a == "--snapshot" && i + 1 < argc) snapshot = argv[++i];
    else if (a == "--at" && i + 1 < argc) at = argv[++i];
    else if (a == "--cover") cover = true;
    else if (a == "--layout-report" && i + 1 < argc) layoutReport = argv[++i];
    else if (a == "--trace" && i + 1 < argc) tracePath = argv[++i];
    else if (a == "--written" && i + 1 < argc) writtenPace = (float)std::atof(argv[++i]);
    else if (a == "--feature" && i + 1 < argc) features += std::string(",") + argv[++i];
    else if (a == "--placer" && i + 1 < argc) opt.newPlacer = std::string(argv[++i]) != "old";
    else if (a == "--font" && i + 1 < argc) font = argv[++i];
    else if (a == "--theme" && i + 1 < argc) themeSpec = argv[++i];
    else if (a == "--print-theme") printTheme = true;
    else if (a == "--version") { std::printf("%s\n", version().c_str()); return 0; }
    else if (a == "--window-pos" && i + 1 < argc) std::sscanf(argv[++i], "%d,%d", &windowX, &windowY);
    else if (a == "-h" || a == "--help") return usage();
    else if (path.empty() && a[0] != '-') path = a;
    else return usage();
  }
  if (argc == 1 && std::getenv("TUTOR_APP")) app = live = true; // opened as Tutor.app: its Info.plist says so
  // Opened from the Dock or Spotlight the app gets macOS's bare PATH (/usr/bin:/bin:…), where there is no node and
  // no claude; the PATH of the terminal it was installed from comes along as TUTOR_PATH (seen on 2026-11-28: a PATH
  // written in the app's Info.plist reaches it only when it is opened with `open`)
  if (const char *p = std::getenv("TUTOR_PATH"); app && p && *p) rm::os::setEnv("PATH", p);
  // An installed app is told nothing: it finds its own files, and keeps what the learner makes (chats, settings,
  // the voice key, the caches) in a folder of theirs, where an update does not reach. It brings node and python;
  // Claude Code is the learner's own, looked for where its installer puts it and where Homebrew puts things.
  const std::string installed = installedHome();
  if (!installed.empty()) {
    const std::string resources = installed.substr(0, installed.rfind('/'));
    const char *told = std::getenv("TUTOR_DATA");
    const std::string data = told && *told ? told : rm::os::userData();
    rm::os::setEnv("TUTOR_HOME", installed);
    rm::os::setEnv("TUTOR_ENGINE", rm::exePath());
    rm::os::setEnv("TUTOR_DATA", data);
    rm::os::setEnv("PATH", rm::os::installedPath(resources + "/bin"));
    if (argc == 1) app = live = true; // opened as the app
    if (app) {
      std::error_code failed;
      std::filesystem::create_directories(data, failed);
      if (chdir(data.c_str()) != 0) {
        std::fprintf(stderr, "dan: cannot open its folder %s\n", data.c_str());
        return 1;
      }
    }
  }
  if (path.empty() && !app && !printTheme) return usage();
  if (!tracePath.empty() && layoutReport.empty()) { std::fprintf(stderr, "--trace goes with --layout-report\n"); return 2; }
  if (writtenPace > 0 && layoutReport.empty()) { std::fprintf(stderr, "--written goes with --layout-report\n"); return 2; }
  if (std::string unknown; !opt.features.take(features, unknown)) {
    std::fprintf(stderr, "no feature is called \"%s\" (there is: %s)\n", unknown.c_str(), mk::Features::kAll);
    return 2;
  }
  // A name handed on in the environment comes from a settings file, which outlives a switch: one this engine
  // does not have is said and left out, where a flag typed for this run is refused.
  for (const std::string &left : opt.features.takeKnown(handedOn))
    std::fprintf(stderr, "features: no feature is called \"%s\" here (there is: %s); left out\n", left.c_str(), mk::Features::kAll);
  if (!opt.features.on().empty()) std::fprintf(stderr, "features: %s\n", opt.features.on().c_str());
  // the developer's app is started by the Dock, from nowhere: its home (the repository: the key file, the caches,
  // the server) is given to it
  if (const char *home = std::getenv("TUTOR_HOME"); installed.empty() && app && home && *home && chdir(home) != 0) {
    std::fprintf(stderr, "tutor: cannot open its home %s\n", home);
    return 1;
  }
  if (!themeSpec.empty()) { // the stage in another look: a file, or a name in themes/, then :day or :night
    std::string err;
    if (!rm::loadTheme(themeSpec, err)) { std::fprintf(stderr, "theme: %s\n", err.c_str()); return 2; }
  }
  if (printTheme) { std::printf("%s\n", rm::themeJson().c_str()); return 0; } // for the page, which wears the same look
  if (const char *pl = std::getenv("TUTOR_PLACER"); pl && std::string(pl) == "old") opt.newPlacer = false;
  opt.tts.apiKey = mk::Tts::loadKey(key);
  opt.voice = !mute && !opt.tts.apiKey.empty();
  opt.recording = !record.empty();
  opt.offline = !record.empty() || !snapshot.empty() || !layoutReport.empty();
  if (opt.offline) opt.speed = 1; // a video, a frame and a report are made at the lesson's own pace

  // ---------------------------------------------------------- layout report: play headless, sample the checker
  if (!layoutReport.empty()) {
    SetTraceLogLevel(LOG_ERROR); // stdout carries the report
    rm::initFontMetrics(font.empty() ? nullptr : font.c_str());
    opt.voice = false;
    opt.quiet = true;
    mk::Engine eng(opt);
    // --written: the script arrives a beat at a time; what has not arrived yet waits here
    std::vector<mk::Beat> beats;
    size_t arrived = 0;
    float answerBegan = 0;
    if (writtenPace > 0) {
      std::ifstream file(path);
      std::stringstream text;
      text << file.rdbuf();
      beats = mk::asWritten(text.str(), writtenPace);
    }
    if (beats.empty()) eng.load(path);
    else eng.loadText(beats[arrived++].text);
    auto esc = [](const std::string &s) {
      std::string o;
      for (char c : s) { if (c == '"' || c == '\\') o += '\\'; if ((unsigned char)c >= 0x20) o += c; }
      return o;
    };
    const float dt = 1.f / 60;
    float t = 0, worst = 100, sum = 0;
    int samples = 0, maxOverlaps = 0, settle = 0;
    std::string series;
    std::vector<std::string> finalMsgs, worstMsgs;
    float worstAt = 0;
    place::Report last;
    std::unique_ptr<mk::Trace> trace;
    if (!tracePath.empty()) {
      trace = std::make_unique<mk::Trace>(tracePath);
      if (!trace->open()) { std::fprintf(stderr, "can't write %s\n", tracePath.c_str()); return 1; }
    }
    const int longest = 60 * 3600; // an hour of stage time: a whole lesson, its parts joined, passes a quarter of one
    for (int frame = 0; frame < longest; frame++) {
      if (eng.waiting()) eng.resume();
      while (arrived < beats.size() && (beats[arrived].opens ? eng.finished() : t - answerBegan >= beats[arrived].after)) {
        if (beats[arrived].opens) answerBegan = t;
        eng.appendText(beats[arrived++].text);
      }
      eng.update(dt);
      t += dt;
      bool done = eng.finished() && arrived == beats.size();
      if (done) settle++;
      bool reported = frame % 30 == 29 || settle == 60; // the report's own look, every half second
      bool traced = trace && frame % mk::Trace::kEvery == mk::Trace::kEvery - 1;
      if (reported || traced) {
        std::vector<std::string> msgs;
        std::vector<char> ghostly;
        place::Report now = eng.layoutCheck(&msgs, &ghostly);
        if (trace) trace->sample(eng, t, now, msgs, ghostly);
        if (!reported) continue;
        last = now;
        if (last.score < worst) { worst = last.score; worstMsgs = msgs; worstAt = t; }
        sum += last.score;
        samples++;
        maxOverlaps = std::max(maxOverlaps, last.overlaps);
        char b[64];
        std::snprintf(b, sizeof b, "%s[%.1f,%.1f,%d]", series.empty() ? "" : ",", t, last.score, last.overlaps);
        series += b;
        if (settle == 60) { finalMsgs = msgs; break; }
      }
    }
    FILE *f = layoutReport == "-" ? stdout : std::fopen(layoutReport.c_str(), "w");
    if (!f) { std::fprintf(stderr, "can't write %s\n", layoutReport.c_str()); return 1; }
    std::fprintf(f, "{\"script\":\"%s\",\"features\":\"%s\",\"final\":%.1f,\"worst\":%.1f,\"mean\":%.1f,\"maxOverlaps\":%d,\"labelFlips\":%d,\"samples\":[%s],\"issues\":[",
                 esc(path).c_str(), opt.features.on().c_str(), last.score, worst, samples ? sum / samples : 100.f, maxOverlaps, eng.labelFlips, series.c_str());
    for (size_t i = 0; i < finalMsgs.size(); i++) std::fprintf(f, "%s\"%s\"", i ? "," : "", esc(finalMsgs[i]).c_str());
    std::fprintf(f, "],\"worstAt\":%.1f,\"worstIssues\":[", worstAt);
    for (size_t i = 0; i < worstMsgs.size(); i++) std::fprintf(f, "%s\"%s\"", i ? "," : "", esc(worstMsgs[i]).c_str());
    std::fprintf(f, "],\"flips\":[");
    for (size_t i = 0; i < eng.flipLog.size(); i++) std::fprintf(f, "%s\"%s\"", i ? "," : "", esc(eng.flipLog[i]).c_str());
    std::fprintf(f, "],\"timeline\":[");
    for (size_t i = 0; i < eng.timeline.size(); i++) std::fprintf(f, "%s\"%s\"", i ? "," : "", esc(eng.timeline[i]).c_str());
    // an empty stage has no extent: its fill is 0, never nan (which is not JSON)
    auto num = [](float v) { return std::isfinite(v) ? v : 0.f; };
    std::fprintf(f, "],\"composition\":{\"fill\":%.2f,\"offset\":%.2f}}\n", num(last.fill), num(last.offset));
    if (f != stdout) std::fclose(f);
    return 0;
  }

  // ---------------------------------------------------------- the voice of every line into the disk cache, nothing played
  if (prepareVoice) {
    if (!opt.voice) { std::fprintf(stderr, "--prepare-voice: no voice (muted, or no Inworld key)\n"); return 1; }
    SetTraceLogLevel(LOG_ERROR);
    rm::initFontMetrics(font.empty() ? nullptr : font.c_str());
    mk::Engine eng(opt);
    if (!eng.load(path)) return 1;
    int total = 0, ready = 0, failed = 0;
    for (;;) {
      eng.voiceProgress(total, ready, failed);
      std::fprintf(stderr, "\rvoice: %d of %d lines ready%s", ready, total, failed ? (", " + std::to_string(failed) + " failed").c_str() : "");
      if (ready + failed >= total) break;
      std::this_thread::sleep_for(std::chrono::milliseconds(250));
    }
    std::fprintf(stderr, "\n");
    return failed ? 1 : 0;
  }

  // ---------------------------------------------------------- what the voice says, with no window: a line a sentence
  if (says) {
    SetTraceLogLevel(LOG_ERROR); // stdout carries the sentences
    opt.instant = true;
    opt.voice = false;
    mk::Engine eng(opt);
    eng.load(path);
    eng.runToEnd();
    for (auto &line : eng.spokenLines()) std::printf("%s\n", line.c_str());
    return 0;
  }

  // ---------------------------------------------------------- the board: what the stage wrote, with no window
  if (board) {
    SetTraceLogLevel(LOG_ERROR); // stdout carries the board
    opt.instant = true;
    opt.shadow = true; // no layout and no typesetting: what was written is in the script and its values
    opt.voice = false;
    mk::Engine eng(opt);
    eng.keepBoard();
    eng.load(path); // a line the parser refused is not on the stage either: the board is of what is
    eng.runToEnd();
    std::printf("%s", eng.boardJson().c_str());
    return 0;
  }

  // ---------------------------------------------------------- headless modes
  if (readbackOnly || check) {
    SetTraceLogLevel(LOG_ERROR); // stdout carries the readback
    rm::initFontMetrics(font.empty() ? nullptr : font.c_str()); // real text sizes without a window
    opt.instant = true;
    opt.voice = false;
    mk::Engine eng(opt);
    bool ok = eng.load(path);
    eng.runToEnd();
    if (live) { // headless live: chunks separated by "#!chunk" lines, each appended to the finished stage
      std::string line, chunk;
      auto flush = [&] { if (!chunk.empty()) { ok = eng.appendText(chunk) && ok; eng.runToEnd(); chunk.clear(); } };
      while (std::getline(std::cin, line)) {
        if (line.rfind("#!chunk", 0) == 0) flush();
        else chunk += line + "\n";
      }
      flush();
    }
    std::string rb = eng.readback(true);
    if (readbackOnly) std::printf("%s", rb.c_str());
    if (check) {
      // Decodability: the final scene, written back in the vocabulary and re-read,
      // must give the same scene.
      std::string model = eng.readback(false);
      mk::Engine again(opt);
      again.loadText(model);
      again.runToEnd();
      std::string model2 = again.readback(false);
      bool same = model == model2;
      auto lints = eng.lintMessages();
      int zero = 0;
      for (auto &l : lints) if (l.rfind("zero", 0) == 0 || l.rfind("identity", 0) == 0 || l.rfind("tex", 0) == 0 || l.rfind("draw", 0) == 0) zero++;
      std::printf("decodable: %s\n", same ? "yes (readback re-parses to the same scene)" : "NO");
      if (!same) std::printf("--- first\n%s--- re-read\n%s", model.c_str(), model2.c_str());
      std::printf("axiom warnings: %d\n", zero);
      std::printf("%s\n", eng.pointingReport().c_str());
      for (auto &l : lints) std::printf("  %s\n", l.c_str());
      // the layout checker on the final scene: what overlaps by accident
      std::vector<std::string> layoutMsgs;
      place::Report lr = eng.layoutCheck(&layoutMsgs);
      std::set<std::string> seen;
      int shown = 0;
      for (auto &m : layoutMsgs)
        if (seen.insert(m).second && shown++ < 6) std::printf("  layout: %s\n", m.c_str());
      std::printf("layout score: %.0f/100\n", lr.score);
      return (same && ok && zero == 0) ? 0 : 1;
    }
    return ok ? 0 : 1;
  }

  // ---------------------------------------------------------- snapshot: frames at given times, offscreen
  if (!snapshot.empty()) {
    wakeDisplay(); // a sleeping display gives no GL context, and the hidden window would crash
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    SetTraceLogLevel(LOG_WARNING);
    openWindow(rm::W, mk::kWindowH, "tutor snapshot");
    if (!IsWindowReady()) {
      std::fprintf(stderr, "snapshot: no window (is the display asleep?)\n");
      return 2;
    }
    rm::initGraphics();
    rm::initFonts(font.empty() ? nullptr : font.c_str());
    opt.voice = false;
    opt.quiet = true;
    if (cover) opt.controls = false; // a cover is the lesson's picture, not the window's
    mk::Engine eng(opt);
    eng.load(path);
    RenderTexture2D rt = LoadRenderTexture(rm::W, mk::kWindowH);
    std::vector<std::string> times;
    for (size_t s = 0, e; s <= at.size(); s = e + 1) {
      e = at.find(',', s);
      if (e == std::string::npos) e = at.size();
      if (e > s) times.push_back(at.substr(s, e - s));
    }
    const float dt = 1.f / 60;
    float t = 0;
    auto shoot = [&](const std::string &label) {
      // let pending formulas typeset (the helper answers in milliseconds once warm)
      for (int i = 0; i < 40; i++) { eng.update(0); BeginTextureMode(rt); eng.draw(); EndTextureMode(); }
      BeginTextureMode(rt);
      eng.draw();
      EndTextureMode();
      Image img = LoadImageFromTexture(rt.texture);
      ImageFlipVertical(&img);
      if (cover) { // the video frame, without the caption band under it
        ImageCrop(&img, {0, 0, (float)rm::W, (float)rm::H});
        ImageResize(&img, rm::W / 2, rm::H / 2);
      }
      std::string out = snapshot + "_" + label + ".png";
      ExportImage(img, out.c_str());
      UnloadImage(img);
      std::printf("%s\n", out.c_str());
    };
    for (auto &w : times) {
      if (w == "end") {
        for (int guard = 0; guard < 60 * 600 && !eng.finished(); guard++) {
          if (eng.waiting()) eng.resume();
          eng.update(dt);
          t += dt;
        }
        for (int i = 0; i < 90; i++) eng.update(dt); // settle entrances and easing
      } else {
        float target = (float)std::atof(w.c_str());
        while (t < target) {
          if (eng.waiting()) eng.resume();
          eng.update(dt);
          t += dt;
        }
      }
      shoot(w);
    }
    UnloadRenderTexture(rt);
    CloseWindow();
    return 0;
  }

  // ---------------------------------------------------------- window
  // live: no vsync (a hidden window's buffer swap can block on macOS); SetTargetFPS paces frames
  // recording: a hidden window (the video is the output; nothing to watch while it renders), and no vsync, so
  // frames come as fast as they render (video time is fixed at 1/60 s a frame)
  if (!record.empty()) wakeDisplay();
  if (app && shellAlreadyOpen(port)) return 0; // opened a second time: the first has come forward
  // a test run of the app (TUTOR_APP_SHOT) keeps its window hidden: it must not land on the desktop of someone at
  // work, or be tiled, focused or closed by them. TUTOR_APP_SIZE=WxH gives it the size to be tested at
  const bool testRun = app && std::getenv("TUTOR_APP_SHOT");
  int appW = 1490, appH = 922; // room for the stage at full size beside a sidebar; the page lays it out
  if (const char *e = std::getenv("TUTOR_APP_SIZE"); testRun && e) std::sscanf(e, "%dx%d", &appW, &appH);
  // A screen with less room than that (a 13-inch MacBook: 1440 points across, about 800 down beside the Dock): the
  // window is the room's size, under its title bar, and lies in the room's corner. Larger, its edges were out of
  // reach. The page lays itself out for whatever it is given.
  const int kTitleBar = 28;
  int roomX = 0, roomY = 0, roomW = 0, roomH = 0;
  if (app && !testRun) shellScreenRoom(&roomX, &roomY, &roomW, &roomH);
  const bool fitted = roomW > 0 && (appW > roomW || appH > roomH - kTitleBar);
  if (fitted) { appW = std::min(appW, roomW); appH = std::min(appH, roomH - kTitleBar); }
  // (where the app's window is the shell's own, the stage's window opens hidden and is first seen inside it)
  const bool unseen = testRun || std::getenv("TUTOR_TOUCH") || (app && shellOwnWindow());
  SetConfigFlags(FLAG_MSAA_4X_HINT | (record.empty() ? FLAG_WINDOW_HIGHDPI : FLAG_WINDOW_HIDDEN) | (unseen ? FLAG_WINDOW_HIDDEN : 0) |
                 (live || !record.empty() ? 0 : FLAG_VSYNC_HINT) | (app ? FLAG_WINDOW_RESIZABLE : 0));
  if (live) keepAwake();
  SetTraceLogLevel(LOG_WARNING);
  if (app) openWindow(appW, appH, installed.empty() ? "Tutor" : "Dan");
  else openWindow(rm::W, mk::kWindowH, ("tutor — " + path).c_str());
  if (!IsWindowReady()) { // no screen to open on (asleep, or none): say so, and do not go on into a window that is not there
    std::fprintf(stderr, "tutor: no display to open a window on\n");
    return 1;
  }
  if (fitted) SetWindowPosition(roomX + (roomW - appW) / 2, roomY + kTitleBar);
  if (windowX >= 0 && windowY >= 0) SetWindowPosition(windowX, windowY);
  SetTargetFPS(record.empty() && !app ? 60 : 0); // the app paces itself: it serves its window between frames (shellWait)
  SetExitKey(live ? KEY_NULL : KEY_ESCAPE); // live: Esc cancels typing, it doesn't close the stage
  opt.events = live;
  rm::initGraphics();
  rm::initFonts(font.empty() ? nullptr : font.c_str());

  // the app: the interface in the same window, and the chat server as a child that speaks to this stage's stdin
  // TUTOR_APP_PAGE: a page of the interface to open on instead of the chat ("#course/<id>"), for looking at it
  const std::string serverLog = ".tutor_cache/server.log",
                    appUrl = "http://127.0.0.1:" + std::to_string(port) + "/" + (std::getenv("TUTOR_APP_PAGE") ? std::getenv("TUTOR_APP_PAGE") : "");
  const std::string voiceDefault = opt.tts.voiceId;
  float serverCheck = 0;
  // The app keeps its server up, and its window is never blank: "starting", then the page; and if the server does
  // not come up, why. A server that keeps dying is tried again at longer and longer intervals.
  double serverSince = 0, nextTry = 0;
  int tries = 0;
  bool pageUp = false, slowSaid = false, serverRan = false; // serverRan: the last start did start a process
  auto logTail = [&serverLog] { // the last few lines the server wrote: usually the reason
    std::ifstream f(serverLog, std::ios::ate);
    std::streamoff size = f.tellg(), from = std::max<std::streamoff>(0, size - 700);
    f.seekg(from);
    std::string tail(std::istreambuf_iterator<char>(f), {});
    return from > 0 ? tail.substr(tail.find('\n') + 1) : tail; // from a whole line on
  };
  auto startServer = [&] {
    serverSince = GetTime();
    pageUp = slowSaid = false;
    nextTry = serverSince + std::min(8, 1 << std::min(tries++, 3));
    serverRan = shellStartServer(port, serverLog.c_str(), mute, rm::ownFile("chat/server.mjs").c_str()) >= 0;
    if (!serverRan) shellNotice("The tutor could not start", shellServerError());
  };
  double frameGap = 1.0 / 60, frameDue = 0; // the app: seconds between frames of the stage, and when the next is due
  if (app) {
#ifdef SIGPIPE
    std::signal(SIGPIPE, SIG_IGN); // a server that went away must not take the window with it
#endif
    std::signal(SIGTERM, [](int) { gAskedToQuit = 1; }); // asked to quit from outside (an update replacing the app): leave as from the menu, the server stopped and the chat saved
    shellAttach(GetWindowHandle());
    MakeDirectory(".tutor_cache");
    shellNotice("Starting…", "");
    startServer();
  }

  if (app) opt.controls = false; // the app's bar under the stage is the timeline and names the keys; the markup's dictionary line is for writing scripts
  mk::Engine eng(opt);
  if (app) { eng.loadText(""); eng.setShowDictionary(false); }
  else eng.load(path);
  if (!record.empty()) eng.setShowDictionary(false); // the caption is for learning the language, not for a video
  long modTime = GetFileModTime(path.c_str());
  float reloadCheck = 0, endTimer = 0;
  rm::Recorder rec;
  if (!record.empty()) rec.start(record.c_str(), 60);
  int shot = 0;

  if (live) rm::os::byLine(stdout); // events reach the server line by line
  // live: a reader thread hands stdin lines to the frame loop
  std::mutex inMu;
  std::deque<std::string> inLines;
  if (live) {
    std::thread([&inMu, &inLines, app] {
      std::string line;
      while (!app && std::getline(std::cin, line)) {
        std::lock_guard<std::mutex> lk(inMu);
        inLines.push_back(line);
      }
      // the app: the server may be started again, and its lines then arrive on the same descriptor
      std::string buf;
      char chunk[4096];
      while (app) {
        ssize_t n = read(fileno(stdin), chunk, sizeof chunk); // (not descriptor 0 by number: a Windows program with no console has its streams elsewhere)
        if (n <= 0) { buf.clear(); std::this_thread::sleep_for(std::chrono::milliseconds(100)); continue; }
        buf.append(chunk, (size_t)n);
        for (size_t nl; (nl = buf.find('\n')) != std::string::npos; buf.erase(0, nl + 1)) {
          std::lock_guard<std::mutex> lk(inMu);
          inLines.push_back(buf.substr(0, nl));
        }
      }
    }).detach();
  }

  // live: the learner can type on the stage itself; the server shows thinking / listening states
  bool typing = false, pausedForTyping = false;
  std::string typed, uiState = "idle", echo;
  int partNow = 0;   // the lecture part on stage, and how long since it started
  float partT = 0;
  std::string captureDir; // #!capture <dir>: this frame and the stage as of now, written after it is drawn
  float uiT = 0;
  auto jsonStr = [](const std::string &s) {
    std::string o = "\"";
    for (unsigned char c : s) {
      if (c == '"' || c == '\\') { o += '\\'; o += (char)c; }
      else if (c >= 0x20) o += (char)c;
    }
    return o + "\"";
  };
  auto popUtf8 = [](std::string &s) {
    while (!s.empty() && ((unsigned char)s.back() & 0xC0) == 0x80) s.pop_back();
    if (!s.empty()) s.pop_back();
  };

  // TUTOR_SHOT=file.png:seconds saves the real window's own frame (high-DPI and all) and quits: the one
  // check offscreen snapshots can't make
  std::string shotFile;
  float shotAt = 0, shotClock = 0;
  // TUTOR_BURST=prefix:seconds:frames saves that many consecutive frames of the real window from then on (for
  // flicker: what changes from one frame to the next, which sampled snapshots can't see)
  std::string burstPrefix;
  float burstAt = -1;
  int burstFrames = 0, burstDone = 0;
  if (const char *e = std::getenv("TUTOR_BURST"); e) {
    char pre[512] = {0};
    if (std::sscanf(e, "%511[^:]:%f:%d", pre, &burstAt, &burstFrames) == 3) burstPrefix = pre;
  }
  // A look at the app's window, which screen capture cannot see: the interface (web.png), the stage's own frame
  // (stage.png), where the stage sits (place.txt), how long the page waits for the app (pump.txt), who has the
  // keyboard (keys.txt: "page", also after a click on the stage), and what a line of JavaScript returned in the
  // page (js.txt: scroll a list, click a button, ask a question).
  //   TUTOR_APP_SHOT=dir:seconds [TUTOR_APP_JS=…]   at that time, then quit (a test run)
  //   .tutor_cache/look                              a file holding a folder, and a line of JavaScript if wanted: the
  //                                                  running app writes the look there within eight seconds and
  //                                                  carries on (an app opened from the Dock can be looked at too)
  struct Look {
    std::string dir, js;
    float at = 0;         // on the shot clock
    bool quit = false, pump = false, ran = false, taken = false;
    bool wanted() const { return !dir.empty(); }
  } look;
  if (const char *e = std::getenv("TUTOR_APP_SHOT"); app && e && std::strchr(e, ':')) {
    look.dir.assign(e, std::strrchr(e, ':'));
    look.at = (float)std::atof(std::strrchr(e, ':') + 1);
    look.quit = true;
    if (const char *js = std::getenv("TUTOR_APP_JS")) look.js = js;
  }
  // TUTOR_TOUCH=x,y,seconds[,click]: a test's hand on the picture (nobody can hover in a hidden window), at a
  // place in the frame from that moment on, with a click 0.9 s later
  // (TUTOR_TOUCH=@id,seconds[,click]: on the thing of that name, wherever it stands)
  // …,drag=DX:DY: instead of the click, a press there that moves that far in 0.6 s and lets go; …,zoom=Z: a pinch
  // to Z times, 0.3 s after the hand is there
  // …,window: the hand's place is not given to the stage: the window is told the pointer moved there, as the
  // system tells it, and the stage has to learn of it the way it learns of a real pointer (the click is still
  // the test's). pointer.txt among a hidden run's files is where the stage then believes the pointer to be
  struct { bool on = false, click = false, zoomed = false, window = false; Vector2 at{0, 0}, drag{0, 0}, told{-1, -1}; float zoom = 0; double from = 0; std::string ref; } fakeHand;
  Vector2 pointerSeen{0, 0}; // the pointer's place in the frame as the window last gave it
  if (const char *e = std::getenv("TUTOR_TOUCH")) {
    float x = 0, y = 0, from = 0;
    char ref[128] = "";
    if (std::sscanf(e, "@%127[^,],%f", ref, &from) == 2) fakeHand.ref = ref;
    fakeHand.on = !fakeHand.ref.empty() || std::sscanf(e, "%f,%f,%f", &x, &y, &from) == 3;
    fakeHand.at = {x, y};
    fakeHand.from = from;
    fakeHand.click = std::strstr(e, ",click") != nullptr;
    fakeHand.window = std::strstr(e, ",window") != nullptr;
    if (const char *d = std::strstr(e, ",drag=")) std::sscanf(d, ",drag=%f:%f", &fakeHand.drag.x, &fakeHand.drag.y);
    if (const char *z = std::strstr(e, ",zoom=")) fakeHand.zoom = (float)std::atof(z + 6);
  }
  eng.touchable(record.empty()); // someone is at this window (a recording has no one)
  if (record.empty()) shellGestures(GetWindowHandle());
  if (const char *e = std::getenv("TUTOR_SHOT"); e && std::strchr(e, ':')) {
    shotFile.assign(e, std::strchr(e, ':'));
    shotAt = (float)std::atof(std::strchr(e, ':') + 1);
  }

  while (!WindowShouldClose() && !gAskedToQuit) {
    // a hitch is clamped so motion doesn't jump, but not while the voice speaks: then
    // animations must keep pace with the audio clock
    float dt = record.empty() ? std::min(GetFrameTime(), eng.speaking() ? 0.25f : 0.05f) : 1.f / 60.f;
    if (app) {
      // the stage's view is a pane of the window: the frame is drawn to fit it, and the pointer is read through that
      if (double ox, oy; shellCanvas(&ox, &oy)) SetMouseOffset((int)-ox, (int)oy);
      rm::fitFrame((float)GetScreenWidth(), (float)GetScreenHeight(), (float)rm::W, (float)mk::kWindowH);
      // an app that sits open all day should not draw sixty frames a second of a still picture: half that while
      // nothing plays, moves or is being typed (the interface does not wait for these frames: see shellWait)
      Vector2 md = GetMouseDelta();
      bool lively = !eng.finished() || eng.speaking() || typing || uiState != "idle" || md.x != 0 || md.y != 0 || IsMouseButtonDown(MOUSE_BUTTON_LEFT);
      frameGap = lively ? 1.0 / 60 : 1.0 / 30;
      if ((serverCheck += dt) > 1) { // the server is this app's to keep up: started again if it ever stops
        serverCheck = 0;
        if (std::ifstream ask(".tutor_cache/look"); ask && !look.wanted()) { // someone wants a look at this window
          std::getline(ask, look.dir);
          std::getline(ask, look.js);
          look.at = shotClock + 7;
          std::remove(".tutor_cache/look");
        }
        if (!shellServerAlive()) {
          if (serverRan) shellNotice("The tutor's server stopped. Starting it again…", logTail().c_str()); // and why, from its log
          serverRan = pageUp = false;
          if (GetTime() >= nextTry) startServer();
        } else if (!pageUp && !slowSaid && GetTime() - serverSince > 12) { // alive, but no page from it yet
          slowSaid = true;
          shellNotice("The tutor is taking long to start", logTail().c_str());
        }
      }
    }

    if (live) {
      std::string chunk;
      std::deque<std::string> got;
      {
        std::lock_guard<std::mutex> lk(inMu);
        got.swap(inLines);
      }
      for (auto &l : got) {
        if (l.rfind("#!", 0) == 0 && !chunk.empty()) { eng.appendText(chunk); chunk.clear(); }
        if (l.rfind("#!load ", 0) == 0) { // "#!load F [LINE]": with LINE, everything before it is on stage already
          path = l.substr(7);
          int from = 0;
          size_t sp = path.rfind(' ');
          if (sp != std::string::npos && sp + 1 < path.size() &&
              std::all_of(path.begin() + (long)sp + 1, path.end(), [](unsigned char c) { return std::isdigit(c); })) {
            from = std::atoi(path.c_str() + sp + 1);
            path.resize(sp);
          }
          eng.load(path);
          if (from > 0) eng.seekStep(eng.stepAtLine(from));
          if (!app) SetWindowTitle(("tutor — " + path).c_str());
        } else if (l.rfind("#!seek ", 0) == 0) { // back into a lecture after a detour: from this step
          eng.seekStep((size_t)std::atol(l.c_str() + 7));
        } else if (l.rfind("#!voice ", 0) == 0) { // a Say line ahead of its beat: start its audio now
          eng.prefetchVoice(l.substr(8));
        } else if (l == "#!ready") { // the app's server is listening: show its page
          if (app) { shellLoad(appUrl.c_str()); pageUp = true; tries = 0; }
        } else if (l.rfind("#!voice-set ", 0) == 0) { // "#!voice-set on|off SPEED [VOICE]": the next sentence uses it
          char on[8] = {0}, id[128] = {0};
          float rate = 1;
          if (std::sscanf(l.c_str() + 12, "%7s %f %127s", on, &rate, id) >= 2)
            eng.setVoice(std::string(on) == "on", *id ? id : voiceDefault, rate);
        } else if (l.rfind("#!theme ", 0) == 0) { // "#!theme NAME[:day|:night]": the stage in another look, from the next frame
          std::string err;
          if (!rm::loadTheme(l.substr(8), err)) std::fprintf(stderr, "theme: %s\n", err.c_str());
        } else if (l == "#!interrupt") {
          eng.interrupt();
        } else if (eng.playerLine(l)) { // play, pause, a sentence back or on, a sentence gone to: the player's bar
        } else if (eng.touchLine(l)) {  // "#!touch on|off|clear|drop": whether a click on a thing asks about it, and letting go
        } else if (eng.featureLine(l)) { // "#!feature NAME on|off": a change still being proven, from the next frame
        } else if (l.rfind("#!capture ", 0) == 0) {
          captureDir = l.substr(10);
        } else if (l.rfind("#!state ", 0) == 0) { // "#!state thinking <question>" | listening | idle
          std::string rest = l.substr(8);
          size_t sp = rest.find(' ');
          uiState = rest.substr(0, sp);
          if (sp != std::string::npos) echo = rest.substr(sp + 1);
          uiT = 0;
        } else {
          chunk += l + "\n";
        }
      }
      if (!chunk.empty()) eng.appendText(chunk);
    }

    uiT += dt;
    if (live && typing) {
      for (int c; (c = GetCharPressed()) != 0;) {
        int n;
        const char *u = CodepointToUTF8(c, &n);
        typed.append(u, n);
      }
      if (IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) popUtf8(typed);
      if (IsKeyPressed(KEY_ESCAPE)) {
        typing = false;
        if (pausedForTyping && eng.paused()) eng.togglePause();
      } else if (IsKeyPressed(KEY_ENTER) && !typed.empty()) {
        typing = false;
        if (typed[0] == '?') { // "?…": a question about this moment, answered beside the lesson, which stays paused
          std::string q = typed.substr(1);
          while (!q.empty() && q[0] == ' ') q.erase(0, 1);
          if (!eng.paused()) eng.togglePause();
          std::printf("@ev explain %s\n", jsonStr(q).c_str());
          echo = q.empty() ? "explain this" : q;
        } else {
          if (pausedForTyping && eng.paused()) eng.togglePause();
          std::printf("@ev input %s\n", jsonStr(typed).c_str());
          echo = typed;
        }
        uiState = "thinking";
        uiT = 0;
      }
    } else if (app) {
      while (GetCharPressed()) {} // the app's question box is the page's: nothing is typed on the stage
    } else if (live) {
      // start typing: any key that makes a character (space pauses, as always)
      for (int c; (c = GetCharPressed()) != 0;) {
        if (c == ' ') continue;
        int n;
        const char *u = CodepointToUTF8(c, &n);
        typed.assign(u, n);
        typing = true;
        pausedForTyping = !eng.paused();
        if (pausedForTyping) eng.togglePause(); // the voice waits while you type
        break;
      }
    }

    { // the learner's hand: a slider dragged, a thing named under the pointer, a click that asks about it
      Vector2 hand = pointerSeen = rm::inFrame(GetMousePosition());
      bool handDown = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
      if (fakeHand.on) { // a test's hand: at a place in the frame from a moment on, and a click there
        double t = GetTime();
        if (!fakeHand.ref.empty()) eng.touchSpot(fakeHand.ref, fakeHand.at);
        if (!fakeHand.window) hand = t >= fakeHand.from ? fakeHand.at : Vector2{2, 2};
        else if (t >= fakeHand.from && (std::fabs(fakeHand.at.x - fakeHand.told.x) > 0.5f || std::fabs(fakeHand.at.y - fakeHand.told.y) > 0.5f)) {
          Vector2 p = rm::fromFrame(fakeHand.told = fakeHand.at); // through the window: it arrives as a pointer's move does
          shellPointerAt(GetWindowHandle(), p.x, p.y);
        }
        handDown = fakeHand.click && t >= fakeHand.from + 0.9 && t < fakeHand.from + 1.0;
        if (app && handDown) shellStageClicked(); // as a real click does: the stage's view takes the keyboard
        if (fakeHand.drag.x != 0 || fakeHand.drag.y != 0) {
          float k = (float)std::clamp((t - fakeHand.from - 1.0) / 0.6, 0.0, 1.0);
          if (t >= fakeHand.from + 0.9) hand = {fakeHand.at.x + fakeHand.drag.x * k, fakeHand.at.y + fakeHand.drag.y * k};
          handDown = t >= fakeHand.from + 0.9 && t < fakeHand.from + 1.8;
        }
      }
      eng.touch(hand, handDown, GetFrameTime());
      // a closer look: a pinch, or the wheel with Command held, about the pointer; two fingers move the view
      float pinch = (float)shellPinch();
      if (fakeHand.on && fakeHand.zoom > 1 && !fakeHand.zoomed && GetTime() >= fakeHand.from + 0.3) {
        fakeHand.zoomed = true;
        pinch = fakeHand.zoom - 1;
      }
      eng.lookWith(hand, pinch, GetMouseWheelMoveV(), shellZoomKey() != 0);
    }
    if (!typing && IsKeyPressed(KEY_SPACE)) {
      if (eng.waiting()) eng.resume();
      else eng.togglePause();
    }
    // a lecture in parts (scene lines): shift ←/→ the part before / after; ← back a sentence; → finish this one
    bool shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
    if (!typing && shift && (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_RIGHT)) && !eng.partSteps().empty()) {
      int to = eng.currentPart() + (IsKeyPressed(KEY_LEFT) ? -1 : 1);
      if (to <= (int)eng.partSteps().size()) {
        eng.seekPart(to);
        eng.emit("seek " + std::to_string(std::max(1, to)));
      }
    } else if (!typing && IsKeyPressed(KEY_LEFT)) {
      eng.backSentence();
      eng.emit("seek " + std::to_string(eng.currentPart()));
    } else if (!typing && (IsKeyPressed(KEY_RIGHT) || (!live && IsKeyPressed(KEY_ENTER)))) eng.skip();
    if (!live && IsKeyPressed(KEY_R)) eng.reset();
    if (!live && IsKeyPressed(KEY_D)) eng.setShowDictionary(!eng.showDictionary());
    if (!live && IsKeyPressed(KEY_S)) {
      std::string f = "tutor_shot_" + std::to_string(shot++) + ".png";
      TakeScreenshot(f.c_str());
      std::printf("saved %s\n", f.c_str());
    }
    shotClock += dt;
    if (shotAt > 0 && shotClock >= shotAt) { TakeScreenshot(shotFile.c_str()); break; }
    if (look.wanted() && shotClock >= look.at - 6 && !look.pump) { look.pump = true; shellPumpTest(); } // how responsive the page is
    if (look.wanted() && shotClock >= look.at - 2 && !look.ran) {
      look.ran = true;
      if (!look.js.empty()) shellEval(look.js.c_str());
    }
    if (look.wanted() && shotClock >= look.at && !look.taken) {
      look.taken = true;
      MakeDirectory(look.dir.c_str());
      std::ofstream(look.dir + "/js.txt") << shellEvalResult() << "\n";
      std::ofstream(look.dir + "/pump.txt") << shellPumpResult() << "\n";
      std::ofstream(look.dir + "/keys.txt") << shellKeyboard() << "\n"; // who has the keyboard
      std::ofstream(look.dir + "/pointer.txt") << std::lround(pointerSeen.x) << " " << std::lround(pointerSeen.y) << "\n"; // where the stage believes the pointer is
      Image img = LoadImageFromScreen();
      ExportImage(img, (look.dir + "/stage.png").c_str());
      UnloadImage(img);
      char place[128];
      shellPlace(place, sizeof place);
      std::ofstream(look.dir + "/place.txt") << place << "\n";
      shellSnapshot((look.dir + "/web.png").c_str());
    }
    if (look.taken && shellSnapshotDone()) {
      if (look.quit) break;
      look = Look{}; // a look asked of a running app: it carries on
    }

    // hot reload: edit the .dan, the stage restarts
    reloadCheck += dt;
    if (!live && reloadCheck > 0.5f) {
      reloadCheck = 0;
      long t = GetFileModTime(path.c_str());
      if (t != modTime) {
        modTime = t;
        std::printf("reloading %s\n", path.c_str());
        eng.load(path);
      }
    }

    eng.update(dt);
    if (int p = eng.currentPart(); p != partNow) { partNow = p; partT = 0; }
    partT += dt;
    BeginDrawing();
    rm::beginFrame();
    eng.draw();
    if (partNow > 0 && eng.partSteps().size() > 1 && partT < 4 && !rec.active()) { // which part this is, as it starts
      using namespace rm;
      std::string label = "part " + std::to_string(partNow) + " of " + std::to_string(eng.partSteps().size()) + "  ·  shift ← → for the others";
      text(label, {W - 24.f, 20}, 15, fade(col::muted, std::min(1.f, (4 - partT) / 0.8f)), 1, 0);
    }
    if (live) { // the learner's side of the talk, in the caption band
      using namespace rm;
      const float band = H;
      if (typing) { // the prompt bar
        Rectangle bar{170, band + 22, 940, 50};
        roundedBox(bar, 14, 2, col::ui, fade(col::bg, 0.96f));
        std::string shown = typed;
        while (measure(shown, 24).x > bar.width - 60 && !shown.empty()) shown.erase(0, 1);
        text(shown, {bar.x + 20, bar.y + bar.height / 2}, 24, col::fg, 0, 0.5f);
        float cx = bar.x + 22 + measure(shown, 24).x;
        if (std::fmod(uiT, 1.f) < 0.6f) DrawRectangle((int)cx, (int)bar.y + 13, 2, 24, col::fg);
        text("Enter to ask  ·  start with ? to ask about this moment  ·  Esc to cancel", {bar.x + bar.width, bar.y + bar.height + 8}, 14,
             col::muted, 1, 0);
      } else if (uiState == "thinking") { // your question, and a breathing dot while the answer is on its way
        if (!echo.empty()) text("\u201c" + echo + "\u201d", {W / 2.f, band + 28}, 22, fade(col::muted, 0.9f), 0.5f, 0.5f);
        for (int i = 0; i < 3; i++) {
          float p = 0.5f + 0.5f * std::sin(uiT * 5 - i * 0.7f);
          DrawCircleV({W / 2.f - 18 + i * 18.f, band + 64}, 4 + 2 * p, fade(col::ui, 0.35f + 0.65f * p));
        }
      } else if (uiState == "listening" && !app) { // a check question was asked: your turn (the app's page says so, with answers to tap)
        float p = 0.5f + 0.5f * std::sin(uiT * 2.5f);
        textBg("your turn  ·  just start typing", {W / 2.f, band + 86}, 17, fade(col::fg, 0.7f + 0.3f * p),
               fade(col::ui, 0.25f), 0.5f, 0.5f, 10);
      }
    }
    rm::endFrame();
    EndDrawing();
    rec.frame();
    if (!burstPrefix.empty() && burstDone < burstFrames && shotClock >= burstAt) {
      Image img = LoadImageFromScreen();
      ExportImage(img, (burstPrefix + "_" + std::to_string(burstDone++) + ".png").c_str());
      UnloadImage(img);
    }
    if (!captureDir.empty()) { // what the learner sees, and the stage as of now (not the end of the turn)
      Image img = LoadImageFromScreen();
      ExportImage(img, (captureDir + "/frame.png").c_str());
      UnloadImage(img);
      std::ofstream(captureDir + "/stage.txt") << eng.readback(false);
      std::ofstream(captureDir + "/step.txt") << eng.resumeStep() << "\n";
      std::printf("@ev captured %s\n", captureDir.c_str());
      captureDir.clear();
    }

    if (!record.empty()) {
      if (eng.finished()) endTimer += dt;
      if (endTimer > 2.0f) break;
    }
    if (app) { // until the next frame is due, the window is served
      frameDue = std::max(frameDue + frameGap, GetTime() + 0.001);
      shellWait(frameDue - GetTime());
    }
  }
  rec.stop();
  if (app) shellStopServer();
  CloseWindow();

  // give the recording its narration: each clip delayed to the moment it was spoken
  if (!record.empty() && opt.verbose) std::fprintf(stderr, "recording: sound device %s\n", IsAudioDeviceReady() ? "was opened" : "never opened");
  const auto &clips = eng.audioLog();
  if (!record.empty() && !clips.empty()) {
    std::string tmp = record + ".voiced.mp4";
    std::string cmd = "ffmpeg -y -loglevel error -i \"" + record + "\"";
    for (auto &c : clips) cmd += " -i \"" + c.second + "\"";
    cmd += " -filter_complex \"";
    std::string mix;
    for (size_t i = 0; i < clips.size(); i++) {
      int ms = (int)(clips[i].first * 1000);
      cmd += "[" + std::to_string(i + 1) + "]adelay=" + std::to_string(ms) + "|" + std::to_string(ms) + "[a" + std::to_string(i) + "];";
      mix += "[a" + std::to_string(i) + "]";
    }
    cmd += mix + "amix=inputs=" + std::to_string(clips.size()) + ":normalize=0[a]\" -map 0:v -map \"[a]\" -c:v copy -c:a aac \"" + tmp + "\"";
    if (std::system(cmd.c_str()) == 0 && std::rename(tmp.c_str(), record.c_str()) == 0)
      std::printf("added narration to %s\n", record.c_str());
    else
      std::fprintf(stderr, "could not add narration (ffmpeg failed)\n");
  }
  return 0;
}
