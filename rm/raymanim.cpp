#include "raymanim.hpp"
#include "rlgl.h"
#include "../markup/viz/viz.hpp"
#include <algorithm>
#include <fcntl.h>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <unordered_map>
#include <unordered_set>
#include <climits>
#include <cstdlib>
#include <sys/stat.h>
#include <unistd.h>
#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif

namespace rm {

// ================================================================ math
float len(Vector2 a) { return std::sqrt(a.x * a.x + a.y * a.y); }
Vector2 norm(Vector2 a) {
  float l = len(a);
  return l > 1e-6f ? a * (1.f / l) : Vector2{0, 0};
}
Vector2 lerp(Vector2 a, Vector2 b, float t) { return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t}; }
float lerpf(float a, float b, float t) { return a + (b - a) * t; }
Vector2 U(float x, float y) { return {W / 2.f + x * (W / 14.222f), H / 2.f - y * (H / 8.f)}; }
float smoothApproach(float cur, float target, float dt, float speed) {
  return target + (cur - target) * std::exp(-dt * speed);
}
Vector2 smoothApproach(Vector2 cur, Vector2 target, float dt, float speed) {
  return {smoothApproach(cur.x, target.x, dt, speed), smoothApproach(cur.y, target.y, dt, speed)};
}

// ================================================================ colors
// Slate is built in, and set before anything runs: these are constants to the compiler, so no other file's
// start-up can read a colour before it is there.
static constexpr Theme kSlate{};
static Theme gTheme = kSlate;
namespace col {
Color bg = kSlate.bg, fg = kSlate.fg, muted = kSlate.muted, grid = kSlate.grid, band = kSlate.band, well = kSlate.well;
Color accent = kSlate.accent, ui = kSlate.ui, good = kSlate.good, bad = kSlate.bad;
Color blue = kSlate.named[0], orange = kSlate.named[1], green = kSlate.named[2], red = kSlate.named[3], yellow = kSlate.named[4];
Color purple = kSlate.named[5], teal = kSlate.named[6], pink = kSlate.named[7], brown = kSlate.named[8], lime = kSlate.named[9];
} // namespace col

void setTheme(const Theme &t) {
  gTheme = t;
  gTheme.count = std::clamp(t.count, 1, 10);
  col::bg = t.bg; col::fg = t.fg; col::muted = t.muted; col::grid = t.grid; col::band = t.band; col::well = t.well;
  col::accent = t.accent; col::ui = t.ui; col::good = t.good; col::bad = t.bad;
  Color *named[10] = {&col::blue, &col::orange, &col::green, &col::red, &col::yellow,
                      &col::purple, &col::teal, &col::pink, &col::brown, &col::lime};
  for (int i = 0; i < 10; i++) *named[i] = t.named[i];
}
const Theme &theme() { return gTheme; }
Color categorical(int i) { return gTheme.hues[((i % gTheme.count) + gTheme.count) % gTheme.count]; }
int categoricalCount() { return gTheme.count; }

static bool hexColor(const std::string &s, Color &out) {
  if (s.size() != 7 || s[0] != '#' || s.find_first_not_of("0123456789abcdefABCDEF", 1) != std::string::npos) return false;
  unsigned v = (unsigned)std::stoul(s.substr(1), nullptr, 16);
  out = {(unsigned char)(v >> 16), (unsigned char)(v >> 8 & 255), (unsigned char)(v & 255), 255};
  return true;
}
bool readTheme(const std::string &text, bool night, Theme &out, std::string &err) {
  // a look with one version gives that one, whichever was asked for
  bool hasDay = text.find("[day]") != std::string::npos, hasNight = text.find("[night]") != std::string::npos;
  std::string want = hasDay && hasNight ? (night ? "night" : "day") : hasNight ? "night" : "day";
  Theme t;
  struct Key { const char *name; Color *to; bool got; };
  Key keys[] = {{"ground", &t.bg, false}, {"ink", &t.fg, false},   {"soft", &t.muted, false}, {"grid", &t.grid, false},
                {"band", &t.band, false}, {"well", &t.well, false}, {"accent", &t.accent, false}, {"ui", &t.ui, false},
                {"good", &t.good, false}, {"bad", &t.bad, false}};
  bool named[10] = {}, hues = false;
  std::string section;
  std::istringstream in(text);
  std::string line;
  for (int n = 1; std::getline(in, line); n++) {
    std::istringstream words(line);
    std::string key, v;
    if (!(words >> key) || key[0] == '#') continue;
    auto bad = [&](const std::string &why) { err = "line " + std::to_string(n) + ": " + why; return false; };
    if (key == "[day]" || key == "[night]") { section = key.substr(1, key.size() - 2); continue; }
    if (key[0] == '[') return bad("a version is [day] or [night], not " + key);
    if (!section.empty() && section != want) continue;
    if (key == "name") continue; // for people
    if (key == "hues") {
      t.count = 0;
      while (words >> v) {
        if (t.count == 10) return bad("more than ten hues");
        if (!hexColor(v, t.hues[t.count++])) return bad("not a colour: " + v);
      }
      if (!t.count) return bad("hues needs at least one colour");
      hues = true;
      continue;
    }
    Color *to = nullptr;
    for (auto &k : keys) if (key == k.name) { to = k.to; k.got = true; }
    for (int i = 0; i < 10; i++) if (key == kColorNames[i]) { to = &t.named[i]; named[i] = true; }
    if (!to) return bad("unknown key: " + key);
    if (!(words >> v) || !hexColor(v, *to)) return bad(key + " needs a colour like #1F1B16");
  }
  bool tenNames = std::all_of(std::begin(named), std::end(named), [](bool b) { return b; });
  if (!keys[0].got || !keys[1].got || !(hues || tenNames)) { err = "a theme needs ground, ink, and the ten colours by name (or hues)"; return false; }
  if (!hues) { // the ten names, in the one order they are given out in
    t.count = 10;
    for (int i = 0; i < 10; i++) t.hues[i] = t.named[kGiven[i]];
  }
  // what is left out comes from what was given
  auto got = [&](const char *k) { for (auto &x : keys) if (std::string(x.name) == k) return x.got; return false; };
  if (!got("soft")) t.muted = lerpColor(t.fg, t.bg, 0.45f);
  if (!got("grid")) t.grid = lerpColor(t.bg, t.fg, 0.12f);
  if (!got("band")) t.band = t.bg;
  if (!got("well")) t.well = lerpColor(t.bg, t.fg, 0.05f);
  if (!got("accent")) t.accent = t.hues[0];
  if (!got("ui")) t.ui = t.accent;
  // a colour's name the theme does not give means the hue of its own nearest, round the colour circle, to what the
  // name means in Slate (by lightness, a light blue would be nearer a light green than a dark blue)
  auto nearest = [&](Color c) {
    int best = 0;
    float bestD = 1e9f, h = ColorToHSV(c).x;
    for (int i = 0; i < t.count; i++) {
      float d = std::fabs(ColorToHSV(t.hues[i]).x - h);
      d = std::min(d, 360 - d);
      if (d < bestD) { bestD = d; best = i; }
    }
    return t.hues[best];
  };
  for (int i = 0; i < 10; i++) if (!named[i]) t.named[i] = nearest(kSlate.named[i]);
  if (!got("good")) t.good = t.named[2];
  if (!got("bad")) t.bad = t.named[3];
  out = t;
  return true;
}
std::string exePath() {
  char buf[PATH_MAX] = {0}, real[PATH_MAX] = {0};
#ifdef __APPLE__
  uint32_t n = sizeof buf;
  if (_NSGetExecutablePath(buf, &n) != 0) return "";
#else
  if (readlink("/proc/self/exe", buf, sizeof buf - 1) <= 0) return "";
#endif
  return realpath(buf, real) ? real : buf;
}

std::string ownHome() {
  static const std::string home = [] {
    auto holds = [](const std::string &dir) { // the tutor's files are there: a look every build has is
      struct stat st;
      return !dir.empty() && stat((dir + "/themes/folio.theme").c_str(), &st) == 0;
    };
    std::string exe = exePath(), beside = exe.substr(0, exe.rfind('/') == std::string::npos ? 0 : exe.rfind('/'));
    const char *told = std::getenv("TUTOR_HOME");
    // an installed app's files are its own, wherever it is asked from: started in a checkout of the repository, Dan
    // 1.0.1 took that checkout's files for its own and said it was "dev", and the installer refused the update
    for (const std::string &dir : {beside + "/../Resources/home", std::string(told ? told : ""), std::string("."), beside}) {
      char real[PATH_MAX];
      if (holds(dir) && realpath(dir.c_str(), real)) return std::string(real); // absolute: the working folder may change
    }
    return std::string(".");
  }();
  return home;
}

std::string ownFile(const std::string &rel) { return ownHome() + "/" + rel; }

bool loadTheme(const std::string &spec, std::string &err) {
  std::string path = spec;
  bool night = false, said = false;
  for (const char *m : {":day", ":night"})
    if (path.size() > std::strlen(m) && path.compare(path.size() - std::strlen(m), std::string::npos, m) == 0) {
      night = std::string(m) == ":night"; said = true;
      path.resize(path.size() - std::strlen(m));
    }
  if (path == "slate" && (night || !said)) { setTheme(kSlate); return true; } // built in; its day version is a file
  if (path.find('/') == std::string::npos && path.find('.') == std::string::npos) path = ownFile("themes/" + path + ".theme");
  std::ifstream f(path);
  if (!f) { err = "cannot read " + path; return false; }
  std::stringstream ss;
  ss << f.rdbuf();
  Theme t;
  if (!readTheme(ss.str(), said ? night : false, t, err)) { err = path + ": " + err; return false; }
  setTheme(t);
  return true;
}
std::string themeJson() {
  auto hex = [](Color c) { char b[12]; std::snprintf(b, sizeof b, "\"#%02X%02X%02X\"", c.r, c.g, c.b); return std::string(b); };
  const Theme &t = gTheme;
  std::string s = "{\"ground\":" + hex(t.bg) + ",\"ink\":" + hex(t.fg) + ",\"soft\":" + hex(t.muted) + ",\"grid\":" + hex(t.grid) +
                  ",\"band\":" + hex(t.band) + ",\"well\":" + hex(t.well) + ",\"accent\":" + hex(t.accent) + ",\"ui\":" + hex(t.ui) +
                  ",\"good\":" + hex(t.good) + ",\"bad\":" + hex(t.bad) + ",\"named\":{";
  for (int i = 0; i < 10; i++) s += std::string(i ? "," : "") + "\"" + kColorNames[i] + "\":" + hex(t.named[i]);
  s += "},\"hues\":[";
  for (int i = 0; i < t.count; i++) s += (i ? "," : "") + hex(t.hues[i]);
  return s + "]}";
}
// WCAG's relative luminance and contrast
static float luminance(Color c) {
  auto lin = [](unsigned char v) { float x = v / 255.f; return x <= 0.04045f ? x / 12.92f : std::pow((x + 0.055f) / 1.055f, 2.4f); };
  return 0.2126f * lin(c.r) + 0.7152f * lin(c.g) + 0.0722f * lin(c.b);
}
static float contrast(Color a, Color b) {
  float la = luminance(a), lb = luminance(b);
  return (std::max(la, lb) + 0.05f) / (std::min(la, lb) + 0.05f);
}
bool paperGround() { return luminance(col::bg) > 0.4f; }
Color legible(Color c) {
  if (c.r == col::bg.r && c.g == col::bg.g && c.b == col::bg.b) return c;
  for (int k = 0; k < 8 && contrast(c, col::bg) < 4.5f; k++) c = lerpColor(c, {col::fg.r, col::fg.g, col::fg.b, c.a}, 0.15f);
  return c;
}
Color fade(Color c, float a) {
  a = std::clamp(a, 0.f, 1.f);
  return {c.r, c.g, c.b, (unsigned char)(c.a * a)};
}
Color lerpColor(Color a, Color b, float t) {
  t = std::clamp(t, 0.f, 1.f);
  return {(unsigned char)lerpf(a.r, b.r, t), (unsigned char)lerpf(a.g, b.g, t),
          (unsigned char)lerpf(a.b, b.b, t), (unsigned char)lerpf(a.a, b.a, t)};
}
bool colorByName(const std::string &n, Color &out) {
  struct E { const char *n; Color c; };
  const E table[] = {{"blue", col::blue},     {"orange", col::orange}, {"green", col::green}, // (read each time: a theme may change)
                            {"red", col::red},       {"yellow", col::yellow}, {"purple", col::purple},
                            {"teal", col::teal},     {"pink", col::pink},     {"brown", col::brown},
                            {"lime", col::lime},     {"white", col::fg},      {"grey", col::muted},
                            {"gray", col::muted}};
  for (auto &e : table)
    if (n == e.n) { out = e.c; return true; }
  return false;
}

// ================================================================ rate functions
namespace rate {
float linear(float t) { return t; }
float smooth(float t) {
  // manim's smooth: sigmoid-ish, inflection 10
  float s = 1.f / (1.f + std::exp(-10.f * (t - 0.5f)));
  float s0 = 1.f / (1.f + std::exp(5.f)), s1 = 1.f / (1.f + std::exp(-5.f));
  return std::clamp((s - s0) / (s1 - s0), 0.f, 1.f);
}
float rush_into(float t) { return 2 * smooth(t / 2.f); }
float rush_from(float t) { return 2 * smooth(t / 2.f + 0.5f) - 1; }
float slow_into(float t) { return std::sqrt(1 - (1 - t) * (1 - t)); }
float double_smooth(float t) { return t < 0.5f ? 0.5f * smooth(2 * t) : 0.5f * (1 + smooth(2 * t - 1)); }
float there_and_back(float t) { return smooth(t < 0.5f ? 2 * t : 2 * (1 - t)); }
float there_and_back_with_pause(float t) {
  const float a = 1.f / 3;
  if (t < a) return smooth(t / a);
  if (t < 1 - a) return 1;
  return smooth((1 - t) / a);
}
float ease_in_out_cubic(float t) { return t < 0.5f ? 4 * t * t * t : 1 - std::pow(-2 * t + 2, 3.f) / 2; }
float ease_out_back(float t) {
  const float c1 = 1.70158f, c3 = c1 + 1;
  return 1 + c3 * std::pow(t - 1, 3.f) + c1 * std::pow(t - 1, 2.f);
}
float wiggle(float t) { return there_and_back(t) * std::sin(t * 6.2831853f * 2); }
} // namespace rate

RateFunc rateByName(const std::string &n) {
  if (n == "linear") return rate::linear;
  if (n == "rush_into" || n == "in") return rate::rush_into;
  if (n == "rush_from" || n == "out") return rate::rush_from;
  if (n == "slow_into") return rate::slow_into;
  if (n == "double_smooth") return rate::double_smooth;
  if (n == "there_and_back") return rate::there_and_back;
  if (n == "cubic") return rate::ease_in_out_cubic;
  if (n == "back") return rate::ease_out_back;
  if (n == "wiggle") return rate::wiggle;
  return rate::smooth;
}

// ================================================================ text
static Font gFont, gMono;
static bool gFontReady = false, gMonoReady = false;
static void initMono(const std::vector<int> &cps);
static float spacingFor(float size);

// whole Unicode blocks, not a hand-picked list: any text an explanation needs draws (Na⁺, ℝ, ⅓, ⇌, ✓)
static std::vector<int> fontCodepoints() {
  static const std::pair<int, int> blocks[] = {
      {0x20, 0x7E},     {0xA0, 0x17F},    // ASCII, Latin-1, Latin Extended-A
      {0x300, 0x36F},                     // marks set on the letter before them (x̄, x̃, x̂)
      {0x370, 0x3FF},   {0x400, 0x4FF},   // Greek, Cyrillic
      {0x590, 0x5FF},   {0xFB1D, 0xFB4F}, // Hebrew, and its letters with a point built in
      {0x1D00, 0x1DBF},                   // small raised and lowered letters (xᵀ, aᵢ)
      {0x2000, 0x206F}, {0x2070, 0x209F}, // punctuation, super- and subscripts
      {0x20A0, 0x20BF}, {0x2100, 0x218F}, // currency, letterlike symbols, number forms
      {0x2190, 0x21FF}, {0x2200, 0x22FF}, // arrows, mathematical operators
      {0x2460, 0x24FF}, {0x25A0, 0x27BF}, // enclosed numbers; shapes, symbols, dingbats
      {0x2C60, 0x2C7F},                   // the small j under a letter (aᵢⱼ) lives here, apart from the other small letters
      {0x27E8, 0x27EF}};                  // angle brackets
  std::vector<int> cps;
  for (auto [lo, hi] : blocks)
    for (int c = lo; c <= hi; c++) cps.push_back(c);
  return cps;
}
static const char *kMonoFonts[] = {"/System/Library/Fonts/Supplemental/Andale Mono.ttf",
                                   "/System/Library/Fonts/Supplemental/Courier New.ttf",
                                   "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf"};
static std::vector<const char *> fontCandidates(const char *preferred) {
  return {preferred, "Plex.ttf", "font.ttf", "/System/Library/Fonts/Supplemental/Arial Unicode.ttf",
          "/System/Library/Fonts/Supplemental/Arial.ttf", "/System/Library/Fonts/Geneva.ttf", // Geneva: the one plain file with ⱼ
          "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"};
}

// ---- metrics without a window: the same font file's glyph advances, loaded on the CPU, so headless
// runs (--check, layout reports, evals) measure text exactly as the stage will draw it
struct Metrics {
  bool ready = false;
  std::unordered_map<int, float> adv; // advance at 64 px
  float fallback = 35;
};
static Metrics gMetrics, gMonoMetrics;

// One set of glyphs (at 64 px) from several font files: each codepoint from the first file that has it. No
// face covers everything an explanation writes (Arial Unicode has ℝ and ⇌ but no ᵀ; Arial has ᵀ; neither has ⱼ), and what
// none has is drawn as "?". A later file is scaled and shifted so its capital H matches the first one's:
// mixed in one word, the letters keep one size and one line.
static std::vector<GlyphInfo> loadGlyphs(const std::vector<const char *> &files, std::vector<int> want) {
  std::vector<GlyphInfo> out;
  float refH = 0, refTop = 0; // the first face's capital H: height and top
  for (const char *file : files) {
    if (want.empty()) break;
    if (!file || !FileExists(file)) continue;
    int bytes = 0;
    unsigned char *data = LoadFileData(file, &bytes);
    if (!data) continue;
    auto capital = [&](int size, float &h, float &top) {
      int cp = 'H', n = 0;
      GlyphInfo *g = LoadFontData(data, bytes, size, &cp, 1, FONT_DEFAULT, &n);
      bool ok = g && n == 1 && g[0].image.height > 0;
      if (ok) { h = (float)g[0].image.height; top = (float)g[0].offsetY; }
      if (g) UnloadFontData(g, n);
      return ok;
    };
    int size = 64, shift = 0;
    float h = 0, top = 0;
    if (refH <= 0) capital(64, refH, refTop);
    else if (capital(64, h, top)) {
      size = std::max(8, (int)std::lround(64 * refH / h));
      if (capital(size, h, top)) shift = (int)std::lround(refTop - top);
    }
    int count = 0;
    GlyphInfo *g = LoadFontData(data, bytes, size, want.data(), (int)want.size(), FONT_DEFAULT, &count);
    UnloadFileData(data);
    if (!g) continue;
    std::unordered_set<int> got;
    for (int i = 0; i < count; i++) {
      g[i].offsetY += shift;
      // raylib reads an advance of 0 as "not given" and moves on by the picture's width: a bar over a letter would
      // push the next letter away. The smallest advance there is says what the font means.
      if (g[i].advanceX == 0 && takesNoRoom(g[i].value)) g[i].advanceX = 1;
      out.push_back(g[i]); // its image goes with it
      got.insert(g[i].value);
    }
    MemFree(g);
    std::erase_if(want, [&](int c) { return got.count(c) > 0; });
  }
  return out;
}

static bool loadMetrics(const std::vector<const char *> &files, const std::vector<int> &cps, Metrics &m) {
  std::vector<GlyphInfo> g = loadGlyphs(files, cps);
  if (g.empty()) return false;
  for (auto &k : g) {
    m.adv[k.value] = k.advanceX > 0 ? (float)k.advanceX : (float)(k.image.width + k.offsetX);
    UnloadImage(k.image);
  }
  if (m.adv.count('?')) m.fallback = m.adv['?'];
  m.ready = true;
  return true;
}

void initFontMetrics(const char *preferred) {
  auto cps = fontCodepoints();
  loadMetrics(fontCandidates(preferred), cps, gMetrics);
  for (const char *c : kMonoFonts) if (loadMetrics({c}, cps, gMonoMetrics)) break;
}

bool glyphKnown(int codepoint) { return gMetrics.adv.count(codepoint) > 0; }

// MeasureTextEx, from metrics (same rules: widest line, spacing per character of the longest line)
static Vector2 measureWith(const Metrics &m, const std::string &s, float size, float spacing) {
  float w = 0, widest = 0, h = size;
  int chars = 0, mostChars = 0;
  for (size_t i = 0; i < s.size();) {
    int n = 0;
    int cp = GetCodepointNext(s.c_str() + i, &n);
    i += std::max(1, n);
    chars++;
    if (cp == '\n') { widest = std::max(widest, w); w = 0; chars = 0; h += size; continue; }
    auto it = m.adv.find(cp);
    w += it != m.adv.end() ? it->second : m.fallback;
    mostChars = std::max(mostChars, chars);
  }
  widest = std::max(widest, w);
  return {widest * size / 64.f + (float)std::max(0, mostChars - 1) * spacing, h};
}

Vector2 measureMetrics(const std::string &s, float size) {
  return gMetrics.ready ? measureWith(gMetrics, s, size, spacingFor(size)) : Vector2{0, 0};
}

// the glyphs as one font: packed into an atlas the way LoadFontEx packs a single file's
static bool fontFrom(std::vector<GlyphInfo> glyphs, Font &font) {
  if (glyphs.empty()) return false;
  font = Font{};
  font.baseSize = 64;
  font.glyphCount = (int)glyphs.size();
  font.glyphPadding = 4;
  font.glyphs = (GlyphInfo *)MemAlloc((unsigned int)(sizeof(GlyphInfo) * glyphs.size()));
  std::copy(glyphs.begin(), glyphs.end(), font.glyphs);
  Image atlas = GenImageFontAtlas(font.glyphs, &font.recs, font.glyphCount, font.baseSize, font.glyphPadding, 0);
  font.texture = LoadTextureFromImage(atlas);
  for (int i = 0; i < font.glyphCount; i++) { // each glyph's own image in the atlas's format, as raylib keeps it
    UnloadImage(font.glyphs[i].image);
    font.glyphs[i].image = ImageFromImage(atlas, font.recs[i]);
  }
  UnloadImage(atlas);
  return font.texture.id != 0;
}

void initFonts(const char *preferred) {
  std::vector<int> cps = fontCodepoints();
  initMono(cps);
  if (fontFrom(loadGlyphs(fontCandidates(preferred), cps), gFont)) {
    GenTextureMipmaps(&gFont.texture);
    SetTextureFilter(gFont.texture, TEXTURE_FILTER_TRILINEAR);
  } else gFont = GetFontDefault();
  gFontReady = true;
}

// a monospace face for code; falls back to the main font
static void initMono(const std::vector<int> &cps) {
  for (const char *c : kMonoFonts) {
    if (!FileExists(c)) continue;
    gMono = LoadFontEx(c, 64, const_cast<int *>(cps.data()), (int)cps.size());
    if (gMono.texture.id != 0 && gMono.glyphCount > 0) {
      GenTextureMipmaps(&gMono.texture);
      SetTextureFilter(gMono.texture, TEXTURE_FILTER_TRILINEAR);
      gMonoReady = true;
      return;
    }
  }
}
bool fontsReady() { return gFontReady; }

static float spacingFor(float size) { return size / 32.f; }

Vector2 measure(const std::string &s, float size) {
  if (gFontReady) return MeasureTextEx(gFont, s.c_str(), size, spacingFor(size));
  if (gMetrics.ready) return measureWith(gMetrics, s, size, spacingFor(size));
  return {GetCodepointCount(s.c_str()) * size * 0.55f, size};
}

void textInOrder(const std::string &s, Vector2 pos, float size, Color c, float ax, float ay) {
  if (!gFontReady || s.empty() || c.a == 0) return;
  Vector2 m = measure(s, size);
  Vector2 p{std::round(pos.x - m.x * ax), std::round(pos.y - m.y * ay)};
  DrawTextEx(gFont, s.c_str(), p, size, spacingFor(size), legible(c));
}

// A line is measured as it is written and drawn as it is seen: the same letters, so the same room, and no
// layout, score or readback knows which way a word runs. Only a line with Hebrew in it is put in order.
void text(const std::string &s, Vector2 pos, float size, Color c, float ax, float ay) {
  textInOrder(rightToLeft(s) ? seen(s) : s, pos, size, c, ax, ay);
}

Vector2 measureMono(const std::string &s, float size) {
  if (gMonoReady) return MeasureTextEx(gMono, s.c_str(), size, 0);
  if (!gFontReady && gMonoMetrics.ready) return measureWith(gMonoMetrics, s, size, 0);
  return measure(s, size);
}

void textMono(const std::string &s, Vector2 pos, float size, Color c) {
  if (!gMonoReady) { text(s, pos, size, c, 0, 0); return; }
  if (s.empty() || c.a == 0) return;
  DrawTextEx(gMono, (rightToLeft(s) ? seen(s) : s).c_str(), {std::round(pos.x), std::round(pos.y)}, size, 0, legible(c));
}

std::vector<std::string> wrap(const std::string &s, float size, float maxW) {
  std::vector<std::string> lines;
  std::string line, word;
  auto flushWord = [&] {
    if (word.empty()) return;
    std::string tryLine = line.empty() ? word : line + " " + word;
    if (!line.empty() && measure(tryLine, size).x > maxW) { lines.push_back(line); line = word; }
    else line = tryLine;
    word.clear();
  };
  for (char ch : s) {
    if (ch == ' ') flushWord();
    else if (ch == '\n') { flushWord(); lines.push_back(line); line.clear(); }
    else word += ch;
  }
  flushWord();
  if (!line.empty() || lines.empty()) lines.push_back(line);
  return lines;
}

void textBg(const std::string &s, Vector2 pos, float size, Color c, Color bg, float ax, float ay, float pad) {
  Vector2 m = measure(s, size);
  Rectangle r{pos.x - m.x * ax - pad, pos.y - m.y * ay - pad / 2, m.x + 2 * pad, m.y + pad};
  DrawRectangleRounded(r, 0.3f, 6, bg);
  text(s, pos, size, c, ax, ay);
}

std::string fmtNum(double v) {
  char buf[64];
  if (std::fabs(v - std::round(v)) < 1e-6) {
    std::snprintf(buf, sizeof buf, "%.0f", std::round(v) == 0 ? 0.0 : std::round(v));
  } else if (std::fabs(v) < 0.1) {
    std::snprintf(buf, sizeof buf, "%.3g", v);
  } else {
    std::snprintf(buf, sizeof buf, "%.2f", v);
    std::string s = buf;
    while (!s.empty() && s.back() == '0') s.pop_back();
    if (!s.empty() && s.back() == '.') s.pop_back();
    return s;
  }
  return buf;
}

// ================================================================ the frame in a pane
static float gScale = 1;
static Vector2 gAt{0, 0};
void fitFrame(float paneW, float paneH, float frameW, float frameH) {
  gScale = std::min(paneW / frameW, paneH / frameH);
  if (!(gScale > 0)) gScale = 1;
  gAt = {(paneW - frameW * gScale) / 2, (paneH - frameH * gScale) / 2};
}
void beginFrame() {
  if (gScale == 1 && gAt.x == 0 && gAt.y == 0) return;
  rlPushMatrix();
  rlTranslatef(gAt.x, gAt.y, 0);
  rlScalef(gScale, gScale, 1);
}
void endFrame() {
  if (gScale == 1 && gAt.x == 0 && gAt.y == 0) return;
  rlDrawRenderBatchActive();
  rlPopMatrix();
}
// A closer look at part of the frame: what is drawn until endLook is magnified by `z` and moved by `o`, and cut at
// `outer` (the picture's edge). Clips made meanwhile are magnified with it and stay inside that edge.
static bool gLook = false;
static float gLookZ = 1;
static Vector2 gLookO{0, 0};
static Rectangle gLookOuter{0, 0, 0, 0};
static void scissor(Rectangle r) {
  BeginScissorMode((int)(gAt.x + r.x * gScale), (int)(gAt.y + r.y * gScale), (int)(r.width * gScale), (int)(r.height * gScale));
}
void beginLook(float z, Vector2 o, Rectangle outer) {
  rlDrawRenderBatchActive();
  rlPushMatrix();
  rlTranslatef(o.x, o.y, 0);
  rlScalef(z, z, 1);
  gLook = true;
  gLookZ = z;
  gLookO = o;
  gLookOuter = outer;
  scissor(outer);
}
void endLook() {
  rlDrawRenderBatchActive();
  rlPopMatrix();
  gLook = false;
  EndScissorMode();
}
void beginClip(Rectangle r) {
  if (!gLook) { scissor(r); return; }
  float x0 = std::max(gLookO.x + r.x * gLookZ, gLookOuter.x), y0 = std::max(gLookO.y + r.y * gLookZ, gLookOuter.y);
  float x1 = std::min(gLookO.x + (r.x + r.width) * gLookZ, gLookOuter.x + gLookOuter.width);
  float y1 = std::min(gLookO.y + (r.y + r.height) * gLookZ, gLookOuter.y + gLookOuter.height);
  scissor({x0, y0, std::max(0.f, x1 - x0), std::max(0.f, y1 - y0)});
}
void endClip() {
  if (gLook) scissor(gLookOuter); // back to the picture's own edge
  else EndScissorMode();
}
Vector2 inFrame(Vector2 s) { return {(s.x - gAt.x) / gScale, (s.y - gAt.y) / gScale}; }
Vector2 fromFrame(Vector2 p) { return {gAt.x + p.x * gScale, gAt.y + p.y * gScale}; }
float frameScale() { return gScale; }

// ================================================================ primitives
void initGraphics() { rlDisableBackfaceCulling(); }

void tri(Vector2 a, Vector2 b, Vector2 c, Color col) { DrawTriangle(a, b, c, col); }

void stroke(const std::vector<Vector2> &pts, float thick, Color c, bool closed) {
  if (pts.size() < 2 || c.a == 0 || thick <= 0) return;
  if (closed) {
    std::vector<Vector2> p = pts;
    p.push_back(pts[0]);
    if (p.size() > 2) p.push_back(pts[1]); // overlap one segment so the join is mitred
    DrawSplineLinear(p.data(), (int)p.size(), thick, c);
  } else {
    DrawSplineLinear(pts.data(), (int)pts.size(), thick, c);
  }
}

void strokePartial(const std::vector<Vector2> &pts, float frac, float thick, Color c, bool closed) {
  if (frac >= 0.999f) { stroke(pts, thick, c, closed); return; }
  if (frac <= 0 || pts.size() < 2) return;
  std::vector<Vector2> p = pts;
  if (closed) p.push_back(pts[0]);
  float total = 0;
  for (size_t i = 1; i < p.size(); i++) total += len(p[i] - p[i - 1]);
  float want = total * frac, acc = 0;
  std::vector<Vector2> out{p[0]};
  for (size_t i = 1; i < p.size(); i++) {
    float l = len(p[i] - p[i - 1]);
    if (acc + l >= want) {
      out.push_back(lerp(p[i - 1], p[i], l > 0 ? (want - acc) / l : 0));
      break;
    }
    out.push_back(p[i]);
    acc += l;
  }
  stroke(out, thick, c, false);
}

void strip(const std::vector<StripPt> &in) {
  std::vector<StripPt> pts;
  pts.reserve(in.size());
  for (auto &q : in) // drop repeated points (their direction is undefined)
    if (pts.empty() || len(q.p - pts.back().p) > 0.05f) pts.push_back(q);
    else pts.back() = q;
  size_t n = pts.size();
  if (n < 2) return;
  // per-vertex unit normal, mitred: the average of the two segment normals scaled by 1/cos(half angle)
  std::vector<Vector2> nrm(n);
  auto segN = [&](size_t i) { // normal of segment i -> i+1
    Vector2 d = pts[i + 1].p - pts[i].p;
    float l = len(d);
    return l > 0 ? Vector2{-d.y / l, d.x / l} : Vector2{0, 0};
  };
  for (size_t i = 0; i < n; i++) {
    Vector2 a = i > 0 ? segN(i - 1) : segN(0), b = i + 1 < n ? segN(i) : segN(n - 2);
    Vector2 m = a + b;
    float l = len(m);
    if (l < 1e-4f) { nrm[i] = a; continue; } // a full reversal: square it off
    m = m * (1 / l);
    float c = m.x * a.x + m.y * a.y; // cos of half the turn
    nrm[i] = m * (1 / std::max(c, 0.5f)); // miter limit 2
  }
  auto vtx = [](Vector2 p, Color c) { rlColor4ub(c.r, c.g, c.b, c.a); rlVertex2f(p.x, p.y); };
  auto quad = [&](Vector2 a0, Vector2 a1, Color ca0, Color ca1, Vector2 b0, Vector2 b1, Color cb0, Color cb1) {
    // a0-a1 at vertex i, b0-b1 at vertex i+1
    vtx(a0, ca0); vtx(a1, ca1); vtx(b1, cb1);
    vtx(a0, ca0); vtx(b1, cb1); vtx(b0, cb0);
  };
  for (size_t i = 0; i + 1 < n; i++) {
    rlCheckRenderBatchLimit(18); // long trails: flush the batch between segments, never inside one
    rlBegin(RL_TRIANGLES);
    const StripPt &A = pts[i], &B = pts[i + 1];
    float ha = std::max(A.width * 0.5f - 0.5f, 0.f), hb = std::max(B.width * 0.5f - 0.5f, 0.f);
    Color ca = A.c, cb = B.c, ca0 = ca, cb0 = cb;
    ca0.a = 0; cb0.a = 0;
    // thinner than a pixel: keep 1 px and fade instead (Shapes' rule), so it never breaks up
    if (A.width < 1) ca.a = (unsigned char)(ca.a * std::max(A.width, 0.f));
    if (B.width < 1) cb.a = (unsigned char)(cb.a * std::max(B.width, 0.f));
    Vector2 na = nrm[i], nb = nrm[i + 1];
    Vector2 ai = A.p + na * ha, ao = A.p + na * (ha + 1), bi = B.p + nb * hb, bo = B.p + nb * (hb + 1);
    Vector2 aj = A.p - na * ha, aq = A.p - na * (ha + 1), bj = B.p - nb * hb, bq = B.p - nb * (hb + 1);
    quad(aj, ai, ca, ca, bj, bi, cb, cb);     // core
    quad(ai, ao, ca, ca0, bi, bo, cb, cb0);   // feather, one side
    quad(aq, aj, ca0, ca, bq, bj, cb0, cb);   // and the other
    rlEnd();
  }
}

static float signedArea(const std::vector<Vector2> &p) {
  float a = 0;
  for (size_t i = 0, j = p.size() - 1; i < p.size(); j = i++) a += (p[j].x * p[i].y - p[i].x * p[j].y);
  return a / 2;
}
static bool pointInTri(Vector2 p, Vector2 a, Vector2 b, Vector2 c) {
  auto s = [](Vector2 p1, Vector2 p2, Vector2 p3) {
    return (p1.x - p3.x) * (p2.y - p3.y) - (p2.x - p3.x) * (p1.y - p3.y);
  };
  float d1 = s(p, a, b), d2 = s(p, b, c), d3 = s(p, c, a);
  bool neg = (d1 < 0) || (d2 < 0) || (d3 < 0), pos = (d1 > 0) || (d2 > 0) || (d3 > 0);
  return !(neg && pos);
}

void fillPolygon(const std::vector<Vector2> &in, Color c) {
  if (in.size() < 3 || c.a == 0) return;
  std::vector<Vector2> p = in;
  if (signedArea(p) < 0) std::reverse(p.begin(), p.end());
  std::vector<int> idx(p.size());
  for (size_t i = 0; i < p.size(); i++) idx[i] = (int)i;
  int guard = 0;
  while (idx.size() > 3 && guard++ < 10000) {
    bool clipped = false;
    for (size_t i = 0; i < idx.size(); i++) {
      int ia = idx[(i + idx.size() - 1) % idx.size()], ib = idx[i], ic = idx[(i + 1) % idx.size()];
      Vector2 a = p[ia], b = p[ib], cc = p[ic];
      float cross = (b.x - a.x) * (cc.y - a.y) - (b.y - a.y) * (cc.x - a.x);
      if (cross <= 0) continue; // reflex
      bool inside = false;
      for (int j : idx)
        if (j != ia && j != ib && j != ic && pointInTri(p[j], a, b, cc)) { inside = true; break; }
      if (inside) continue;
      tri(a, b, cc, c);
      idx.erase(idx.begin() + i);
      clipped = true;
      break;
    }
    if (!clipped) { // self-intersecting (e.g. mid-morph): fall back to a fan from the centroid
      Vector2 ctr{0, 0};
      for (int j : idx) ctr += p[j];
      ctr = ctr * (1.f / idx.size());
      for (size_t i = 0; i < idx.size(); i++) tri(ctr, p[idx[i]], p[idx[(i + 1) % idx.size()]], c);
      return;
    }
  }
  if (idx.size() == 3) tri(p[idx[0]], p[idx[1]], p[idx[2]], c);
}

void arrow(Vector2 a, Vector2 b, float thick, Color c, float head) {
  Vector2 d = norm(b - a);
  if (len(b - a) < 1) return;
  head = std::min(head, len(b - a) * 0.6f);
  Vector2 base = b - d * head;
  Vector2 n{-d.y, d.x};
  DrawLineEx(a, base + d * 1.f, thick, c);
  tri(b, base + n * (head * 0.5f), base - n * (head * 0.5f), c);
}

Vector2 arcPoint(Vector2 a, Vector2 b, float bulge, float t) {
  Vector2 mid = lerp(a, b, 0.5f);
  Vector2 d = b - a;
  Vector2 n = norm(Vector2{d.y, -d.x});
  Vector2 ctrl = mid + n * bulge;
  float u = 1 - t;
  return a * (u * u) + ctrl * (2 * u * t) + b * (t * t);
}

void arcArrow(Vector2 a, Vector2 b, float bulge, float thick, Color c, float frac, bool head) {
  const int N = 48;
  std::vector<Vector2> pts;
  for (int i = 0; i <= N; i++) pts.push_back(arcPoint(a, b, bulge, (float)i / N));
  pathArrow(pts, thick, c, frac, head);
}

void pathArrow(std::vector<Vector2> pts, float thick, Color c, float frac, bool head) {
  if (pts.size() == 2) { // a straight line: sampled, so it can grow in
    Vector2 a = pts[0], b = pts[1];
    pts.clear();
    for (int i = 0; i <= 24; i++) pts.push_back(lerp(a, b, i / 24.f));
  }
  if (pts.size() < 2) return;
  pts.resize(std::max<size_t>(2, (size_t)((pts.size() - 1) * std::clamp(frac, 0.f, 1.f)) + 1));
  if (head && frac > 0.98f) {
    Vector2 tip = pts.back();
    Vector2 d = norm(tip - pts[pts.size() >= 4 ? pts.size() - 4 : 0]);
    float hl = 14;
    while (pts.size() > 2 && len(pts.back() - tip) < hl * 0.8f) pts.pop_back();
    stroke(pts, thick, c);
    Vector2 base = tip - d * hl, n{-d.y, d.x};
    tri(tip, base + n * 7.f, base - n * 7.f, c);
  } else {
    stroke(pts, thick, c);
  }
}

void dashedPath(const std::vector<Vector2> &pts, float thick, Color c, float frac, float dash, float gap) {
  float total = 0;
  for (size_t i = 1; i < pts.size(); i++) total += len(pts[i] - pts[i - 1]);
  float end = total * std::clamp(frac, 0.f, 1.f), at = 0; // distance along the path
  for (size_t i = 1; i < pts.size() && at < end; i++) {
    Vector2 a = pts[i - 1], b = pts[i];
    float L = len(b - a), s0 = at;
    for (float s = std::ceil(s0 / (dash + gap)) * (dash + gap); s < s0 + L && s < end; s += dash + gap) // dashes starting here
      DrawLineEx(lerp(a, b, (s - s0) / L), lerp(a, b, std::min(1.f, (std::min(s + dash, end) - s0) / L)), thick, c);
    at += L;
  }
}

void dashed(Vector2 a, Vector2 b, float thick, Color c, float dash, float gap) {
  float L = len(b - a);
  Vector2 d = norm(b - a);
  for (float s = 0; s < L; s += dash + gap) DrawLineEx(a + d * s, a + d * std::min(L, s + dash), thick, c);
}

void roundedBox(Rectangle r, float radius, float thick, Color s, Color f) {
  float rn = std::min(1.f, 2 * radius / std::max(1.f, std::min(r.width, r.height)));
  if (f.a) DrawRectangleRounded(r, rn, 10, f);
  if (s.a && thick > 0) DrawRectangleRoundedLinesEx(r, rn, 10, thick, s);
}

Vector2 rectEdgePoint(Rectangle r, Vector2 toward) {
  Vector2 c{r.x + r.width / 2, r.y + r.height / 2};
  Vector2 d = toward - c;
  if (std::fabs(d.x) < 1e-4f && std::fabs(d.y) < 1e-4f) return c;
  float tx = d.x != 0 ? (r.width / 2) / std::fabs(d.x) : 1e9f;
  float ty = d.y != 0 ? (r.height / 2) / std::fabs(d.y) : 1e9f;
  float t = std::min(tx, ty);
  return c + d * t;
}

float niceStep(float range, int target) {
  if (range <= 0) return 1;
  float raw = range / std::max(1, target);
  float mag = std::pow(10.f, std::floor(std::log10(raw)));
  float r = raw / mag;
  float nice = r < 1.5f ? 1 : r < 3 ? 2 : r < 7 ? 5 : 10;
  return nice * mag;
}

void niceRange(float &lo, float &hi, bool includeZero) {
  if (includeZero) { lo = std::min(lo, 0.f); hi = std::max(hi, 0.f); }
  if (hi - lo < 1e-6f) { lo -= 1; hi += 1; }
  float pad = (hi - lo) * 0.08f;
  if (!(includeZero && lo == 0)) lo -= pad;
  if (!(includeZero && hi == 0)) hi += pad;
  float st = niceStep(hi - lo, 8);
  lo = std::floor(lo / st) * st;
  hi = std::ceil(hi / st) * st;
}

// ================================================================ coordinate systems
Vector2 NumberLine::toScreen(float v) const { return lerp(a, b, (v - min) / std::max(1e-6f, max - min)); }
float NumberLine::fromScreen(Vector2 p) const {
  float t = (p.x - a.x) / std::max(1e-6f, b.x - a.x);
  return min + t * (max - min);
}
void NumberLine::draw(Color c, float alpha, bool labels) const {
  Color cc = fade(c, alpha);
  DrawLineEx(a - Vector2{12, 0}, b + Vector2{12, 0}, 2.5f, cc);
  float st = step > 0 ? step : niceStep(max - min, 10);
  float first = std::ceil(min / st - 1e-4f) * st;
  for (float v = first; v <= max + st * 1e-3f; v += st) {
    Vector2 p = toScreen(v);
    DrawLineEx(p - Vector2{0, 7}, p + Vector2{0, 7}, 2, cc);
    if (labels) text(fmtNum(v), p + Vector2{0, 14}, 18, fade(col::muted, alpha), 0.5f, 0);
  }
}

Vector2 Axes::toScreen(float x, float y) const {
  float tx = (x - xmin) / std::max(1e-6f, xmax - xmin);
  float ty = (y - ymin) / std::max(1e-6f, ymax - ymin);
  return {area.x + tx * area.width, area.y + area.height - ty * area.height};
}
Vector2 Axes::toWorld(Vector2 p) const {
  return {xmin + (p.x - area.x) / area.width * (xmax - xmin),
          ymin + (area.y + area.height - p.y) / area.height * (ymax - ymin)};
}
// a tick number with as many decimals as its step needs (zoomed in: 1.002, 1.004 ...)
static std::string tickText(double v, double step) {
  if (std::fabs(v) < step * 1e-6) return "0";
  int dec = std::max(0, (int)std::ceil(-std::log10(step) - 1e-9));
  char buf[64];
  std::snprintf(buf, sizeof buf, "%.*f", dec, v);
  return buf;
}

// Whether the numbers of an axis's finer tick step have room. Ones (1, 2, 3; 10, 20; 0.1, 0.2) are how an axis
// is read, so they are written whenever they fit beside each other; halves and fives between them only with room
// to spare (three quarters of what a step needs to become the coarser one).
static bool finerFits(const viz::TickLevel &finer, double lo, double hi, double px, double minPx, bool across) {
  if (!(hi > lo) || !(px > 0)) return false;
  double sp = finer.step * px / (hi - lo);
  double lead = finer.step / std::pow(10.0, std::floor(std::log10(finer.step) + 1e-9));
  if (std::fabs(lead - 1) > 1e-6) return sp >= minPx * 0.75;
  if (!across) return sp >= 30;
  double k0 = std::ceil(lo / finer.step - 1e-6), k1 = std::floor(hi / finer.step + 1e-6); // the widest stands at an end
  float widest = std::max(measure(tickText(k0 * finer.step, finer.step), 16).x, measure(tickText(k1 * finer.step, finer.step), 16).x);
  return sp >= widest + 14;
}

// The finer step's numbers come in when they have room and go when they have not, in a third of a second: a
// plot at rest never shows a number half there. (They used to fade with the spacing itself, which is right
// only during a zoom: a die's faces drawn 64 px apart stood at a tenth of their ink for the whole lesson, the
// 5 alone readable.) When a zoom moves the steps on, what was the coarser step is the finer one now and stands;
// a new finer step starts out.
void Axes::settle(float dt) {
  auto one = [&](double lo, double hi, double px, double minPx, bool across, float &in, double &was) {
    viz::TickLevel M, m;
    viz::tickLevels(hi - lo, px, minPx, M, m);
    float want = finerFits(m, lo, hi, px, minPx, across) ? 1.f : 0.f;
    if (in < 0 || dt <= 0) in = want;
    else {
      if (std::fabs(m.step - was) > m.step * 1e-6) in = m.step > was ? 1.f : 0.f;
      in += std::clamp(want - in, -dt / 0.3f, dt / 0.3f);
    }
    was = m.step;
  };
  one(xmin, xmax, area.width, 80, true, xNumbers, xFiner);
  one(ymin, ymax, area.height, 60, false, yNumbers, yFiner);
}

// Ticks and grid from the visible range: a major step with room for its numbers, and the next finer step, whose
// lines fade in as the view zooms (steps divide each other, so nothing ever jumps; see viz::tickLevels) and
// whose numbers are in or out (settle).
void Axes::draw(Color c, float alpha, bool labels, bool grid) const {
  Color cc = fade(c, alpha);
  viz::TickLevel MX, mX, MY, mY;
  viz::tickLevels(xmax - xmin, area.width, 80, MX, mX);
  viz::tickLevels(ymax - ymin, area.height, 60, MY, mY);
  float x0 = std::clamp(0.f, xmin, xmax), y0 = std::clamp(0.f, ymin, ymax);
  // numbers: how far in this level's numbers are (the coarser step's always are)
  auto level = [&](const viz::TickLevel &L, const viz::TickLevel *major, bool xAxis, float numbers) {
    float ticks = std::max(L.alpha, numbers); // a number is never without its tick
    if (ticks <= 0.01f) return;
    double lo = xAxis ? xmin : ymin, hi = xAxis ? xmax : ymax;
    long k0 = (long)std::ceil(lo / L.step - 1e-6), k1 = (long)std::floor(hi / L.step + 1e-6);
    if (k1 - k0 > 400) return;
    Color gc = fade(col::grid, alpha * L.alpha), tc = fade(c, alpha * ticks), lc = fade(col::muted, alpha * numbers);
    for (long k = k0; k <= k1; k++) {
      double v = k * L.step;
      if (major && std::fabs(std::remainder(v, major->step)) < major->step * 1e-6) continue; // drawn by the major level
      if (xAxis) {
        Vector2 p = toScreen((float)v, y0);
        if (grid && L.alpha > 0.01f) DrawLineEx(toScreen((float)v, ymin), toScreen((float)v, ymax), 1, gc);
        DrawLineEx(p - Vector2{0, 5}, p + Vector2{0, 5}, 2, tc);
        if (labels && std::fabs(v) > L.step * 1e-6 && numbers > 0.01f) text(tickText(v, L.step), p + Vector2{0, 10}, 16, lc, 0.5f, 0);
      } else {
        Vector2 p = toScreen(x0, (float)v);
        if (grid && L.alpha > 0.01f) DrawLineEx(toScreen(xmin, (float)v), toScreen(xmax, (float)v), 1, gc);
        DrawLineEx(p - Vector2{5, 0}, p + Vector2{5, 0}, 2, tc);
        if (labels && std::fabs(v) > L.step * 1e-6 && numbers > 0.01f) text(tickText(v, L.step), p - Vector2{10, 0}, 16, lc, 1, 0.5f);
      }
    }
  };
  auto in = [&](float settled, const viz::TickLevel &m, double lo, double hi, double px, double minPx, bool across) {
    return settled >= 0 ? settled : finerFits(m, lo, hi, px, minPx, across) ? 1.f : 0.f;
  };
  level(mX, &MX, true, in(xNumbers, mX, xmin, xmax, area.width, 80, true));
  level(MX, nullptr, true, 1);
  level(mY, &MY, false, in(yNumbers, mY, ymin, ymax, area.height, 60, false));
  level(MY, nullptr, false, 1);
  arrow(toScreen(xmin, y0), toScreen(xmax, y0) + Vector2{14, 0}, 2.5f, cc, 12);
  arrow(toScreen(x0, ymin), toScreen(x0, ymax) - Vector2{0, 14}, 2.5f, cc, 12);
}
std::vector<Vector2> Axes::plot(const std::function<double(double)> &f, float x0, float x1, int n) const {
  std::vector<Vector2> pts;
  for (int i = 0; i <= n; i++) {
    double x = x0 + (x1 - x0) * i / n;
    double y = f(x);
    if (!std::isfinite(y)) continue;
    y = std::clamp(y, (double)ymin - (ymax - ymin), (double)ymax + (ymax - ymin));
    pts.push_back(toScreen((float)x, (float)y));
  }
  return pts;
}
void Axes::fillUnder(const std::function<double(double)> &f, float x0, float x1, Color c, int n) const {
  if (x1 < x0) std::swap(x0, x1);
  float yb = std::clamp(0.f, ymin, ymax);
  for (int i = 0; i < n; i++) {
    float xa = x0 + (x1 - x0) * i / n, xb = x0 + (x1 - x0) * (i + 1) / n;
    float ya = std::clamp((float)f(xa), ymin, ymax), yb2 = std::clamp((float)f(xb), ymin, ymax);
    if (!std::isfinite(ya) || !std::isfinite(yb2)) continue;
    Vector2 p1 = toScreen(xa, yb), p2 = toScreen(xb, yb), p3 = toScreen(xb, yb2), p4 = toScreen(xa, ya);
    tri(p1, p2, p3, c);
    tri(p1, p3, p4, c);
  }
}

// ================================================================ mobjects
void Mobject::draw() {
  if (opacity <= 0) return;
  for (auto &p : paths) {
    if (closed && fillOpacity > 0 && p.size() >= 3) fillPolygon(p, fade(fillColor, fillOpacity * opacity));
    strokePartial(p, drawFrac, strokeWidth, fade(strokeColor, opacity), closed);
  }
  for (auto &s : submobjects) s->draw();
}
MobPtr Mobject::copy() const {
  auto m = std::make_shared<Mobject>(*this);
  m->submobjects.clear();
  for (auto &s : submobjects) m->submobjects.push_back(s->copy());
  m->updaters.clear();
  return m;
}
void Mobject::update(float dt) {
  for (auto &u : updaters) u(*this, dt);
  for (auto &s : submobjects) s->update(dt);
}
void Mobject::family(const std::function<void(Mobject &)> &fn) {
  fn(*this);
  for (auto &s : submobjects) s->family(fn);
}
void Mobject::allPaths(std::vector<std::vector<Vector2>> &out) const {
  for (auto &p : paths) out.push_back(p);
  for (auto &s : submobjects) s->allPaths(out);
}
Rectangle Mobject::bounds() const {
  float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
  std::vector<std::vector<Vector2>> all;
  allPaths(all);
  for (auto &p : all)
    for (auto &q : p) { x0 = std::min(x0, q.x); y0 = std::min(y0, q.y); x1 = std::max(x1, q.x); y1 = std::max(y1, q.y); }
  if (auto t = dynamic_cast<const Text *>(this)) {
    Vector2 m = measure(t->str, t->size);
    return {t->pos.x - m.x / 2, t->pos.y - m.y / 2, m.x, m.y};
  }
  if (x0 > x1) return {0, 0, 0, 0};
  return {x0, y0, x1 - x0, y1 - y0};
}
Vector2 Mobject::center() const {
  Rectangle b = bounds();
  return {b.x + b.width / 2, b.y + b.height / 2};
}
Mobject &Mobject::shift(Vector2 d) {
  family([&](Mobject &m) {
    for (auto &p : m.paths) for (auto &q : p) q += d;
    if (auto t = dynamic_cast<Text *>(&m)) t->pos += d;
  });
  return *this;
}
Mobject &Mobject::moveTo(Vector2 p) { return shift(p - center()); }
Mobject &Mobject::scale(float s, Vector2 about) {
  family([&](Mobject &m) {
    for (auto &p : m.paths) for (auto &q : p) q = about + (q - about) * s;
    if (auto t = dynamic_cast<Text *>(&m)) { t->pos = about + (t->pos - about) * s; t->size *= s; }
  });
  return *this;
}
Mobject &Mobject::rotate(float a, Vector2 about) {
  float c = std::cos(a), s = std::sin(a);
  family([&](Mobject &m) {
    for (auto &p : m.paths)
      for (auto &q : p) {
        Vector2 d = q - about;
        q = about + Vector2{d.x * c - d.y * s, d.x * s + d.y * c};
      }
  });
  return *this;
}
Mobject &Mobject::setColor(Color c) {
  family([&](Mobject &m) { m.strokeColor = c; if (m.fillOpacity > 0) m.fillColor = c; });
  return *this;
}
Mobject &Mobject::setFill(Color c, float op) { fillColor = c; fillOpacity = op; return *this; }
Mobject &Mobject::setStroke(Color c, float w) { strokeColor = c; strokeWidth = w; return *this; }
Mobject &Mobject::nextTo(const Mobject &o, Vector2 dir, float buff) {
  Rectangle a = o.bounds(), b = bounds();
  Vector2 oc{a.x + a.width / 2, a.y + a.height / 2};
  Vector2 target = oc + Vector2{dir.x * (a.width / 2 + b.width / 2 + buff), dir.y * (a.height / 2 + b.height / 2 + buff)};
  if (dir.x == 0) target.x = oc.x;
  if (dir.y == 0) target.y = oc.y;
  return moveTo(target);
}

static std::vector<Vector2> ellipsePts(Vector2 c, float rx, float ry, int n) {
  std::vector<Vector2> p;
  for (int i = 0; i < n; i++) {
    float a = -1.5707963f + 6.2831853f * i / n;
    p.push_back({c.x + rx * std::cos(a), c.y + ry * std::sin(a)});
  }
  return p;
}
MobPtr Circle(Vector2 c, float r, Color cc) {
  auto m = std::make_shared<Mobject>();
  m->paths.push_back(ellipsePts(c, r, r, 96));
  m->strokeColor = cc;
  return m;
}
MobPtr Dot(Vector2 c, float r, Color cc) {
  auto m = Circle(c, r, cc);
  m->setFill(cc, 1);
  m->strokeWidth = 0;
  return m;
}
MobPtr Rect(Rectangle r, Color cc) {
  auto m = std::make_shared<Mobject>();
  m->paths.push_back({{r.x, r.y}, {r.x + r.width, r.y}, {r.x + r.width, r.y + r.height}, {r.x, r.y + r.height}});
  m->strokeColor = cc;
  return m;
}
MobPtr Square(Vector2 c, float s, Color cc) { return Rect({c.x - s / 2, c.y - s / 2, s, s}, cc); }
MobPtr RegularPolygon(Vector2 c, float r, int n, Color cc) {
  auto m = std::make_shared<Mobject>();
  m->paths.push_back(ellipsePts(c, r, r, n));
  m->strokeColor = cc;
  return m;
}
MobPtr Line(Vector2 a, Vector2 b, Color cc) {
  auto m = std::make_shared<Mobject>();
  m->paths.push_back({a, b});
  m->closed = false;
  m->strokeColor = cc;
  return m;
}
MobPtr ArrowMob(Vector2 a, Vector2 b, Color cc) {
  auto shaft = Line(a, b - norm(b - a) * 12.f, cc);
  Vector2 d = norm(b - a), n{-d.y, d.x}, base = b - d * 16.f;
  auto head = std::make_shared<Mobject>();
  head->paths.push_back({b, base + n * 8.f, base - n * 8.f});
  head->strokeColor = cc;
  head->strokeWidth = 1;
  head->setFill(cc, 1);
  shaft->add(head);
  return shaft;
}
MobPtr FunctionGraph(const Axes &ax, std::function<double(double)> f, float x0, float x1, Color cc) {
  auto m = std::make_shared<Mobject>();
  m->paths.push_back(ax.plot(f, x0, x1));
  m->closed = false;
  m->strokeColor = cc;
  return m;
}
MobPtr VGroup(std::vector<MobPtr> items) {
  auto g = std::make_shared<Mobject>();
  g->submobjects = std::move(items);
  return g;
}
void arrange(Mobject &g, Vector2 dir, float buff) {
  if (g.submobjects.empty()) return;
  Vector2 c = g.center();
  Vector2 cursor = g.submobjects[0]->center();
  for (size_t i = 1; i < g.submobjects.size(); i++) g.submobjects[i]->nextTo(*g.submobjects[i - 1], dir, buff);
  (void)cursor;
  g.moveTo(c);
}

Text::Text(std::string s, Vector2 p, float sz, Color c) : str(std::move(s)), size(sz), pos(p) {
  strokeColor = c;
  closed = false;
}
void Text::draw() {
  if (opacity <= 0) return;
  std::string shown = str;
  if (revealed < 1) {
    int n = GetCodepointCount(str.c_str());
    int keep = (int)std::round(n * std::clamp(revealed, 0.f, 1.f));
    const char *s = str.c_str();
    int bytes = 0;
    for (int i = 0; i < keep; i++) { int sz; GetCodepointNext(s + bytes, &sz); bytes += sz; }
    shown = str.substr(0, bytes);
    Vector2 full = measure(str, size);
    text(shown, {pos.x - full.x / 2, pos.y}, size, fade(strokeColor, opacity), 0, 0.5f);
  } else {
    text(shown, pos, size, fade(strokeColor, opacity), 0.5f, 0.5f);
  }
  for (auto &s2 : submobjects) s2->draw();
}
MobPtr Text::copy() const { return std::make_shared<Text>(*this); }
std::shared_ptr<Text> TextMob(const std::string &s, Vector2 p, float size, Color c) {
  return std::make_shared<Text>(s, p, size, c);
}

// ================================================================ animations
namespace {

struct FnAnim : Animation {
  std::function<void()> onBegin;
  std::function<void(float)> fn;
  std::vector<MobPtr> intro, rem;
  void begin() override { if (onBegin) onBegin(); }
  void interpolate(float a) override { fn(a); }
  std::vector<MobPtr> introduces() override { return intro; }
  std::vector<MobPtr> removes() override { return rem; }
};
std::shared_ptr<FnAnim> mk(float rt) {
  auto a = std::make_shared<FnAnim>();
  a->runTime = rt;
  return a;
}

std::vector<Vector2> resample(const std::vector<Vector2> &p, int n, bool closed) {
  std::vector<Vector2> src = p;
  if (src.empty()) src.push_back({W / 2.f, H / 2.f});
  if (closed && src.size() > 1) src.push_back(src[0]);
  std::vector<float> cum{0};
  for (size_t i = 1; i < src.size(); i++) cum.push_back(cum.back() + len(src[i] - src[i - 1]));
  float total = cum.back();
  std::vector<Vector2> out;
  for (int i = 0; i < n; i++) {
    float want = total * i / std::max(1, closed ? n : n - 1);
    size_t j = 1;
    while (j < cum.size() && cum[j] < want) j++;
    if (j >= src.size()) { out.push_back(src.back()); continue; }
    float seg = cum[j] - cum[j - 1];
    out.push_back(lerp(src[j - 1], src[j], seg > 0 ? (want - cum[j - 1]) / seg : 0));
  }
  return out;
}

struct TransformAnim : Animation {
  MobPtr from, to;
  bool replace = false;
  std::vector<std::vector<Vector2>> a, b;
  Color sa, sb, fa, fb;
  float swa, swb, foa, fob, opa, opb;
  bool textMode = false;
  void begin() override {
    textMode = dynamic_cast<Text *>(from.get()) || dynamic_cast<Text *>(to.get());
    if (textMode) return;
    std::vector<std::vector<Vector2>> pa, pb;
    from->allPaths(pa);
    to->allPaths(pb);
    size_t n = std::max(pa.size(), pb.size());
    auto pad = [&](std::vector<std::vector<Vector2>> &v, const Mobject &m) {
      Vector2 c = m.center();
      while (v.size() < n) v.push_back(v.empty() ? std::vector<Vector2>{c} : std::vector<Vector2>{v.back().empty() ? c : v.back()[0]});
    };
    pad(pa, *from);
    pad(pb, *to);
    a.clear(); b.clear();
    for (size_t i = 0; i < n; i++) {
      int pts = (int)std::max<size_t>({pa[i].size(), pb[i].size(), 2}) * 2;
      pts = std::min(pts, 400);
      a.push_back(resample(pa[i], pts, from->closed));
      b.push_back(resample(pb[i], pts, to->closed));
    }
    sa = from->strokeColor; sb = to->strokeColor;
    fa = from->fillColor; fb = to->fillColor;
    swa = from->strokeWidth; swb = to->strokeWidth;
    foa = from->fillOpacity; fob = to->fillOpacity;
    opa = from->opacity; opb = to->opacity;
    from->submobjects.clear();
  }
  void interpolate(float t) override {
    if (textMode) {
      auto ft = dynamic_cast<Text *>(from.get());
      auto tt = dynamic_cast<Text *>(to.get());
      if (ft && tt) {
        // cross-fade: from fades as to's text takes over at the same place
        if (t < 0.5f) { ft->opacity = 1 - t * 2; }
        else { ft->str = tt->str; ft->opacity = (t - 0.5f) * 2; }
        ft->pos = lerp(ft->pos, tt->pos, t);
        ft->size = lerpf(ft->size, tt->size, t);
        ft->strokeColor = lerpColor(ft->strokeColor, tt->strokeColor, t);
      } else {
        from->opacity = 1 - t;
      }
      return;
    }
    from->paths.resize(a.size());
    for (size_t i = 0; i < a.size(); i++) {
      from->paths[i].resize(a[i].size());
      for (size_t j = 0; j < a[i].size(); j++) from->paths[i][j] = lerp(a[i][j], b[i][j], t);
    }
    from->strokeColor = lerpColor(sa, sb, t);
    from->fillColor = lerpColor(fa, fb, t);
    from->strokeWidth = lerpf(swa, swb, t);
    from->fillOpacity = lerpf(foa, fob, t);
    from->opacity = lerpf(opa, opb, t);
    from->closed = t < 0.5f ? from->closed : to->closed;
  }
  void finish() override {
    interpolate(1);
    if (!textMode) {
      std::vector<std::vector<Vector2>> pb;
      to->allPaths(pb);
      from->paths = pb;
      from->closed = to->closed;
    }
  }
  std::vector<MobPtr> introduces() override { return replace ? std::vector<MobPtr>{from} : std::vector<MobPtr>{from}; }
  std::vector<MobPtr> removes() override { return replace ? std::vector<MobPtr>{from} : std::vector<MobPtr>{}; }
};

struct GroupAnim : Animation {
  std::vector<AnimPtr> kids;
  std::vector<float> starts;
  std::vector<bool> begun, done;
  void begin() override { begun.assign(kids.size(), false); done.assign(kids.size(), false); }
  void interpolate(float alpha) override {
    float T = alpha * runTime;
    for (size_t i = 0; i < kids.size(); i++) {
      if (T < starts[i] && alpha < 1) continue;
      if (!begun[i]) { kids[i]->begin(); begun[i] = true; }
      if (done[i]) continue;
      float local = kids[i]->runTime > 0 ? (T - starts[i]) / kids[i]->runTime : 1;
      if (local >= 1 || alpha >= 1) { kids[i]->finish(); done[i] = true; }
      else kids[i]->interpolate(kids[i]->rateFunc(std::clamp(local, 0.f, 1.f)));
    }
  }
  void finish() override { interpolate(1); }
  std::vector<MobPtr> introduces() override {
    std::vector<MobPtr> v;
    for (auto &k : kids) for (auto &m : k->introduces()) v.push_back(m);
    return v;
  }
  std::vector<MobPtr> removes() override {
    std::vector<MobPtr> v;
    for (auto &k : kids) for (auto &m : k->removes()) v.push_back(m);
    return v;
  }
};

} // namespace

AnimPtr Create(MobPtr m, float rt) {
  auto a = mk(rt);
  auto fills = std::make_shared<std::vector<float>>();
  a->onBegin = [m, fills] {
    fills->clear();
    m->family([&](Mobject &x) { fills->push_back(x.fillOpacity); x.drawFrac = 0; x.opacity = 1; });
  };
  a->fn = [m, fills](float t) {
    size_t i = 0;
    m->family([&](Mobject &x) {
      x.drawFrac = std::clamp(t * 1.4f, 0.f, 1.f);
      float f = i < fills->size() ? (*fills)[i] : 0;
      x.fillOpacity = f * std::clamp((t - 0.5f) * 2, 0.f, 1.f);
      if (auto tx = dynamic_cast<Text *>(&x)) tx->revealed = t;
      i++;
    });
  };
  a->intro = {m};
  return a;
}
AnimPtr Uncreate(MobPtr m, float rt) {
  auto a = mk(rt);
  a->fn = [m](float t) { m->family([&](Mobject &x) { x.drawFrac = 1 - t; if (auto tx = dynamic_cast<Text *>(&x)) tx->revealed = 1 - t; }); };
  a->rem = {m};
  return a;
}
AnimPtr FadeIn(MobPtr m, float rt, Vector2 sh) {
  auto a = mk(rt);
  auto last = std::make_shared<float>(0);
  a->onBegin = [m, sh, last] { m->shift(sh * -1.f); *last = 0; m->family([](Mobject &x) { x.opacity = 0; }); };
  a->fn = [m, sh, last](float t) {
    m->shift(sh * (t - *last));
    *last = t;
    m->family([&](Mobject &x) { x.opacity = t; });
  };
  a->intro = {m};
  return a;
}
AnimPtr FadeOut(MobPtr m, float rt, Vector2 sh) {
  auto a = mk(rt);
  auto last = std::make_shared<float>(0);
  a->onBegin = [last] { *last = 0; };
  a->fn = [m, sh, last](float t) {
    m->shift(sh * (t - *last));
    *last = t;
    m->family([&](Mobject &x) { x.opacity = 1 - t; });
  };
  a->rem = {m};
  return a;
}
AnimPtr Transform(MobPtr from, MobPtr to, float rt) {
  auto a = std::make_shared<TransformAnim>();
  a->from = from; a->to = to; a->runTime = rt;
  return a;
}
AnimPtr ReplacementTransform(MobPtr from, MobPtr to, float rt) {
  // morph `from`, then swap in `to` so later code can keep using `to`
  auto t = std::make_shared<TransformAnim>();
  t->from = from; t->to = to; t->runTime = rt; t->replace = true;
  auto swap = mk(0);
  swap->fn = [](float) {};
  swap->intro = {to};
  return Succession({t, swap});
}
AnimPtr MoveTo(MobPtr m, Vector2 p, float rt) {
  auto a = mk(rt);
  auto start = std::make_shared<Vector2>();
  a->onBegin = [m, start] { *start = m->center(); };
  a->fn = [m, p, start](float t) { m->moveTo(lerp(*start, p, t)); };
  return a;
}
AnimPtr Shift(MobPtr m, Vector2 d, float rt) {
  auto a = mk(rt);
  auto last = std::make_shared<float>(0);
  a->onBegin = [last] { *last = 0; };
  a->fn = [m, d, last](float t) { m->shift(d * (t - *last)); *last = t; };
  return a;
}
AnimPtr ScaleBy(MobPtr m, float s, float rt) {
  auto a = mk(rt);
  auto cur = std::make_shared<float>(1);
  a->onBegin = [cur] { *cur = 1; };
  a->fn = [m, s, cur](float t) {
    float want = lerpf(1, s, t);
    m->scale(want / *cur);
    *cur = want;
  };
  return a;
}
AnimPtr Rotate(MobPtr m, float r, float rt) {
  auto a = mk(rt);
  auto last = std::make_shared<float>(0);
  a->onBegin = [last] { *last = 0; };
  a->fn = [m, r, last](float t) { m->rotate(r * (t - *last)); *last = t; };
  return a;
}
AnimPtr Indicate(MobPtr m, Color c, float rt) {
  auto a = mk(rt);
  auto orig = std::make_shared<Color>();
  auto cur = std::make_shared<float>(1);
  a->onBegin = [m, orig, cur] { *orig = m->strokeColor; *cur = 1; };
  a->fn = [m, c, orig, cur](float t) {
    float k = rate::there_and_back(t);
    float want = 1 + 0.2f * k;
    m->scale(want / *cur);
    *cur = want;
    m->setColor(lerpColor(*orig, c, k));
  };
  a->rateFunc = rate::linear;
  return a;
}
AnimPtr Write(std::shared_ptr<Text> t, float rt) {
  auto a = mk(rt);
  a->onBegin = [t] { t->revealed = 0; };
  a->fn = [t](float k) { t->revealed = k; };
  a->intro = {t};
  a->rateFunc = rate::linear;
  return a;
}
AnimPtr ChangeValue(TrackerPtr tr, float to, float rt) {
  auto a = mk(rt);
  auto from = std::make_shared<float>();
  a->onBegin = [tr, from] { *from = tr->value; };
  a->fn = [tr, to, from](float t) { tr->value = lerpf(*from, to, t); };
  return a;
}
AnimPtr Wait(float rt) {
  auto a = mk(rt);
  a->fn = [](float) {};
  return a;
}
AnimPtr Group(std::vector<AnimPtr> anims, float lag) {
  auto g = std::make_shared<GroupAnim>();
  g->rateFunc = rate::linear;
  float t = 0, end = 0;
  for (auto &k : anims) {
    g->starts.push_back(t);
    end = std::max(end, t + k->runTime);
    t += k->runTime * lag;
  }
  g->kids = std::move(anims);
  g->runTime = end;
  return g;
}
AnimPtr Succession(std::vector<AnimPtr> anims) { return Group(std::move(anims), 1.f); }

// ================================================================ recorder
bool Recorder::start(const char *path, int fps) {
  path_ = path ? path : "";
  fps_ = fps;
  return !path_.empty();
}
void Recorder::frame() {
  if (path_.empty()) return;
  Image img = LoadImageFromScreen();
  if (!pipe_) {
    w_ = img.width; h_ = img.height;
    char cmd[1024];
    std::snprintf(cmd, sizeof cmd,
                  "ffmpeg -y -loglevel error -f rawvideo -pixel_format rgba -video_size %dx%d -framerate %d -i - "
                  "-vf \"scale=trunc(iw/2)*2:trunc(ih/2)*2\" -c:v libx264 -pix_fmt yuv420p -crf 18 \"%s\"",
                  w_, h_, fps_, path_.c_str());
    pipe_ = popen(cmd, "w");
    if (!pipe_) { path_.clear(); UnloadImage(img); return; }
    // ours alone: a helper started later (the formula typesetter, on a lesson's first formula) would inherit the
    // pipe's writing end, ffmpeg would never see it close, and stop() would wait for ffmpeg forever
    fcntl(fileno(pipe_), F_SETFD, FD_CLOEXEC);
  }
  if (img.width == w_ && img.height == h_) fwrite(img.data, 4, (size_t)w_ * h_, pipe_);
  UnloadImage(img);
}
void Recorder::stop() {
  if (pipe_) { pclose(pipe_); pipe_ = nullptr; std::printf("recorded %s\n", path_.c_str()); }
  path_.clear();
}

// ================================================================ scene
Scene::Scene(SceneConfig cfg) : cfg_(cfg) {}
Scene::~Scene() = default;

void Scene::render() {
  SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_HIGHDPI);
  InitWindow(W, H, cfg_.title);
  SetTargetFPS(cfg_.fps);
  initGraphics();
  initFonts();
  if (cfg_.recordPath) rec_.start(cfg_.recordPath, cfg_.fps);
  try {
    construct();
    wait(0.5f);
  } catch (WindowClosed &) {
  }
  rec_.stop();
  CloseWindow();
}

void Scene::add(MobPtr m) {
  if (std::find(mobjects.begin(), mobjects.end(), m) == mobjects.end()) mobjects.push_back(m);
}
void Scene::remove(MobPtr m) { mobjects.erase(std::remove(mobjects.begin(), mobjects.end(), m), mobjects.end()); }
void Scene::clear() { mobjects.clear(); }

void Scene::frame(float dt) {
  if (WindowShouldClose()) throw WindowClosed{};
  time_ += dt;
  for (auto &m : mobjects) m->update(dt);
  std::stable_sort(mobjects.begin(), mobjects.end(), [](const MobPtr &a, const MobPtr &b) { return a->zIndex < b->zIndex; });
  BeginDrawing();
  ClearBackground(cfg_.background);
  for (auto &m : mobjects) m->draw();
  drawOverlay();
  EndDrawing();
  rec_.frame();
}

void Scene::play(std::vector<AnimPtr> anims) {
  float rt = 0;
  for (auto &a : anims) {
    a->begin();
    for (auto &m : a->introduces()) add(m);
    rt = std::max(rt, a->runTime);
  }
  float t = 0;
  const float fixed = 1.f / cfg_.fps;
  while (t < rt) {
    float dt = rec_.active() || cfg_.recordPath ? fixed : std::min(GetFrameTime(), 0.05f);
    if (dt <= 0) dt = fixed;
    t += dt;
    for (auto &a : anims) {
      float local = a->runTime > 0 ? std::clamp(t / a->runTime, 0.f, 1.f) : 1;
      a->interpolate(a->rateFunc(local));
    }
    frame(dt);
  }
  for (auto &a : anims) {
    a->finish();
    for (auto &m : a->removes()) remove(m);
  }
}

void Scene::wait(float s) {
  float t = 0;
  const float fixed = 1.f / cfg_.fps;
  do {
    float dt = cfg_.recordPath ? fixed : std::min(GetFrameTime(), 0.05f);
    if (dt <= 0) dt = fixed;
    t += dt;
    frame(dt);
  } while (t < s);
}

} // namespace rm
