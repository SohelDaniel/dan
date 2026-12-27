// Unit tests for the engine, headless (font metrics only, no window): identity, colour, views, layout,
// annotations, the learner's sliders. Each case is a bug that once shipped, or a rule the dictionary makes.
//   make test
#include <chrono>
#include "doctest/doctest.h"
#include "../markup/calc.hpp"
#include "../markup/engine.hpp"
#include "../markup/trace.hpp"
#include "../rm/raymanim.hpp"
#include <sstream>
#include <thread>

using namespace mk;

static void initFonts() {
  static bool fonts = (SetTraceLogLevel(LOG_ERROR), rm::initFontMetrics(nullptr), true);
  (void)fonts;
}

// a scene played to its end, instantly
static Engine &played(Engine &e, const std::string &text) {
  initFonts();
  REQUIRE(e.loadText(text));
  e.runToEnd();
  for (int i = 0; i < 5; i++) e.update(1.f / 60);
  return e;
}

static EngineOptions instant() {
  EngineOptions o;
  o.instant = true;
  o.voice = false;
  o.quiet = true;
  return o;
}

static const place::Ink *body(const place::Picture &p, const std::string &id) {
  for (auto &i : p.ink) if (i.kind == place::Ink::Body && i.id == id) return &i;
  return nullptr;
}

static const place::Ink *anyInk(const place::Picture &p, const std::string &id) {
  for (auto &i : p.ink) if (i.id == id) return &i;
  return nullptr;
}

static bool sameColor(Color a, Color b) { return a.r == b.r && a.g == b.g && a.b == b.b; }

TEST_CASE("re-marking updates the props it names and keeps the rest") {
  Engine e(instant());
  played(e, "mark k param value=1 range=[0,3] label=\"stretch\" set=learner\nmark k value=2.5\n");
  std::string rb = e.readback(false);
  CHECK(rb.find("value=2.5") != std::string::npos);
  CHECK(rb.find("range=[0, 3]") != std::string::npos);
  CHECK(rb.find("set=learner") != std::string::npos);
}

TEST_CASE("colour slots go to categories only: re-marking a label never uses one up") {
  Engine e(instant());
  std::string s = "schema graph\nmark a box c0 label=\"a\"\n";
  for (int i = 0; i < 12; i++) s += "mark a label=\"a" + std::to_string(i) + "\"\n"; // used to take a slot each
  for (int c = 1; c < 10; c++) s += "mark m" + std::to_string(c) + " box c" + std::to_string(c) + " label=\"m\"\n";
  s += "mark same box c0 label=\"same\"\n";
  played(e, s);
  std::vector<std::string> ids = {"a"};
  for (int c = 1; c < 10; c++) ids.push_back("m" + std::to_string(c));
  for (size_t i = 0; i < ids.size(); i++) // ten categories, ten colours
    for (size_t j = i + 1; j < ids.size(); j++)
      CHECK_MESSAGE(!sameColor(e.colorFor(ids[i]), e.colorFor(ids[j])), ids[i] << " and " << ids[j] << " share a colour");
  CHECK(sameColor(e.colorFor("a"), e.colorFor("same"))); // one category keeps one colour
}

TEST_CASE("a chain of links reads left to right, on one line") {
  Engine e(instant());
  played(e, "schema graph\nmark a box label=\"a\"\nmark b box label=\"b\"\nmark c box label=\"c\"\nlink ab arrow a -> b\nlink bc arrow b -> c\n");
  place::Picture p = e.picture();
  auto *a = body(p, "a"), *b = body(p, "b"), *c = body(p, "c");
  REQUIRE((a && b && c));
  CHECK(a->box.x + a->box.w < b->box.x);
  CHECK(b->box.x + b->box.w < c->box.x);
  CHECK(std::abs(a->box.y - c->box.y) < 1);
}

TEST_CASE("an unnamed schema followed by named ones is the view 'main': its things stay apart from the others") {
  Engine e(instant());
  played(e, "schema plane x=[-3,3] y=[-3,3]\nmark sun circle x=0 y=0 r=1\nschema net graph\nmark net box label=\"network\"\n");
  place::Picture p = e.picture();
  auto *net = body(p, "net"), *sun = anyInk(p, "sun"); // a shape on a plane is ink as its outline
  REQUIRE((net && sun));
  bool apart = net->box.x + net->box.w <= sun->box.x || sun->box.x + sun->box.w <= net->box.x ||
               net->box.y + net->box.h <= sun->box.y || sun->box.y + sun->box.h <= net->box.y;
  CHECK(apart);
}

// Two views, and things that come on a word in each (a pile of rolls beside their running average). The word is
// said before the lines after the sentence run, so until 2026-12-08 every cued thing was made in the view selected
// before the sentence: the dots of one view lay among the other's points, with no place there.
// the view whose line a thing is read back under
static std::string under(const std::string &rb, const std::string &thing) {
  size_t at = rb.find("mark " + thing + " "), view = at == std::string::npos ? at : rb.rfind("\nschema ", at);
  return view == std::string::npos ? std::string() : rb.substr(view + 8, rb.find_first_of(" \n", view + 8) - view - 8);
}

TEST_CASE("a line that waits for a word is made in the view it is written under, whichever is selected when the word comes") {
  const std::string scene = "schema rolls numberline prop=face range=[0.5,6.5] bin=1\n"
                            "schema run axes x=[0,10] y=[1,6]\n"
                            "mark a dot avg x=1 y=3 label=\"\"\n"
                            "Say: \"Now roll |more|two more.\"\n"
                            "schema rolls\n@more mark s0 dot roll face=5 label=\"\"\n"
                            "schema run\n@more mark q0 dot avg x=2 y=4 label=\"\"\n";
  Engine whole(instant());
  std::string rb = played(whole, scene).readback();
  CHECK(under(rb, "s0") == "rolls");
  CHECK(under(rb, "q0") == "run");
  CHECK(under(rb, "a") == "run");
  Engine pieces(instant()); // and the same when the script arrives a line at a time
  initFonts();
  REQUIRE(pieces.loadText(""));
  for (size_t at = 0, end; (end = scene.find('\n', at)) != std::string::npos; at = end + 1) REQUIRE(pieces.appendText(scene.substr(at, end - at + 1)));
  pieces.runToEnd();
  for (int i = 0; i < 5; i++) pieces.update(1.f / 60);
  CHECK(pieces.readback() == rb);
  // written before any named view, a cued thing belongs to the unnamed schema's view once that has become "main"
  Engine first(instant());
  rb = played(first, "schema plane x=[-3,3] y=[-3,3]\nSay: \"A |p|point, then a network.\"\n@p mark p dot x=1 y=1\nschema net graph\nmark n box label=\"n\"\n").readback();
  CHECK(under(rb, "p") == "main");
  CHECK(under(rb, "n") == "net");
}

TEST_CASE("annotations on neighbouring things don't land on each other") {
  Engine e(instant());
  played(e, "mark t table rows=[[H,4,4],[O,2,2]] cols=[atom,left,right]\nmark k1 check of=t[0] label=\"balanced\"\nmark k2 check of=t[1] label=\"O matches\"\n");
  place::Picture p = e.picture();
  std::vector<const place::Ink *> marks;
  for (auto &i : p.ink) if ((i.id == "k1" || i.id == "k2") && i.kind != place::Ink::Zone) marks.push_back(&i);
  REQUIRE(marks.size() >= 2);
  for (auto *x : marks)
    for (auto *y : marks)
      if (x->id < y->id) {
        bool apart = x->box.x + x->box.w <= y->box.x || y->box.x + y->box.w <= x->box.x ||
                     x->box.y + x->box.h <= y->box.y || y->box.y + y->box.h <= x->box.y;
        CHECK_MESSAGE(apart, x->what << " overlaps " << y->what);
      }
}

TEST_CASE("the learner's slider sets the param it belongs to, and a morph in flight gives way") {
  Engine e(instant());
  played(e, "mark k param value=1 range=[0,2] label=\"k\" set=learner\n");
  // press left of the track and sweep right: the drag starts on the track and ends at the top of the range
  for (float x = 0; x < 1280; x += 4) e.pointer({x, 700}, true);
  e.pointer({1279, 700}, false);
  CHECK(e.readback(false).find("value=2") != std::string::npos);
}

static const char *kRefs = "mark a bar value=3 label=\"a\"\nmark b bar value=4 label=\"b\"\n"
                           "Say: \"A is {a} and b is {b}, so together {a + b}.\"\n"
                           "Say: \"Now a |grow|grows to {a}.\"\n@grow morph a.value 3 -> 10 1s\n"
                           "Say: \"Half of it is {a / 2}.\"\n";

TEST_CASE("{expr} in a Say speaks the value on stage when the word is reached, a morph at its end value") {
  Engine e(instant());
  played(e, kRefs);
  auto said = e.spokenLines();
  REQUIRE(said.size() == 3);
  CHECK(said[0] == "A is 3 and b is 4, so together 7.");
  CHECK(said[1] == "Now a grows to 10.");
  CHECK(said[2] == "Half of it is 5.");
}

TEST_CASE("live, the shadow reads the values before the beat plays, streamed or whole, as the instant run does") {
  EngineOptions o; // a live engine without a window or a voice
  o.quiet = true;
  std::string text = kRefs;
  size_t cut = text.find("Say: \"Now");
  Engine whole(o), streamed(o);
  REQUIRE(whole.loadText(text));
  REQUIRE(streamed.loadText(text.substr(0, cut)));
  REQUIRE(streamed.appendText(text.substr(cut)));
  std::vector<std::string> want = {"A is 3 and b is 4, so together 7.", "Now a grows to 10.", "Half of it is 5."};
  CHECK(whole.spokenLines() == want);
  CHECK(streamed.spokenLines() == want);
}

TEST_CASE("{expr} changes only what is said: the scene and its readback are the same as with typed numbers") {
  Engine a(instant()), b(instant());
  played(a, kRefs);
  std::string typed = kRefs;
  for (auto [from, to] : std::vector<std::pair<std::string, std::string>>{{"{a + b}", "7"}, {"{a / 2}", "5"}, {"{a}", "3"}, {"{b}", "4"}})
    for (size_t p; (p = typed.find(from)) != std::string::npos;) typed.replace(p, from.size(), to);
  played(b, typed);
  CHECK(a.readback(false) == b.readback(false));
}

TEST_CASE("{a[k]} speaks an array cell's item, {M[r][c]} a grid's, as written") {
  Engine e(instant());
  played(e, "mark a array items=[2,5,cat,12]\nmark M array cols=2 items=[1,2,3,4]\nSay: \"Slot {a[2]} holds {a[3]}; row one ends in {M[1][1]}.\"\n");
  auto said = e.spokenLines();
  REQUIRE(said.size() == 1);
  CHECK(said[0] == "Slot cat holds 12; row one ends in 4.");
}

TEST_CASE("live, an array cell is read off the stage too (binary search: the middle is {a[4]})") {
  EngineOptions o;
  o.quiet = true;
  Engine e(o);
  REQUIRE(e.loadText("mark a array items=[2,5,8,12,16,23]\nmark mid label text=\"mid\" at=a[0]\n"
                     "Say: \"Check the |m|middle: {a[4]}.\"\n@m mark mid at=a[4]\nSay: \"{a[4]} is too small.\"\n"));
  std::vector<std::string> want = {"Check the middle: 16.", "16 is too small."};
  CHECK(e.spokenLines() == want);
}

TEST_CASE("after the learner drags a slider, {k} says the value they set") {
  EngineOptions o; // live: the shadow reads {k}, so it has to hear about the drag
  o.quiet = true;
  Engine e(o);
  played(e, "mark k param value=1 range=[0,2] label=\"k\" set=learner\n");
  for (float x = 0; x < 1280; x += 4) e.pointer({x, 700}, true);
  e.pointer({1279, 700}, false);
  REQUIRE(e.appendText("Say: \"Now k is {k}.\"\n"));
  CHECK(e.spokenLines() == std::vector<std::string>{"Now k is 2."});
}

static bool hasLint(Engine &e, const std::string &part) {
  for (auto &l : e.lintMessages()) if (l.find(part) != std::string::npos) return true;
  return false;
}

TEST_CASE("binding: a symbol said as a name must be on stage (f over an unlabelled heat map), contractions and C++ aren't symbols") {
  const char *field = "schema plane x=[-1,3] y=[-1,3]\nmark H heat fn={x^2 + y^2}%s\n"
                      "Say: \"Picture f as a height. That's it, and it doesn't move.\"\nSay: \"In C++ it is one line.\"\nSay: \"Done.\"\n";
  char bare[512], named[512];
  std::snprintf(bare, sizeof bare, field, "");
  std::snprintf(named, sizeof named, field, " label=\"f(x, y) = x² + y²\"");
  Engine a(instant()), b(instant());
  played(a, bare);
  played(b, named);
  CHECK(hasLint(a, "says \"f\" as a name"));
  CHECK(!hasLint(b, "as a name"));
  CHECK(!hasLint(a, "says \"s\"")); // that's
  CHECK(!hasLint(a, "says \"t\"")); // doesn't
  CHECK(!hasLint(a, "says \"c\"")); // C++
}

TEST_CASE("numbers said aloud are read whole, with the words they span") {
  auto read = [](const std::string &s) {
    std::vector<std::string> toks;
    std::vector<size_t> owner;
    std::vector<std::string> words;
    std::istringstream in(s);
    for (std::string w; in >> w;) words.push_back(w);
    Engine::sayTokens(words, toks, owner);
    std::vector<double> out;
    for (auto &n : Engine::readNumbers(toks)) out.push_back(n.v);
    return out;
  };
  CHECK(read("seven hundred eighty-four") == std::vector<double>{784});
  CHECK(read("ninety-nine thousand nine hundred people") == std::vector<double>{99900});
  CHECK(read("zero point one four and two point five") == std::vector<double>{0.14, 2.5});
  CHECK(read("one hundred and five, seven and a half") == std::vector<double>{105, 7.5});
  CHECK(read("one of them is four times bigger") == std::vector<double>{}); // "one" alone, a ratio
  CHECK(read("forty percent") == std::vector<double>{40});
}

TEST_CASE("pointing ahead: a number said aloud pulses the one cell that shows it; live, the shadow puts the pointer on the word") {
  EngineOptions o;
  o.quiet = true;
  Engine e(o);
  REQUIRE(e.loadText("mark a array items=[2,5,8,12,16,23] label=\"sorted, looking for 23\"\n"
                     "Say: \"We want twenty-three, and the middle is sixteen.\"\nSay: \"Both are here.\"\n"));
  CHECK(e.pointingReport().find("2 pointed ahead") != std::string::npos);
}

TEST_CASE("stagger: the cells of a span pulse one after another, and it changes nothing in the scene") {
  EngineOptions o; // live: staggering is timing, so it needs a clock
  o.quiet = true;
  Engine e(o);
  REQUIRE(e.loadText("mark a array items=[3,1,4]\nindicate a[0:2] stagger=0.5s\n"));
  e.update(0.1f);
  CHECK(e.pulsing("a") == "a[0]");
  e.update(0.5f); // 0.6 s: the second cell has started
  CHECK(e.pulsing("a") == "a[1]");
  e.update(0.5f); // 1.1 s: the third
  CHECK(e.pulsing("a") == "a[2]");
  Engine plain(instant()), staggered(instant());
  played(plain, "mark a array items=[3,1,4]\nmark t box label=\"total\"\nsend a[0:2] -> t\n");
  played(staggered, "mark a array items=[3,1,4]\nmark t box label=\"total\"\nsend a[0:2] -> t stagger=0.3s\n");
  CHECK(plain.readback(false) == staggered.readback(false));
}

TEST_CASE("a curve that leaves its plot is named where it leaves, not in the corner at the end of its range") {
  Engine e(instant());
  played(e, "schema axes x=[0,6] y=[0,40]\nmark g path fn={exp(x)} label=\"e^x\"\n");
  place::Picture p = e.picture();
  const place::Ink *name = nullptr;
  for (auto &i : p.ink) if (i.kind == place::Ink::Label && i.id == "g") name = &i;
  REQUIRE(name);
  float cx = name->box.x + name->box.w / 2;
  CHECK(cx < 900); // e^x leaves the top of the plot near x = 3.7 (screen x ~ 770); the range ends at x = 6 (~1180)
}

TEST_CASE("stagger: a span sent onto a span as long goes cell by cell, each copy landing on its own cell") {
  EngineOptions o;
  o.quiet = true;
  Engine e(o);
  played(e, "mark a array items=[3,1]\nmark b array items=[0,0]\n");
  REQUIRE(e.appendText("send a[0:1] -> b[0:1] stagger=0.5s 0.4s\n"));
  auto run = [&](float secs) { for (int i = 0; i < (int)(secs * 60); i++) e.update(1.f / 60); };
  run(0.6f); // the first copy landed at 0.4 s: its cell pulses
  CHECK(e.pulsing("b") == "b[0]");
  run(0.5f); // the second left at 0.5 s and landed at 0.9 s
  CHECK(e.pulsing("b") == "b[1]");
}

TEST_CASE("voice context: a Say asked for ahead of its beat gets the same earlier sentences its beat will ask with") {
  EngineOptions o; // live, no voice: only the bookkeeping
  o.quiet = true;
  Engine e(o);
  REQUIRE(e.loadText(""));
  using V = std::vector<std::string>;
  // the server's order: each Say is sent ahead (#!voice) as soon as it is written, before the beat before it
  CHECK(e.prefetchVoice("Say: \"A first.\"") == V{});
  CHECK(e.prefetchVoice("Say: \"B second.\"") == V{"A first."});
  REQUIRE(e.appendText("Say: \"A first.\"\n"));
  V c = e.prefetchVoice("Say: \"C third.\"");
  CHECK(c == V{"A first.", "B second."});
  REQUIRE(e.appendText("Say: \"B second.\"\n"));
  REQUIRE(e.appendText("Say: \"C third.\"\n"));
  CHECK(e.saysBefore(1, 2) == V{"A first."});
  CHECK(e.saysBefore(2, 2) == c); // what C's beat asks with: the request made ahead is the one it plays
}

TEST_CASE("a row of cells seated on= another's cells sits over them, aligned, clear of their name, on the stage") {
  Engine e(instant());
  played(e, "mark x array items=[1,2,3,4,5] label=\"input\"\nmark k array items=[1,1,1] label=\"kernel\" on=x[1:3]\n");
  place::Picture p = e.picture();
  const place::Ink *x = body(p, "x"), *k = body(p, "k");
  REQUIRE(x);
  REQUIRE(k);
  float cell = x->box.w / 5;
  CHECK(k->box.x == doctest::Approx(x->box.x + cell).epsilon(0.02)); // over cells 1..3
  CHECK(k->box.y + k->box.h <= x->box.y);  // above: its index row clear of x's name (each body includes both)
  CHECK(k->box.y >= 0);                                               // not pushed off the top
}

TEST_CASE("the voice never reads code aloud: a word property is spoken, a formula or nothing is left out") {
  Engine e(instant());
  played(e, "mark s box label=\"switch\" state=on\nmark f tex tex=\"y = 2x\"\nSay: \"It is {s.state}, see {f.tex} and {nope.v}.\"\n");
  CHECK(e.spokenLines() == std::vector<std::string>{"It is on, see  and ."});
  bool told = false;
  for (auto &l : e.lintMessages()) if (l.find("{f.tex} is a formula") != std::string::npos) told = true;
  CHECK(told);
}

// the follow-up answer that overlapped (pause and ask, 2026-10-22): a code box, two formulas and a graph, then a
// plane view beside the graph. Overlap needs a relation; nothing here relates the band to the plane
static const char *kBandOverPlot = R"scene(schema graph
mark src code text="a;\nb;\nc;\nd;\ne;\nf;\ng;\nh;" line=4 label=layer::backward
mark x1 box input label="x₁ = 2"
mark x2 box input label="x₂ = 1"
mark x3 box input label="x₃ = 3"
mark u1 box unit label="unit 1"
mark u2 box unit label="unit 2"
link a arrow x1 -> u1
link b arrow x2 -> u1
link c arrow x3 -> u2
mark bx brace of=[x1, x2, x3] label="from the layer before"
mark eq tex tex="dz = da \odot \text{drelu}([1.5,\ 0.7]) = [0.5,\ -0.25]" size=28
mark mm tex tex="\begin{pmatrix}1 & 0.5 & 1.5\\ \textcolor{bot}{-0.5} & \textcolor{bot}{-0.25} & \textcolor{bot}{-0.75}\end{pmatrix}" size=26
mark nope cross of=mm
hide nope
mark rb enclose of=mm[bot] label="dz₂ · x = −0.25 · (2, 1, 3)"
schema geo plane x=[-1.2,3] y=[-2.2,1.6] grid=false label="unit 1's weights"
mark xv vector input x=0 y=0 dx=2 dy=1 label="x = (2, 1)"
)scene";

TEST_CASE("a band too tall for the room above a plot shrinks the stage, it never spills onto the plot") {
  Engine e(instant());
  played(e, kBandOverPlot);
  place::Picture p = e.picture();
  const place::Ink *plot = nullptr;
  for (auto &i : p.ink) if (i.kind == place::Ink::Frame && i.what == "the plot 'geo'") plot = &i;
  REQUIRE(plot); // the checker sees the plot
  for (const char *id : {"src", "eq", "mm"}) {
    const place::Ink *b = body(p, id);
    REQUIRE(b);
    CHECK_MESSAGE(b->box.y + b->box.h <= plot->box.y, id << " reaches into the plot");
  }
}

TEST_CASE("a hidden note leaves no ghost: a faint cross would still say wrong; the readback keeps it") {
  Engine e(instant());
  played(e, kBandOverPlot);
  CHECK(anyInk(e.picture(), "nope") == nullptr);
  std::string rb = e.readback(false);
  CHECK(rb.find("mark nope cross of=mm opacity=0.12") != std::string::npos);
}

TEST_CASE("a named enclose of a formula's row is named off the formula, never on another row") {
  Engine e(instant()); // a code box right above: the corners above the top row are taken
  played(e, R"scene(mark src code text="matrix da = blame;\nmatrix dz = da;\ndw = dz * x.transpose();" line=3
mark mm tex tex="\begin{pmatrix}\textcolor{top}{1} & \textcolor{top}{0.5}\\ \textcolor{bot}{-0.5} & \textcolor{bot}{-0.25}\end{pmatrix}" size=26
mark ra enclose of=mm[top] label="dz₁ · x = 0.5 · (2, 1)"
mark rb enclose of=mm[bot] label="dz₂ · x = −0.25 · (2, 1)"
mark eq tex tex="dw = dz\, x^T" size=28
)scene");
  place::Picture p = e.picture();
  const place::Ink *mm = body(p, "mm"), *top = nullptr, *bot = nullptr;
  for (auto &i : p.ink) {
    if (i.kind == place::Ink::Label && i.id == "ra") top = &i;
    if (i.kind == place::Ink::Label && i.id == "rb") bot = &i;
  }
  REQUIRE((mm && top && bot));
  CHECK(top->box.y + top->box.h <= mm->box.y + 1); // the upper row's name: above the formula
  CHECK(bot->box.y >= mm->box.y + mm->box.h - 1);  // the lower row's name: below it
}

TEST_CASE("a named brace beside a column of inputs gets room beside the graph: on the screen, off the links") {
  Engine e(instant());
  played(e, kBandOverPlot);
  std::vector<std::string> msgs;
  e.layoutCheck(&msgs);
  for (auto &m : msgs) CHECK_MESSAGE(m.find("brace 'bx'") == std::string::npos, m);
}

// ---------------------------------------------------------------- space (3D)

TEST_CASE("space: a point is where the projection puts it, and it moves when the camera turns") {
  Engine e(instant());
  played(e, "schema space x=[-2,2] y=[-2,2] z=[-2,2]\nmark p dot x=1 y=1 z=1 label=\"p\"\nmark q dot x=-1 y=-1 z=-1\n");
  place::Picture before = e.picture();
  const place::Ink *p = body(before, "p"), *q = body(before, "q");
  REQUIRE((p && q));
  CHECK(p->box.y < q->box.y);                      // higher in space, higher on screen
  float px = p->box.x;
  played(e, "schema space x=[-2,2] y=[-2,2] z=[-2,2]\nmark p dot x=1 y=1 z=1 label=\"p\"\nmark q dot x=-1 y=-1 z=-1\ncamera orbit=90\n");
  CHECK(body(e.picture(), "p")->box.x != doctest::Approx(px)); // turned: it moved on screen
}

TEST_CASE("space: points lined up in this view are not 'equal'; only a meeting in 3D says so") {
  Engine e(instant());
  // from the front, (0, -1, 0) and (0, 1, 0) are one behind the other
  played(e, "schema space x=[-2,2] y=[-2,2] z=[-2,2]\nmark a dot x=0 y=-1 z=0\nmark b dot x=0 y=1 z=0\ncamera view=front\n"
            "mark c dot x=1 y=1 z=1\nmark d dot x=1 y=1 z=1\n");
  std::string rb = e.readback(true);
  CHECK(rb.find("# overlapping: a b") == std::string::npos);
  CHECK(rb.find("# overlapping: c d") != std::string::npos);
}

TEST_CASE("space: the camera lines that turned it come back in the readback, in order, and spin stays last") {
  Engine e(instant());
  played(e, "schema space\nmark p dot x=1 y=1 z=1\ncamera view=top\ncamera spin\ncamera orbit=45\n");
  std::string rb = e.readback(false);
  size_t top = rb.find("camera view=top"), orbit = rb.find("camera orbit=45"), spin = rb.find("camera spin");
  REQUIRE(top != std::string::npos);
  REQUIRE(orbit != std::string::npos);
  REQUIRE(spin != std::string::npos);
  CHECK(top < orbit);
  CHECK(orbit < spin);
}

TEST_CASE("space: every name in a scene of every kind is clear of the others, of the lines and of the numbers") {
  Engine e(instant());
  played(e, R"scene(schema space x=[-3,3] y=[-3,3] z=[-2,3]
mark B sphere x=1.5 y=-1.5 z=1 r=0.8 label="sphere"
mark P plane normal=[0,0,1] d=2.2 label="z = 2.2"
mark h path xt={2*cos(t)} yt={2*sin(t)} zt={t/5} range=[0,12] label="helix"
mark a vector dx=2 dy=0 dz=0 label="a"
mark b vector dx=0 dy=2 dz=0 label="b"
mark c vector dx=0 dy=0 dz=2 label="a × b"
mark F polygon pts=[0,0,0, 2,0,0, 2,2,0, 0,2,0] label="area 4"
mark q dot x=-2 y=2 z=1.5 drop=true label="q"
camera spin
)scene");
  std::vector<std::string> msgs;
  e.layoutCheck(&msgs);
  for (auto &m : msgs) CHECK_MESSAGE(m.find("overlaps") == std::string::npos, m);
}

// the rest after a formula step: the second sentence starts this long after the first ended and its formula settled
static float restBetween(const std::string &text) {
  EngineOptions o; // live timing: the rest is time
  o.quiet = true;
  o.voice = false;
  Engine e(o);
  REQUIRE(e.loadText(text));
  for (int i = 0; i < 60 * 60 && !e.finished(); i++) e.update(1.f / 60);
  float end1 = -1, settled = -1, start2 = -1;
  int says = 0;
  for (auto &ev : e.timeline) {
    float t = std::stof(ev);
    std::string kind = ev.substr(ev.find(' ') + 1, 3);
    if (kind == "say" && ++says == 2) start2 = t;
    else if (kind == "end" && says == 1) end1 = t;
    else if (kind == "tex" && says == 1) settled = t;
  }
  REQUIRE(start2 >= 0);
  return start2 - std::max(end1, settled);
}

TEST_CASE("a sentence that changed a formula rests a second before the next one; no change, no rest; a wait counts") {
  const std::string f = "mark f tex tex=\"a+b\"\n";
  CHECK(restBetween(f + "Say: \"One.\"\nmorph f.tex -> \"a+b=c\" 1.2s\nSay: \"Two.\"\n") >= 0.95f);            // a step after the sentence
  CHECK(restBetween(f + "Say: \"One |go|two.\"\n@go morph f.tex -> \"a+b=c\" 1.2s\nSay: \"Two.\"\n") >= 0.95f); // a step on a word
  CHECK(restBetween(f + "Say: \"One.\"\nSay: \"Two.\"\n") < 0.1f);                                                // nothing changed
  float w = restBetween(f + "Say: \"One.\"\nmorph f.tex -> \"a+b=c\" 1.2s\nwait 2s\nSay: \"Two.\"\n");           // Claude's own beat
  CHECK(w >= 1.95f);
  CHECK(w < 2.3f);
}

TEST_CASE("a formula part pointed at with indicate f[part] is a named part: no tex lint, as with an annotation") {
  Engine e(instant());
  played(e, "mark f tex tex=\"\\textcolor{sq}{(x+3)^2} = 7\"\nSay: \"One thing |sq|squared.\"\n@sq indicate f[sq]\n");
  bool texLint = false;
  for (auto &w : e.lintMessages()) if (w.find("textcolor{sq}") != std::string::npos) texLint = true;
  CHECK(!texLint);
  Engine bare(instant());
  played(bare, "mark f tex tex=\"\\textcolor{sq}{(x+3)^2} = 7\"\nSay: \"One thing squared.\"\n");
  bool bareLint = false;
  for (auto &w : bare.lintMessages()) if (w.find("textcolor{sq}") != std::string::npos) bareLint = true;
  CHECK(bareLint);
}

// ---- axiom 2, Structure: scales fixed by the prescan, also for values the script computes, also live

// a live engine without a window or a voice (sentences on estimated timing), stepped at 60 fps
static EngineOptions live() {
  EngineOptions o;
  o.quiet = true;
  return o;
}
static void run(Engine &e, float seconds) { for (int i = 0; i < (int)std::lround(seconds * 60); i++) e.update(1.f / 60); }
static void runOut(Engine &e) {
  for (int g = 0; g < 60 * 300 && !e.finished(); g++) e.update(1.f / 60);
  run(e, 1); // and settle
}
static Rectangle inkBox(Engine &e, const std::string &id) {
  place::Picture p = e.picture();
  const place::Ink *b = body(p, id);
  REQUIRE(b);
  return {b->box.x, b->box.y, b->box.w, b->box.h};
}
static bool offScreen(Engine &e) {
  std::vector<std::string> msgs;
  e.layoutCheck(&msgs);
  for (auto &m : msgs) if (m.find("off the screen") != std::string::npos) return true;
  return false;
}

static const char *kExprBar = "title \"A bar driven by an expression\"\nmark clock param value=0\n"
                              "mark a bar score value=3 label=\"a\"\nmark b bar score value={clock*clock} label=\"b\"\n"
                              "Say: \"a is three, b starts at zero.\"\nSay: \"Now b |go|grows to thirty-six.\"\n"
                              "@go morph clock.value 0 -> 6 4s ease=linear\nSay: \"And a never moved.\"\n";

TEST_CASE("structure: a bar whose value is an expression is in the prescan too, so the shared scale never moves") {
  initFonts();
  Engine e(live());
  REQUIRE(e.loadText(kExprBar));
  run(e, 2); // a has entered, b is still zero
  float before = inkBox(e, "a").height;
  runOut(e); // b grew to 36
  float after = inkBox(e, "a").height;
  CHECK(after > 10);
  CHECK(std::fabs(before - after) < 1); // a's three never changed, nor did its bar
  for (auto &l : e.lintMessages()) CHECK(l.rfind("structure:", 0) != 0); // a whole script: nothing moved
}

TEST_CASE("structure: a dot driven by a param keeps to its inferred axes; the same for a point in a space") {
  initFonts();
  Engine e(live());
  REQUIRE(e.loadText("title \"A dot driven by a param, no ranges\"\nmark k param value=2\nmark p dot x=1 y=1 label=\"p\"\n"
                     "mark q dot x={k} y=3 label=\"q\"\nSay: \"p and q.\"\nSay: \"q |go|slides to twelve.\"\n"
                     "@go morph k.value 2 -> 12 2s\nSay: \"Where did it go?\"\n"));
  runOut(e);
  CHECK(!offScreen(e));
  Engine s(live());
  REQUIRE(s.loadText("title \"A point leaves the box\"\nschema space\nmark k param value=1\nmark p dot x={k} y=0 z=0 label=\"p\"\n"
                     "Say: \"p |go|moves to ten.\"\n@go morph k.value 1 -> 10 2s\nSay: \"Gone.\"\n"));
  runOut(s);
  CHECK(!offScreen(s));
  int spaceLints = 0;
  for (auto &l : s.lintMessages()) if (l.rfind("space:", 0) == 0) spaceLints++;
  CHECK(spaceLints == 0); // the box was sized for the whole path
}

TEST_CASE("structure, live: a later beat's bigger value joins the scales at the next sentence start, eased, with one lint") {
  initFonts();
  Engine e(live());
  REQUIRE(e.loadText("title \"Streamed dots with a magnitude\"\nmark a dot size v=4 label=\"a\"\nmark b dot size v=9 label=\"b\"\n"
                     "Say: \"a is four and b is nine.\"\n"));
  runOut(e);
  float r0 = inkBox(e, "a").width / 2;
  REQUIRE(e.appendText("mark c dot size v=100 label=\"c\"\nSay: \"And c is a hundred.\"\n"));
  e.update(1.f / 60); // c enters and its sentence starts: the scale begins to move now
  float r1 = inkBox(e, "a").width / 2;
  runOut(e);
  float r2 = inkBox(e, "a").width / 2;
  CHECK(r2 < r0 * 0.5f);                         // the scale did move: a is smaller next to a hundred
  CHECK(std::fabs(r1 - r0) < 0.25f * (r0 - r2)); // but not in one frame
  int structure = 0;
  for (auto &l : e.lintMessages()) if (l.rfind("structure:", 0) == 0) { structure++; CHECK(l.find("'v'") != std::string::npos); }
  CHECK(structure == 1);
}

TEST_CASE("structure, live: a morph-only beat that pushes a thing past the inferred axes widens them; it never leaves the plot") {
  initFonts();
  Engine e(live());
  REQUIRE(e.loadText("title \"Streamed dots on inferred axes\"\nmark p dot x=1 y=1 label=\"p\"\nmark q dot x=2 y=3 label=\"q\"\n"
                     "Say: \"p and q sit near the origin.\"\n"));
  runOut(e);
  REQUIRE(e.appendText("Say: \"q |go|slides to twelve.\"\n@go morph q.x 2 -> 12 1s\n"));
  runOut(e);
  CHECK(!offScreen(e));
}

// ---------------------------------------------------------------- riders: a thing on= a curve, a line or a surface

// the centre of a thing's body (a dot) as the checker sees it
static Vector2 bodyCentre(Engine &e, const std::string &id) {
  place::Picture p = e.picture();
  const place::Ink *b = body(p, id);
  REQUIRE(b);
  return {b->box.x + b->box.w / 2, b->box.y + b->box.h / 2};
}
static bool samePlace(Vector2 a, Vector2 b) { return std::fabs(a.x - b.x) < 1 && std::fabs(a.y - b.y) < 1; }
static bool hasBody(Engine &e, const std::string &id) {
  place::Picture p = e.picture();
  return body(p, id) != nullptr;
}

static const char *kCurve = "schema axes x=[0,6] y=[0,9]\nmark f path fn={x^2/4} label=\"f\"\n";

TEST_CASE("a dot on=f x=2 sits at (2, f(2)); morphing its x walks it along the curve; {q.y} speaks the height; nothing derived is stored") {
  Engine rider(instant()), typed(instant());
  played(rider, std::string(kCurve) + "mark q dot on=f x=2 label=\"Q\"\nSay: \"Q is at height {q.y}.\"\nSay: \"Q |walks|walks.\"\n"
                                      "@walks morph q.x -> 3 1s\nSay: \"Now {q.y}.\"\n");
  played(typed, std::string(kCurve) + "mark q dot x=3 y=2.25 label=\"Q\"\n"); // the same point, typed
  CHECK(samePlace(bodyCentre(rider, "q"), bodyCentre(typed, "q")));
  CHECK(rider.spokenLines() == std::vector<std::string>{"Q is at height 1.", "Q walks.", "Now 2.25."});
  CHECK(rider.readback(false).find("mark q dot on=f x=3 label=Q\n") != std::string::npos); // the relation and the free coordinate only
}

TEST_CASE("riders: a dot on a line at x=, a dot on a parametric path at t=, a vector whose tail rides the curve") {
  Engine rider(instant()), typed(instant());
  const char *world = "schema axes x=[0,6] y=[0,9]\nmark L line x1=0 y1=1 x2=6 y2=7\nmark o path xt={2*cos(t)+3} yt={sin(t)+4}\nmark f path fn={x^2/4}\n";
  played(rider, std::string(world) + "mark p dot on=L x=3\nmark r dot on=o t=1\nmark v vector on=f x=4 dx=1 dy=0.5\n");
  played(typed, std::string(world) + "mark p dot x=3 y=4\nmark r dot x={2*cos(1)+3} y={sin(1)+4}\nmark v vector x=4 y=4 dx=1 dy=0.5\n");
  CHECK(samePlace(bodyCentre(rider, "p"), bodyCentre(typed, "p")));
  CHECK(samePlace(bodyCentre(rider, "r"), bodyCentre(typed, "r")));
  place::Picture a = rider.picture(), b = typed.picture();
  const place::Ink *va = anyInk(a, "v"), *vb = anyInk(b, "v");
  REQUIRE((va && vb));
  CHECK(std::fabs(va->box.x - vb->box.x) < 1);
  CHECK(std::fabs(va->box.y - vb->box.y) < 1);
}

TEST_CASE("space: a dot on=S x=1 y=1 takes the surface's height; {p.z} says it, in the instant run and in the live shadow") {
  const char *bowl = "schema space x=[-3,3] y=[-3,3] z=[0,4]\nmark S surface fn={0.4*(x^2+y^2)} label=\"S\"\ncamera spin\n";
  Engine rider(instant()), typed(instant());
  played(rider, std::string(bowl) + "mark p dot on=S x=1 y=1 drop=true label=\"p\"\nSay: \"Height {p.z}.\"\n");
  played(typed, std::string(bowl) + "mark p dot x=1 y=1 z=0.8 drop=true label=\"p\"\n");
  CHECK(samePlace(bodyCentre(rider, "p"), bodyCentre(typed, "p")));
  CHECK(rider.spokenLines() == std::vector<std::string>{"Height 0.8."});
  EngineOptions o; // live: the shadow reads the value before the beat plays, with no layout
  o.quiet = true;
  Engine live(o);
  REQUIRE(live.loadText(std::string(bowl) + "mark p dot on=S x=1 y=1 label=\"p\"\n"));
  REQUIRE(live.appendText("Say: \"Height {p.z}.\"\n"));
  CHECK(live.spokenLines() == std::vector<std::string>{"Height 0.8."});
}

TEST_CASE("riders: what can't ride, a missing free coordinate and a morph of the derived one are said; a clean rider scene round-trips with no zero: or say: lint") {
  Engine e(instant());
  played(e, std::string(kCurve) + "mark k array items=[1,2] on=f x=1\nmark q dot on=f\nmark r dot on=f x=1 y=3\nmorph r.y -> 4 1s\n");
  CHECK(hasLint(e, "'k' on=f: only a dot, a label or a vector can ride"));
  CHECK(hasLint(e, "'q' on=f needs x="));
  CHECK(hasLint(e, "'r' on=f: y= is ignored"));
  CHECK(hasLint(e, "morph r.y"));
  Engine d(instant());
  played(d, std::string(kCurve) + "mark p dot on=f x=2 label=\"P\"\nmark q dot on=f x=4 label=\"Q\"\nSay: \"Q is at height {q.y}.\"\nmorph q.x -> 2.1 1s\n");
  CHECK(!hasLint(d, "zero:"));
  CHECK(!hasLint(d, "say:"));
  std::string rb = d.readback(false);
  Engine again(instant());
  played(again, rb);
  CHECK(again.readback(false) == rb);
}

TEST_CASE("the derivative example written with on=f puts P, Q and the secant where the version with the function typed twice did") {
  Engine rider(instant()), typed(instant());
  const char *head = "schema axes x=[0,6] y=[0,9]\nmark f path fn={x^2/4}\n";
  played(typed, std::string(head) + "mark h param value=2\nmark p dot point x=2 y={f(2)} label=\"P\"\nmark q dot point x={2+h} y={f(2+h)} label=\"Q\"\n"
                                    "mark sec line x1=2 y1={f(2)} x2={2+h} y2={f(2+h)} extend=1\nmorph h.value 2 -> 0.5 1s\n");
  played(rider, std::string(head) + "mark p dot point on=f x=2 label=\"P\"\nmark q dot point on=f x=4 label=\"Q\"\n"
                                    "mark sec line x1={p.x} y1={p.y} x2={q.x} y2={q.y} extend=1\nmorph q.x -> 2.5 1s\n");
  CHECK(samePlace(bodyCentre(rider, "p"), bodyCentre(typed, "p")));
  CHECK(samePlace(bodyCentre(rider, "q"), bodyCentre(typed, "q")));
  place::Picture a = rider.picture(), b = typed.picture();
  const place::Ink *sa = anyInk(a, "sec"), *sb = anyInk(b, "sec");
  REQUIRE((sa && sb));
  CHECK(std::fabs(sa->box.y - sb->box.y) < 1);
  CHECK(std::fabs(sa->box.h - sb->box.h) < 1);
}

TEST_CASE("zero: a thing placed in terms of another may meet it; two typed onto one spot still may not") {
  Engine said(instant()), typed(instant());
  played(said, "schema plane x=[0,8] y=[0,6]\nmark h param value=0\nmark P dot x=2 y=3 label=\"P\"\nmark Q dot x={P.x + h} y={P.y + h} label=\"Q\"\n");
  played(typed, "schema plane x=[0,8] y=[0,6]\nmark P dot x=2 y=3 label=\"P\"\nmark Q dot x=2 y=3 label=\"Q\"\n");
  CHECK_FALSE(hasLint(said, "coincide")); // the script said where Q stands: where P is, moved by h
  CHECK(hasLint(typed, "coincide"));
}

// ---------------------------------------------------------------- links that give no direction to flow in (place/net)

TEST_CASE("graph: things joined in a ring stand in a ring; arrows that go somewhere still flow left to right") {
  Engine ring(instant()), loop(instant()), flow(instant());
  const char *six = "schema graph\nmark a box label=\"one\"\nmark b box label=\"two\"\nmark c box label=\"three\"\nmark d box label=\"four\"\nmark e box label=\"five\"\nmark f box label=\"six\"\n";
  played(ring, std::string(six) + "link ab line a -- b\nlink bc line b -- c\nlink cd line c -- d\nlink de line d -- e\nlink ef line e -- f\nlink fa line f -- a\n");
  played(loop, std::string(six) + "link ab a -> b\nlink bc b -> c\nlink cd c -> d\nlink de d -> e\nlink ef e -> f\nlink fa f -> a\n");
  played(flow, std::string(six) + "link ab a -> b\nlink bc b -> c\nlink cd c -> d\nlink de d -> e\nlink ef e -> f\n");
  for (Engine *e : {&ring, &loop}) {
    Vector2 mid{0, 0};
    for (const char *id : {"a", "b", "c", "d", "e", "f"}) { Vector2 p = bodyCentre(*e, id); mid.x += p.x / 6; mid.y += p.y / 6; }
    Vector2 first = bodyCentre(*e, "a");
    float r = std::hypot(first.x - mid.x, first.y - mid.y);
    CHECK(r > 120);
    for (const char *id : {"b", "c", "d", "e", "f"}) {
      Vector2 p = bodyCentre(*e, id);
      CHECK(std::hypot(p.x - mid.x, p.y - mid.y) == doctest::Approx(r).epsilon(0.03));
    }
    CHECK(first.y < mid.y - r * 0.9f);                // the first declared at the top
    CHECK(bodyCentre(*e, "b").x > mid.x);             // then round to the right
    place::Picture p = e->picture();
    for (auto &d : place::check(p).diags) {
      CAPTURE(place::describe(p, place::check(p), d));
      CHECK(d.code != place::Diag::LinkThrough);      // each link runs straight between its two, through nothing
      CHECK(d.code != place::Diag::Overlap);
    }
  }
  float x = -1e9f; // a chain with a first step and a last is a flow, as it always was
  for (const char *id : {"a", "b", "c", "d", "e", "f"}) {
    Vector2 p = bodyCentre(flow, id);
    CHECK(p.x > x + 50);
    x = p.x;
  }
}

// ---------------------------------------------------------------- things placed by relation (relate.cpp)

static const char *kThree = "schema plane x=[-1,9] y=[-5,7] grid=false axes=false\nmark O dot x=0 y=0\nmark A dot x=6 y=0\nmark B dot x=2 y=4\n";

TEST_CASE("relations: a built point stands where the same point stands with its numbers typed") {
  Engine built(instant()), typed(instant());
  played(built, std::string(kThree) + "link oa line O -- A\n"
                                      "mark M dot between=[A,B]\nmark Q dot between=[O,A] t=0.25\n"
                                      "mark c circle at=O through=B label=\"\"\nmark k circle at=A r=5 label=\"\"\n"
                                      "mark X dot meet=[c,oa]\nmark H dot foot=[B,oa]\n"
                                      "mark T dot meet=[c,k] side=top\nmark U dot meet=[c,k] side=bottom\n");
  played(typed, std::string(kThree) + "mark M dot x=4 y=2\nmark Q dot x=1.5 y=0\n"
                                      "mark X dot x={sqrt(20)} y=0\nmark H dot x=2 y=0\n"
                                      "mark T dot x={31/12} y={sqrt(20-(31/12)^2)}\nmark U dot x={31/12} y={-sqrt(20-(31/12)^2)}\n");
  for (const char *id : {"M", "Q", "X", "H", "T", "U"}) {
    CAPTURE(id);
    CHECK(samePlace(bodyCentre(built, id), bodyCentre(typed, id)));
  }
}

TEST_CASE("relations: a ray runs on to the edge of its view, a name stands where a point is asked for, and all of it follows a point that moves") {
  Engine e(instant()), typed(instant());
  played(e, std::string(kThree) + "mark r line from=O through=B\nmark t polygon pts=[O,A,B]\nmark M dot between=[A,B]\n"
                                  "Say: \"M is at {M.x}, {M.y}; the ray goes through {r.x2}, {r.y2}.\"\n"
                                  "morph B.x -> 4 0.5s\nSay: \"Now M is at {M.x} and the ray goes through {r.x2}.\"\n");
  std::vector<std::string> want = {"M is at 4, 2; the ray goes through 2, 4.", "Now M is at 5 and the ray goes through 4."};
  CHECK(e.spokenLines() == want);
  played(typed, std::string(kThree) + "morph B.x -> 4 0.5s\nmark r line x1=0 y1=0 x2=7 y2=7\nmark t polygon pts=[0,0, 6,0, 4,4]\nmark M dot x=5 y=2\n");
  CHECK(samePlace(bodyCentre(e, "M"), bodyCentre(typed, "M")));
  place::Picture a = e.picture(), b = typed.picture();
  for (const char *id : {"r", "t"}) {
    CAPTURE(id);
    const place::Ink *ia = anyInk(a, id), *ib = anyInk(b, id);
    REQUIRE((ia && ib));
    CHECK(std::fabs(ia->box.x - ib->box.x) < 1);
    CHECK(std::fabs(ia->box.y - ib->box.y) < 1);
    CHECK(std::fabs(ia->box.w - ib->box.w) < 1);
    CHECK(std::fabs(ia->box.h - ib->box.h) < 1);
  }
}

TEST_CASE("relations: read back as written, and re-read to the same scene; a built stroke takes a name only when given one") {
  Engine e(instant());
  played(e, std::string(kThree) + "link oa line O -- A\nmark r line from=O through=B\nmark t polygon pts=[O,A,B]\nmark typed polygon pts=[7,5, 8,5, 8,6]\nmark seg line x1=7 y1=1 x2=8 y2=2\nmark edge line x1=7 y1=2 x2=8 y2=3 label=\"an edge\"\n"
                                  "mark c circle at=O through=B\nmark M dot between=[O,A] t=0.25\nmark X dot meet=[r,oa] side=top\nmark H dot foot=[B,oa]\n");
  std::string back = e.readback(false);
  for (const char *line : {"mark r line from=O through=B", "pts=[O, A, B]", "mark c circle at=O through=B", "between=[O, A] t=0.25", "meet=[r, oa] side=top", "foot=[B, oa]"}) {
    CAPTURE(line);
    CHECK(back.find(line) != std::string::npos);
  }
  Engine again(instant());
  played(again, back);
  CHECK(again.readback(false) == back);
  CHECK(e.touchName("r").empty());
  CHECK(e.touchName("t").empty());
  CHECK(e.touchName("c").empty());
  CHECK(e.touchName("seg").empty());      // a stroke is a helper until the script names it
  CHECK(e.touchName("edge") == "an edge");
  CHECK(e.touchName("typed") == "Typed"); // a shape with its numbers typed is named by its id, as ever
  CHECK(e.touchName("M") == "M");         // and so is a point: its letter is its name
}

TEST_CASE("relations: a built point may lie on what it was built from, and on the link between the two it lies between") {
  Engine e(instant());
  played(e, std::string(kThree) + "link oa line O -- A\nlink ob line O -- B\nmark M dot between=[O,A]\nmark c circle at=O r=3 label=\"\"\nmark X dot meet=[c,ob]\nmark H dot foot=[B,oa]\n");
  place::Picture p = e.picture();
  for (auto &d : place::check(p).diags) {
    CAPTURE(place::describe(p, place::check(p), d));
    CHECK(d.code != place::Diag::LinkThrough);
  }
  // the same points with their numbers typed are strangers to the lines they lie on
  Engine typed(instant());
  played(typed, std::string(kThree) + "link oa line O -- A\nmark M dot x=3 y=0\n");
  place::Picture q = typed.picture();
  bool through = false;
  for (auto &d : place::check(q).diags) through = through || d.code == place::Diag::LinkThrough;
  CHECK(through);
}

TEST_CASE("relations: what cannot be built has no place and says why; relations in a circle end") {
  Engine e(instant());
  played(e, std::string(kThree) + "mark c circle at=O r=1 label=\"\"\nmark k circle at=A r=1 label=\"\"\nmark X dot meet=[c,k]\n"
                                  "mark N dot between=[A,nobody]\nmark W dot meet=[c,k] side=upper\n"
                                  "mark P dot between=[Q,A]\nmark Q dot between=[P,B]\n");
  std::string back = e.readback();
  CHECK(back.find("relation: X meet=[c, k] has no place: the two do not cross") != std::string::npos);
  CHECK(back.find("relation: N is built from 'nobody', which is not on the stage") != std::string::npos);
  CHECK(back.find("relation: W side=upper") != std::string::npos);
  CHECK(back.find("relation: P between=[Q, A] has no place") != std::string::npos);
}

TEST_CASE("a rider's trail is the curve it walked: the same stroke as the dot written with the function typed twice") {
  auto trailOf = [](const std::string &text) {
    EngineOptions o; // live: a trail is history over time
    o.quiet = true;
    Engine e(o);
    REQUIRE(e.loadText(text));
    for (int i = 0; i < 150; i++) e.update(1.f / 60); // 2.5 s: the 2 s walk and a little after
    place::Picture p = e.picture();
    const place::Ink *t = anyInk(p, "q~trail");
    REQUIRE(t);
    return t->line;
  };
  auto a = trailOf(std::string(kCurve) + "mark q dot on=f x=1 trail=all\nmorph q.x -> 5 2s\n");
  auto b = trailOf(std::string(kCurve) + "mark h param value=1\nmark q dot x={h} y={f(h)} trail=all\nmorph h.value -> 5 2s\n");
  REQUIRE(a.size() > 10);
  REQUIRE(a.size() == b.size());
  for (size_t i = 0; i < a.size(); i++) {
    CHECK(std::fabs(a[i].x - b[i].x) < 1);
    CHECK(std::fabs(a[i].y - b[i].y) < 1);
  }
}

// ---------------------------------------------------------------- cues belong to the sentence that says them

TEST_CASE("a cued line written one beat early waits for its word in the next sentence, and says so") {
  initFonts();
  const std::string text = "mark a bar score v=3\nSay: \"First, a long sentence that takes a while to say out loud.\"\n"
                           "@go morph a.v -> 6 1s\nSay: \"Second, after a good many words, it finally |go|doubles.\"\n";
  Engine e(live());
  REQUIRE(e.loadText(text));
  float firstEnd = -1;
  for (int i = 0; i < 60 * 30 && firstEnd < 0; i++) {
    e.update(1.f / 60);
    for (auto &ev : e.timeline) if (ev.find(" end ") != std::string::npos) firstEnd = std::stof(ev);
  }
  REQUIRE(firstEnd > 0);
  for (int i = 0; i < 90; i++) e.update(1.f / 60); // 1.5 s on: the morph would have landed had it run at the end
  CHECK(e.readback(false).find("v=3") != std::string::npos);
  runOut(e);
  CHECK(e.readback(false).find("v=6") != std::string::npos);
  Engine check(instant());
  played(check, text);
  bool linted = false;
  for (auto &w : check.lintMessages()) if (w.find("hook: @go") != std::string::npos) linted = true;
  CHECK(linted);
}

TEST_CASE("a cue spoken without its own line never fires a later sentence's line early") {
  initFonts();
  Engine e(live());
  REQUIRE(e.loadText("mark a bar score v=3\nmark b bar score v=5\nSay: \"This |go|sentence has no line for its cue at all.\"\n"
                     "Say: \"And this one, after a good many words, finally |go|changes b.\"\n@go morph b.v -> 1 1s\n"));
  float firstEnd = -1;
  for (int i = 0; i < 60 * 30 && firstEnd < 0; i++) {
    e.update(1.f / 60);
    for (auto &ev : e.timeline) if (ev.find(" end ") != std::string::npos) firstEnd = std::stof(ev);
  }
  CHECK(e.readback(false).find("mark b bar score v=5") != std::string::npos);
  runOut(e);
  CHECK(e.readback(false).find("v=1") != std::string::npos);
}

TEST_CASE("a curve morphed to another function blends between them; it never vanishes on the way") {
  initFonts();
  Engine e(live());
  REQUIRE(e.loadText("schema axes x=[0,3] y=[0,10]\nmark f path fn={x^2} label=\"f\"\nwait 0.1s\nmorph f.fn -> {x^3} 2s\n"));
  run(e, 1.1); // halfway through the morph
  double mid = e.curveAt("f", 2);
  CHECK(std::isfinite(mid));
  CHECK(mid > 4.2);
  CHECK(mid < 7.8);
  runOut(e);
  CHECK(e.curveAt("f", 2) == doctest::Approx(8));
  CHECK(e.readback(false).find("fn={x^3}") != std::string::npos);
}

TEST_CASE("a re-mark eases every number it changes: to an expression, on a link, on a group; it lands on what was written") {
  initFonts();
  Engine e(live());
  REQUIRE(e.loadText("schema axes x=[0,6] y=[0,6]\nmark k param value=4\nmark p dot x=1 y=1 label=\"P\"\n"
                     "mark a box label=\"A\"\nmark b box label=\"B\"\nwait 0.5s\nmark p x={k} y={k}\n"));
  run(e, 0.55); // just after the re-mark: on its way, neither where it was nor where it goes
  std::string rb = e.readback(false);
  CHECK(rb.find("x={k}") == std::string::npos);
  CHECK(rb.find("x=1 ") == std::string::npos);
  runOut(e);
  CHECK(e.readback(false).find("x={k}") != std::string::npos);
  Engine g(live());
  REQUIRE(g.loadText("mark a box label=\"A\"\nmark b box label=\"B\"\nlink w arrow a -> b w=0.5\nwait 0.5s\nmark w w=0.9\n"));
  run(g, 0.55); // a frame or two after the re-mark: still on its way
  std::string mid = g.readback(false);
  CHECK(mid.find("w=0.9") == std::string::npos);
  runOut(g);
  CHECK(g.readback(false).find("w=0.9") != std::string::npos);
}

TEST_CASE("uncategorised data on one plot is one series: one ink and no 10-kind lint; off a plot a thing keeps its own slot") {
  Engine nl(instant()); // twelve samples on a number line (a real chat had sixteen dice rolls): one ink, no "colors repeat"
  std::string s = "schema numberline prop=score range=[0,40]\n";
  for (int i = 1; i <= 12; i++) s += "mark p" + std::to_string(i) + " dot score=" + std::to_string(3 * i) + "\n";
  played(nl, s);
  for (int i = 2; i <= 12; i++) CHECK(sameColor(nl.colorFor("p1"), nl.colorFor("p" + std::to_string(i))));
  CHECK(!hasLint(nl, "distinct kinds"));
  Engine two(instant()); // a categorised dot beside the series keeps its own hue; two views are two series
  played(two, "schema a numberline prop=v range=[0,10] label=\"A\"\nmark a1 dot v=3\nmark a2 dot v=4\nmark out dot outlier v=9\n"
              "schema b numberline prop=v range=[0,10] label=\"B\"\nmark b1 dot v=5\nmark b2 dot v=6\n");
  CHECK(sameColor(two.colorFor("a1"), two.colorFor("a2")));
  CHECK(sameColor(two.colorFor("b1"), two.colorFor("b2")));
  CHECK(!sameColor(two.colorFor("a1"), two.colorFor("b1")));
  CHECK(!sameColor(two.colorFor("a1"), two.colorFor("out")));
  Engine tl(instant()); // events on a timeline, points on axes and in space, bars on axes: the same rule
  played(tl, "schema timeline\nmark e1 dot t=1440 label=\"press\"\nmark e2 dot t=1492 label=\"Columbus\"\n");
  CHECK(sameColor(tl.colorFor("e1"), tl.colorFor("e2")));
  Engine ax(instant());
  played(ax, "schema axes x=[0,4] y=[0,4]\nmark f path fn={x}\nmark p dot x=1 y=1 label=\"P\"\nmark q dot x=2 y=2 label=\"Q\"\nmark b1 bar x=3 y=1\nmark b2 bar x=3.5 y=2\n");
  CHECK(sameColor(ax.colorFor("p"), ax.colorFor("q")));
  CHECK(sameColor(ax.colorFor("b1"), ax.colorFor("b2")));
  CHECK(!sameColor(ax.colorFor("f"), ax.colorFor("p"))); // a curve is its own thing
  Engine sp(instant());
  played(sp, "schema space x=[0,2] y=[0,2] z=[0,2]\nmark p x=1 y=1 z=1\nmark q x=2 y=1 z=0\n");
  CHECK(sameColor(sp.colorFor("p"), sp.colorFor("q")));
  Engine mv(instant()); // the unnamed schema becomes the "main" view when a named one arrives: the series keeps its ink
  played(mv, "schema numberline prop=v range=[0,10]\nmark p1 dot v=3\nmark p2 dot v=7\nSay: \"Two.\"\n");
  Color before = mv.colorFor("p1");
  REQUIRE(mv.appendText("schema stats graph label=\"summary\"\nmark m box stat label=\"mean 5\"\nSay: \"Mean.\"\n"));
  mv.runToEnd();
  CHECK(sameColor(before, mv.colorFor("p1")));
  CHECK(sameColor(mv.colorFor("p1"), mv.colorFor("p2")));
  CHECK(!sameColor(mv.colorFor("p1"), mv.colorFor("m")));
  Engine co(instant()); // shared ink is not a relation: two series dots at one point still coincide
  played(co, "schema axes x=[0,4] y=[0,4]\nmark a dot x=2 y=2\nmark b dot x=2 y=2\n");
  CHECK(hasLint(co, "coincide"));
  Engine fr(instant()); // off a plot an uncategorised thing is its own kind (the dictionary row)
  played(fr, "mark alice bar balance=70\nmark bob bar balance=50\n");
  CHECK(!sameColor(fr.colorFor("alice"), fr.colorFor("bob")));
  Engine gr(instant());
  played(gr, "schema graph\nmark a box\nmark b box\nlink ab arrow a -> b\n");
  CHECK(!sameColor(gr.colorFor("a"), gr.colorFor("b")));
}

TEST_CASE("a path between two boxes is drawn as a link, reads back as one, and leaves the scene a graph") {
  Engine e(instant());
  played(e, "mark a box label=\"Box 1\"\nmark b box label=\"Box 2\"\nmark p path from=a to=b label=\"route\"\n");
  std::string rb = e.readback(true);
  CHECK(rb.find("link p arrow a -> b label=route") != std::string::npos);
  CHECK(rb.find("mark p ") == std::string::npos);
  CHECK(rb.find("# schema (auto) graph") != std::string::npos); // one stray path used to make the whole scene axes
  bool drawn = false;
  for (auto &i : e.picture().ink) drawn |= i.kind == place::Ink::Link && i.id == "p";
  CHECK(drawn);
  CHECK(hasLint(e, "`link p arrow a -> b`")); // Claude is told the one spelling
  Engine again(instant());                    // decodable: the readback re-parses to the same scene
  played(again, e.readback(false));
  CHECK(again.readback(false) == e.readback(false));
}

TEST_CASE("re-marking a path between two things re-routes the same link (identity)") {
  Engine e(instant());
  played(e, "schema graph\nmark a box\nmark b box\nmark c box\nmark p path from=a to=b label=\"route\"\nmark p path from=a to=c\n");
  std::string rb = e.readback(false);
  CHECK(rb.find("link p arrow a -> c label=route") != std::string::npos);
  CHECK(rb.find("link p ") == rb.rfind("link p ")); // one thing, updated in place
}

TEST_CASE("a curve or a shape on a schema that can't draw it is an axiom warning; a stray duration or second kind word spoils nothing") {
  initFonts();
  auto lints = [](const std::string &text) {
    Engine e(instant());
    played(e, text);
    return e.lintMessages();
  };
  auto has = [](const std::vector<std::string> &ls, const std::string &part) {
    for (auto &l : ls) if (l.find(part) != std::string::npos) return true;
    return false;
  };
  CHECK(has(lints("schema free\nmark a bar score v=3\nmark f path fn={x^2/4}\n"), "draw: line 3: path 'f' can't be drawn on schema free"));
  CHECK(has(lints("schema graph\nmark a box\nmark c circle x=1 y=1 r=1\n"), "circle 'c' can't be drawn on schema graph"));
  CHECK(!has(lints("schema axes x=[0,3] y=[0,3]\nmark f path fn={x}\n"), "can't be drawn"));
  CHECK(!has(lints("mark f path fn={x}\n"), "can't be drawn")); // no schema said: it is inferred from the path
  Engine d(instant());
  played(d, "schema plane x=[0,6] y=[0,6]\nmark sec line x1=0 y1=0 x2=2 y2=2 label=\"secant\" 5s\nmark A rect area x=2 y=2 w=3 h=2\n");
  std::string rb = d.readback(false);
  CHECK(rb.find("mark sec line x1=0") != std::string::npos); // the duration is dropped, not a category
  CHECK(rb.find("mark A rect area") != std::string::npos);   // the second kind word is the category; the line survives
  CHECK(has(d.lintMessages(), "'5s' is a duration"));
}

// ---- seeking in a prepared lecture: parts are scene lines, sentences are Say lines
static const char *kLecture =
    "title \"Two parts\"\n"
    "scene \"Part 1: counts\"\n"
    "schema numberline\n"
    "mark a dot v=2 label=\"a\"\n"
    "Say: \"First a sits at two.\"\n"
    "mark a v=5\n"
    "Say: \"Then it moves along the line, step by step, all the way up to five, three steps in all.\"\n"
    "scene \"Part 2: names\"\n"
    "schema graph\n"
    "mark x box label=\"x\"\n"
    "mark y box label=\"y\"\n"
    "Say: \"Now two boxes.\"\n"
    "link xy arrow x -> y\n"
    "Say: \"And x leads to y.\"\n";

TEST_CASE("seeking to a part gives the stage the script built there, and playing on ends where playing through ends") {
  Engine whole(instant());
  played(whole, kLecture);
  Engine e(instant());
  initFonts();
  REQUIRE(e.loadText(kLecture));
  REQUIRE(e.partSteps().size() == 2);
  CHECK(e.partTitle(2) == "Part 2: names");
  e.seekPart(2);
  CHECK(e.currentPart() == 1); // just before part 2's scene line: part 1's last picture, about to fade
  Engine first(instant());
  played(first, std::string(kLecture).substr(0, std::string(kLecture).find("scene \"Part 2")));
  CHECK(e.readback(false) == first.readback(false));
  e.runToEnd();
  CHECK(e.currentPart() == 2);
  CHECK(e.readback(false) == whole.readback(false));
  e.seekPart(1); // and back again
  e.runToEnd();
  CHECK(e.readback(false) == whole.readback(false));
}

TEST_CASE("back a sentence: restart the one playing, or go to the one before when it has just begun") {
  initFonts();
  EngineOptions o = instant();
  o.instant = false; // timed playback, estimated voice
  Engine e(o);
  REQUIRE(e.loadText(kLecture));
  auto playUntil = [&](const std::string &said, float into) {
    for (int i = 0; i < 20000; i++) {
      e.update(1.f / 30);
      if (e.waiting()) e.resume();
      if (e.sayingNow().find(said) != std::string::npos && e.sayingFor() >= into) return true;
    }
    return false;
  };
  REQUIRE(playUntil("Then it moves", 2.5f));
  e.backSentence(); // 2.5 s in: the same sentence from its start (the move to five came before it)
  e.update(1.f / 30);
  CHECK(e.sayingNow().find("Then it moves") != std::string::npos);
  CHECK(e.sayingFor() < 0.5f);
  CHECK(e.readback(false).find("v=5") != std::string::npos);
  e.backSentence(); // just begun: the sentence before, with a back at two
  e.update(1.f / 30);
  CHECK(e.sayingNow().find("First a sits") != std::string::npos);
  CHECK(e.readback(false).find("v=2") != std::string::npos);
}

// The app's bar under the stage (2026-12-05: the first outside users could not find how to pause or go back).
TEST_CASE("a player's controls: where the lesson is by spoken line, a sentence gone to, play and pause as lines") {
  initFonts();
  EngineOptions o = instant();
  o.instant = false; // timed playback, estimated voice
  Engine e(o);
  REQUIRE(e.loadText(kLecture));
  CHECK(e.place().says == 4);
  CHECK(e.place().at == -1); // nothing said yet
  CHECK(!e.place().ended);
  auto playUntil = [&](const std::string &said, float into) {
    for (int i = 0; i < 20000; i++) {
      e.update(1.f / 30);
      if (e.waiting()) e.resume();
      if (e.sayingNow().find(said) != std::string::npos && e.sayingFor() >= into) return true;
    }
    return false;
  };
  REQUIRE(playUntil("Then it moves", 0.3f));
  CHECK(e.place().at == 1);

  CHECK(e.playerLine("#!pause"));
  CHECK(e.place().paused);
  float held = e.sayingFor();
  for (int i = 0; i < 30; i++) e.update(1.f / 30);
  CHECK(e.sayingFor() == held); // held: a second later it is where it was
  CHECK(e.playerLine("#!pause")); // said twice, it is still held (the line is not a toggle)
  CHECK(e.place().paused);
  CHECK(e.playerLine("#!play"));
  CHECK(!e.place().paused);
  e.update(1.f / 30);
  CHECK(e.sayingFor() > held);

  CHECK(e.playerLine("#!say 3")); // a click on the timeline: the last sentence, in the second part
  e.update(1.f / 30);
  CHECK(e.place().at == 3);
  CHECK(e.sayingNow().find("x leads to y") != std::string::npos);
  CHECK(e.currentPart() == 2);
  CHECK(e.readback(false).find("link xy") != std::string::npos); // with the picture that sentence is said over

  CHECK(e.playerLine("#!pause"));
  CHECK(e.playerLine("#!say 0")); // going to a sentence plays it, held or not
  e.update(1.f / 30);
  CHECK(!e.place().paused);
  CHECK(e.place().at == 0);
  CHECK(e.sayingNow().find("First a sits") != std::string::npos);

  CHECK(e.playerLine("#!forward")); // on to the next one
  REQUIRE(playUntil("Then it moves", 2.5f));
  CHECK(e.place().at == 1);
  CHECK(e.playerLine("#!back")); // well into it: the same sentence from its start
  e.update(1.f / 30);
  CHECK(e.place().at == 1);
  CHECK(e.sayingFor() < 0.2f);

  for (int i = 0; i < 20000 && !e.finished(); i++) { e.update(1.f / 30); if (e.waiting()) e.resume(); }
  CHECK(e.place().ended);
  CHECK(e.place().at == 3);
  CHECK(e.playerLine("#!say 99")); // past the end: its line, and nothing moves
  CHECK(e.place().ended);

  CHECK(!e.playerLine("#!interrupt")); // not the player's
  CHECK(!e.playerLine("mark a dot v=3"));
}

// The speed button (2026-12-05, the user: "exactly how YouTube has it … 1.5x or 2x").
TEST_CASE("a lesson played at another speed is the same lesson, in that much less or more of the wall's clock") {
  initFonts();
  struct Run { float wall, own; std::string scene; };
  auto play = [&](const char *line) {
    EngineOptions o = instant();
    o.instant = false; // timed playback, estimated voice
    Engine e(o);
    REQUIRE(e.loadText(kLecture));
    if (*line) CHECK(e.playerLine(line));
    int frames = 0;
    for (; frames < 200000 && !e.finished(); frames++) { e.update(1.f / 60); if (e.waiting()) e.resume(); }
    CHECK(e.place().ended);
    return Run{(float)frames / 60, e.time(), e.readback(false)};
  };
  Run one = play(""), two = play("#!speed 2"), slow = play("#!speed 0.75");
  CHECK(two.wall == doctest::Approx(one.wall / 2).epsilon(0.03));
  CHECK(slow.wall == doctest::Approx(one.wall / 0.75f).epsilon(0.03));
  CHECK(two.own == doctest::Approx(one.own).epsilon(0.03)); // by its own clock nothing changed: every rest and entrance is there
  CHECK(two.scene == one.scene);
  CHECK(slow.scene == one.scene);
  CHECK(play("#!speed 9").wall == doctest::Approx(two.wall).epsilon(0.03)); // no faster than twice
  CHECK(play("#!speed 0").wall == doctest::Approx(one.wall * 2).epsilon(0.03)); // no slower than half
}

// ---- the picture leads (2026-11-16): room, landing, and an interrupt that always ends

TEST_CASE("under a tall block a plot keeps most of the stage: the stage is drawn smaller, the plot is not squeezed") {
  Engine e(instant());
  played(e, "schema plane x=[-2,2] y=[-2,2]\n"
            "mark src code text=\"a;\\nb;\\nc;\\nd;\\ne;\\nf;\\ng;\\nh;\\ni;\\nj;\\nk;\\nl;\"\n"
            "mark p dot x=1 y=1\n");
  place::Picture p = e.picture();
  const place::Ink *plot = nullptr;
  for (auto &i : p.ink) if (i.kind == place::Ink::Frame && i.what == "the plot") plot = &i;
  REQUIRE(plot);
  CHECK(plot->box.h >= 0.58f * p.stage.h); // it used to be left 40%
  const place::Ink *src = body(p, "src");
  REQUIRE(src);
  CHECK(src->box.y + src->box.h <= plot->box.y); // and the block still never reaches into it
}

// when the second sentence starts, measured from the end of the first
static float gapAfterFirst(const std::string &text) {
  EngineOptions o; // live timing, estimated voice
  o.quiet = true;
  o.voice = false;
  Engine e(o);
  REQUIRE(e.loadText(text));
  for (int i = 0; i < 60 * 60 && !e.finished(); i++) e.update(1.f / 60);
  float end1 = -1, start2 = -1;
  int says = 0;
  for (auto &ev : e.timeline) {
    float t = std::stof(ev);
    std::string kind = ev.substr(ev.find(' ') + 1, 3);
    if (kind == "say" && ++says == 2) start2 = t;
    else if (kind == "end" && says == 1) end1 = t;
  }
  REQUIRE(start2 >= 0);
  return start2 - end1;
}

TEST_CASE("a move that outlasts its sentence has landed and been seen still before the next one starts; what landed while the voice spoke, or nothing new, holds nothing") {
  initFonts();
  const std::string open = "mark a box label=\"a\"\n";
  // a thing brought on the last word has landed on that word (an entrance was a second: the next sentence waited for it)
  CHECK(gapAfterFirst(open + "Say: \"Here it |go|comes.\"\n@go mark b box label=\"b\"\nSay: \"Two.\"\n") < 0.3f);
  float moved = gapAfterFirst("mark d bar v=1\nSay: \"Now it |go|grows.\"\n@go morph d.v -> 5 1.6s\nSay: \"Two.\"\n");
  CHECK(moved >= 0.85f); // the move outlasts the sentence; when it lands it is seen still (it used to be talked over)
  CHECK(moved <= 1.9f);
  CHECK(gapAfterFirst(open + "Say: \"Here |go|it comes, and then quite a few more words follow it all the way to the end.\"\n"
                             "@go mark b box label=\"b\"\nSay: \"Two.\"\n") < 0.1f);
  CHECK(gapAfterFirst(open + "Say: \"One.\"\nSay: \"Two.\"\n") < 0.1f); // the opening picture is no reason to wait
}

TEST_CASE("an interrupt during a staggered pulse ends at once (the ones still waiting their turn used to loop forever)") {
  initFonts();
  EngineOptions o;
  o.quiet = true;
  o.voice = false;
  Engine e(o);
  REQUIRE(e.loadText("mark a array items=[1,2,3,4,5,6]\nSay: \"Count |go|them one by one, slowly, all the way along the row.\"\n"
                     "@go indicate a[0:6] stagger=0.5s\nSay: \"Done.\"\n"));
  for (int i = 0; i < 60; i++) e.update(1.f / 60); // a second in: the first cells pulse, the rest wait
  e.interrupt();
  CHECK(e.finished());
}

TEST_CASE("a raised T is drawn, not a question mark: what the first font file lacks comes from the next") {
  initFonts();
  CHECK(rm::glyphKnown(0x1D40)); // ᵀ as in xᵀKx: Arial Unicode has none, Arial does
  CHECK(rm::glyphKnown(0x211D)); // ℝ: the other way round
  CHECK(rm::measureMetrics("xᵀKx", 64).x < rm::measureMetrics("x?Kx", 64).x + 12); // and it is a small letter
}

// ---- writing in another script (2026-12-06): a friend's lesson named things in Hebrew beside the English, and
// every Hebrew letter stood on the stage as "?"
TEST_CASE("Hebrew and Cyrillic letters are drawn, not question marks") {
  initFonts();
  for (int c : rm::codepoints("אבגדהוזחטיכךלמםנןסעפףצץקרשת")) CHECK_MESSAGE(rm::glyphKnown(c), "U+" << std::hex << c);
  for (int c : rm::codepoints("АБВГДЕЁЖЗИЙКЛМНОПРСТУФХЦЧШЩЪЫЬЭЮЯабвгдеёжзийклмнопрстуфхцчшщъыьэюя")) CHECK_MESSAGE(rm::glyphKnown(c), "U+" << std::hex << c);
  // and a Hebrew word takes its own letters' room: a yod is narrow, a shin wide, a question mark neither
  CHECK(rm::measureMetrics("ייייי", 64).x < rm::measureMetrics("ששששש", 64).x * 0.7f);
}

TEST_CASE("a bar or a tilde over a letter and the small j under one are drawn: x̄, x̃, aᵢⱼ stood in real lessons as x?, a??") {
  initFonts();
  for (int c : {0x302, 0x303, 0x304, 0x307, 0x2C7C}) CHECK_MESSAGE(rm::glyphKnown(c), "U+" << std::hex << c);
  // a mark sits on its letter: the pair is as wide as the letter (a sixty-fourth of the size more)
  for (const char *s : {"x̄", "x̃", "p̂"}) {
    const std::string letter(s, 1);
    CHECK(rm::measureMetrics(s, 64).x > rm::measureMetrics(letter, 64).x);
    CHECK(rm::measureMetrics(s, 64).x < rm::measureMetrics(letter, 64).x + 4);
  }
  // and a small j is a small letter: no wider than the small i beside it would be twice
  CHECK(rm::measureMetrics("aᵢⱼ", 64).x < rm::measureMetrics("aᵢᵢᵢ", 64).x);
  CHECK(rm::takesNoRoom(0x304));
  CHECK(rm::takesNoRoom(0x5B8));   // a Hebrew point
  CHECK(rm::takesNoRoom(0x200F));  // the mark that says "right to left": said, not drawn
  CHECK_FALSE(rm::takesNoRoom('x'));
  CHECK_FALSE(rm::takesNoRoom(0x5D0));
}

TEST_CASE("a line is measured as it is written: putting it in the order it is seen takes the same room") {
  initFonts();
  for (const char *s : {"closed system (מערכת סגורה)", "לחץ 100 kPa", "מצב (state) חדש", "Q, heat (חום)"}) {
    REQUIRE(rm::rightToLeft(s));
    CHECK(rm::seen(std::string(s)) != s);
    CHECK(rm::measureMetrics(rm::seen(std::string(s)), 20).x == doctest::Approx(rm::measureMetrics(s, 20).x).epsilon(0.001));
  }
}

TEST_CASE("names in Hebrew are writing the stage has; a character it has no letter for is linted, wherever it is written") {
  initFonts();
  Engine heb(instant());
  played(heb, "title \"What is a closed system (מערכת סגורה)?\"\nmark sys card text=\"mass stays, energy crosses\" label=\"closed system (מערכת סגורה)\"\n"
              "mark a array items=[\"חום\",\"עבודה\"] label=\"what crosses\"\nSay: \"A closed system, מערכת סגורה, trades energy.\"\n");
  CHECK_FALSE(hasLint(heb, "draw:"));
  // the readback is the scene as it was written, not as it is seen (axiom 6)
  CHECK(heb.readback().find("label=\"closed system (מערכת סגורה)\"") != std::string::npos);

  Engine cjk(instant());
  played(cjk, "title \"系统 is a system\"\nmark sys card text=\"closed\" label=\"closed (系统)\"\nmark a array items=[\"一\",\"b\"]\n"
              "morph sys.label -> \"open (开)\"\nSay: \"A system, 系统, is what we look at.\"\n");
  CHECK(hasLint(cjk, "draw: line 1: the title has \"系\" (U+7CFB), \"统\" (U+7EDF), which the stage cannot write"));
  CHECK(hasLint(cjk, "draw: line 2: 'sys' label has \"系\" (U+7CFB), \"统\" (U+7EDF)"));
  CHECK(hasLint(cjk, "draw: line 3: 'a' items has \"一\" (U+4E00)"));
  CHECK(hasLint(cjk, "draw: line 4: 'sys' label has \"开\" (U+5F00)"));
  CHECK(hasLint(cjk, "draw: line 5: the spoken line has \"系\" (U+7CFB), \"统\" (U+7EDF)"));
}

TEST_CASE("a formula has no Hebrew letters: what it leaves out is linted, and a formula without such letters is not") {
  if (!tex::available()) return;
  Engine e(instant());
  played(e, "mark f tex tex=\"\\text{state (מצב)} = (P,\\ v)\"\nmark g tex tex=\"E = mc^2\"\n");
  CHECK(hasLint(e, "tex: line 1: a formula has no letters for \"מצב\", so they are left out of it"));
  CHECK_FALSE(hasLint(e, "tex: line 2"));
}

// ---- pointing inside a formula (2026-11-16): the voice names a term, the stage rings that term

// the scene played with estimated voice until the sentence starting `said` is `into` seconds in and a ring is up
// on formula f: the ring's box, and what it points at
static bool ringAt(Engine &e, const std::string &said, float into, Rectangle &ring, std::string &ref) {
  for (int i = 0; i < 60 * 60 && !e.finished(); i++) {
    e.update(1.f / 60);
    if (e.sayingNow().find(said) != std::string::npos && e.sayingFor() >= into && e.pulseBox("f", ring)) {
      ref = e.pulsing("f");
      return true;
    }
  }
  return false;
}

TEST_CASE("pointing at a part of a formula rings that part, not the whole formula") {
  const std::string formula = "mark f tex tex=\"y = \\textcolor{slope}{3}\\,x + \\textcolor{lift}{5}\"\n";
  Engine warm(instant()); // typeset once, so the timed engine below finds the layout ready (live, the helper answers in ms)
  played(warm, formula);
  EngineOptions o;
  o.quiet = true;
  o.voice = false;
  Engine e(o);
  REQUIRE(e.loadText(formula + "Say: \"Look |s|here, at the slope of this line, for a moment.\"\n@s indicate f[slope]\n"));
  Rectangle ring, whole;
  std::string ref;
  REQUIRE(ringAt(e, "Look", 0.3f, ring, ref));
  CHECK(ref == "f[slope]");
  REQUIRE(e.refBox("f", whole));
  CHECK(ring.width < 0.25f * whole.width);               // the 3 alone (it used to be the whole formula)
  CHECK(ring.x > whole.x + 0.2f * whole.width);          // after "y ="
  CHECK(ring.x + ring.width < whole.x + 0.6f * whole.width); // and before "x + 5"
}

TEST_CASE("a number or a symbol said aloud is ringed where it stands in the formula; said again, its next place") {
  const std::string formula = "mark f tex tex=\"2\\cdot 3 + 2\\cdot 4 + x_1^2 + x_2\"\n";
  Engine warm(instant());
  played(warm, formula);
  EngineOptions o;
  o.quiet = true;
  o.voice = false;
  Engine e(o);
  REQUIRE(e.loadText(formula +
                     "Say: \"Two times three.\"\nSay: \"Plus two times four, where the second two is this one.\"\n"
                     "Say: \"Then x₁ squared.\"\nSay: \"And x₂ last of all.\"\n"));
  Rectangle whole, r3, r4, x1, x2;
  std::string ref;
  REQUIRE(ringAt(e, "Two times three", 0.75f, r3, ref)); // by now "three" has been reached
  CHECK(ref == "f[#3@0]");
  REQUIRE(e.refBox("f", whole));
  CHECK(r3.width < 0.15f * whole.width);
  REQUIRE(ringAt(e, "Plus two times four", 1.0f, r4, ref));
  CHECK(ref.rfind("f[#", 0) == 0);
  REQUIRE(ringAt(e, "Then x", 0.15f, x1, ref));
  CHECK(ref == "f[~x1@0]");
  REQUIRE(ringAt(e, "And x", 0.3f, x2, ref));
  CHECK(ref == "f[~x2@0]");
  CHECK(x2.x > x1.x + x1.width);       // x₂ stands to the right of x₁
  CHECK(x1.x > r3.x + r3.width);       // and both after the numbers
  CHECK(x1.width < 0.2f * whole.width);
}

TEST_CASE("the second time a sentence says a number, its second place in the formula is ringed") {
  Engine e(instant());
  played(e, "mark f tex tex=\"2\\cdot 3 + 2\\cdot 4\"\nmark g tex tex=\"a\\,x + b\"\n");
  Rectangle first, second, a;
  REQUIRE(e.refBox("f[#2@0]", first));
  REQUIRE(e.refBox("f[#2@1]", second));
  CHECK(second.x > first.x + first.width);   // the other 2, further right
  REQUIRE(e.refBox("g[~a@0]", a));           // a letter, in MathJax's italic
  Rectangle whole;
  REQUIRE(e.refBox("g", whole));
  CHECK(a.width < 0.3f * whole.width);
  CHECK(Engine::spokenSymbol("x₁,") == "x1");
  CHECK(Engine::spokenSymbol("K") == "k");
  CHECK(Engine::spokenSymbol("x²") == "x");
  CHECK(Engine::spokenSymbol("the") == "");
}

TEST_CASE("the article a is not the symbol a: \"a dot product\" points at nothing; \"a times x\" and a capital A inside a sentence do") {
  auto pointers = [](const std::string &say) {
    Engine e(instant());
    played(e, "mark f tex tex=\"A\\,x = a\\,x\"\n" + say);
    return e.pointingReport();
  };
  CHECK(pointers("Say: \"That is the rule of a dot product.\"\n").find("0 pointed ahead") != std::string::npos);
  CHECK(pointers("Say: \"Here a times b.\"\n").find("1 pointed ahead") != std::string::npos);          // a; no b on stage
  CHECK(pointers("Say: \"Read it as a x, all of it.\"\n").find("0 pointed ahead") == std::string::npos); // "a x": before a symbol, a symbol
  CHECK(pointers("Say: \"Stretching by A changes it.\"\n").find("1 pointed ahead") != std::string::npos); // the matrix
}

// ---- a formula read aloud is written by the voice (2026-11-17, pace.cpp)

// `scene` on a timed engine (estimated voice), its formulas typeset beforehand as they are live
static void timed(Engine &e, const std::string &scene) {
  Engine warm(instant());
  played(warm, scene);
  REQUIRE(e.loadText(scene));
}
// played until the sentence starting `said` is `into` seconds in
static bool until(Engine &e, const std::string &said, float into) {
  for (int i = 0; i < 60 * 60 && !e.finished(); i++) {
    e.update(1.f / 60);
    if (e.sayingNow().find(said) != std::string::npos && e.sayingFor() >= into) return true;
  }
  return false;
}
static bool logged(Engine &e, const std::string &ev) {
  return std::any_of(e.timeline.begin(), e.timeline.end(), [&](const std::string &t) { return t.find(ev) != std::string::npos; });
}

TEST_CASE("a formula the next sentence reads aloud arrives term by term, each on the word that says it") {
  Engine e(live());
  timed(e, "mark f tex tex=\"2\\,x_1 + 5\\,x_2 + 7\"\nSay: \"Two x₁, plus five x₂, plus seven, and that is all of it.\"\n");
  REQUIRE(until(e, "Two x", 0.05f));
  CHECK(e.texShown("f[#2@0]") == 1);  // said
  CHECK(e.texShown("f[#5@0]") == 0);  // not yet
  CHECK(e.texShown("f[#7@0]") == 0);
  REQUIRE(until(e, "Two x", 1.2f));   // "five" has been reached
  CHECK(e.texShown("f[~x1@0]") == 1);
  CHECK(e.texShown("f[#5@0]") == 1);
  CHECK(e.texShown("f[#7@0]") == 0);
  CHECK(e.texShown("f") < 1);
  runOut(e);
  CHECK(e.texShown("f") == 1);
  CHECK(logged(e, "texread f"));
}

TEST_CASE("read as arithmetic, \"one\" is a number and the reading follows the signs said") {
  Engine e(live());
  timed(e, "mark f tex tex=\"y = 2 \\cdot 1 + 1 \\cdot 3 = 5\"\nSay: \"Two times one, plus one times three, makes five.\"\n");
  REQUIRE(until(e, "Two times", 1.3f)); // "two times one," said
  CHECK(e.texShown("f[#2@0]") == 1);
  CHECK(e.texShown("f[#1@0]") == 1);
  CHECK(e.texShown("f[#1@1]") == 0);    // the one after the plus waits for it
  CHECK(e.texShown("f[#5@0]") == 0);
  runOut(e);
  CHECK(e.texShown("f") == 1);

  Engine v(live()); // "four plus one" over column vectors: the 1 under the 4 has no plus before it, the next 1 has
  timed(v, "mark g tex tex=\"\\begin{pmatrix}4\\\\1\\end{pmatrix} + \\begin{pmatrix}6\\\\3\\end{pmatrix}\"\nSay: \"Across, four plus six, and that is the top.\"\n");
  REQUIRE(until(v, "Across", 1.6f));    // "six," said
  CHECK(v.texShown("g[#6@0]") == 1);
  CHECK(logged(v, "texread g"));
}

TEST_CASE("a formula no sentence reads writes itself in as before") {
  Engine e(live());
  timed(e, "mark f tex tex=\"E = m\\,c^2\"\nSay: \"Here is the most famous formula of them all.\"\n");
  REQUIRE(until(e, "Here is", 0.2f));
  CHECK(e.texShown("f") == 1); // nothing is held back for a word
  CHECK(!logged(e, "texread"));
}

TEST_CASE("new terms of a standing formula come with the voice; what stood stays") {
  Engine e(live());
  timed(e, "mark f tex tex=\"a\\,x\"\nSay: \"Here is one product.\"\n"
           "morph f.tex -> \"a\\,x + b\\,y + c\\,z\" 0.5s\nSay: \"Now add b times y, and then c times z.\"\n");
  REQUIRE(until(e, "Now add", 0.1f));
  CHECK(e.texShown("f[~a@0]") == 1);
  CHECK(e.texShown("f[~b@0]") == 0);
  REQUIRE(until(e, "Now add", 1.3f)); // b and y said, c not yet
  CHECK(e.texShown("f[~b@0]") == 1);
  CHECK(e.texShown("f[~y@0]") == 1);
  CHECK(e.texShown("f[~c@0]") == 0);
  runOut(e);
  CHECK(e.texShown("f") == 1);
}

TEST_CASE("a second sentence reads on where the first stopped") {
  Engine e(live());
  timed(e, "mark f tex tex=\"a\\,x + b\\,y + c\\,z + d\\,w\"\nSay: \"First a times x, plus b times y.\"\nSay: \"Then c times z, plus d times w.\"\n");
  REQUIRE(until(e, "Then c", 0.1f));
  CHECK(e.texShown("f[~b@0]") == 1);
  CHECK(e.texShown("f[~c@0]") == 0); // it waited through the end of the first sentence
  REQUIRE(until(e, "Then c", 1.0f));
  CHECK(e.texShown("f[~c@0]") == 1);
  CHECK(e.texShown("f[~d@0]") == 0);
  runOut(e);
  CHECK(e.texShown("f") == 1);
}

TEST_CASE("what a line points at is there: a part the voice has not written yet arrives with the pointer, and a skip leaves nothing unwritten") {
  const std::string scene = "mark f tex tex=\"2\\,x + \\textcolor{tail}{9}\"\n"
                            "Say: \"Two x is where it starts, and |go|then the rest follows a good while later on.\"\n@go indicate f[tail]\n";
  Engine e(live());
  timed(e, scene);
  REQUIRE(until(e, "Two x", 0.6f));
  CHECK(e.texShown("f[tail]") == 0);
  REQUIRE(until(e, "Two x", 2.5f)); // the cue has fired; the sentence has three more seconds to go
  CHECK(e.texShown("f[tail]") == 1);

  Engine s(live());
  timed(s, scene);
  REQUIRE(until(s, "Two x", 0.6f));
  s.skip();
  CHECK(s.texShown("f") == 1);
}

TEST_CASE("a capital said alone rings what the formula says it is; a number said alone, standing in several places, rings nothing") {
  const std::string formula = "mark f tex tex=\"A = L\\,D, \\quad L = \\begin{pmatrix} 1 & 0 \\\\ 2 & 1 \\end{pmatrix}, \\quad D = \\begin{pmatrix} 2 & 0 \\\\ 0 & 3 \\end{pmatrix}\"\n";
  Engine e(live());
  timed(e, formula + "Say: \"That formula stands.\"\nSay: \"Look at a row of L for a moment.\"\n");
  Rectangle ring, letter;
  std::string ref;
  REQUIRE(ringAt(e, "Look at", 1.3f, ring, ref));
  CHECK(ref == "f[=l]");
  REQUIRE(e.refBox("f[~l@0]", letter));
  CHECK(ring.height > 1.5f * letter.height); // the matrix, not the letter in the product
  CHECK(ring.x > letter.x + letter.width);

  auto pointers = [&](const std::string &say) {
    Engine i(instant());
    played(i, formula + say);
    return i.pointingReport();
  };
  CHECK(pointers("Say: \"It stays above zero everywhere.\"\n").find("0 pointed ahead") != std::string::npos);     // three 0s: which one?
  CHECK(pointers("Say: \"The last pivot is three here.\"\n").find("1 pointed ahead") != std::string::npos);       // the only 3
  CHECK(pointers("Say: \"Two times one, plus zero.\"\n").find("0 pointed ahead") == std::string::npos);          // read as algebra: pointed
}

TEST_CASE("a cue on the last word of a formula the sentence has been reading fires where the reading starts; talk that names two symbols far apart is not reading") {
  Engine e(live());
  timed(e, "mark f tex tex=\"a\\,x\"\nSay: \"Here is one product.\"\n"
           "Say: \"Now it grows by b times y, plus c times |go|z.\"\n@go morph f.tex -> \"a\\,x + b\\,y + c\\,z\" 0.5s\n");
  REQUIRE(until(e, "Now it", 1.75f)); // "b times y," said; the cue word z is still a second away
  CHECK(e.texShown("f[~b@0]") == 1);
  CHECK(e.texShown("f[~y@0]") == 1);
  CHECK(e.texShown("f[~c@0]") == 0);
  runOut(e);
  CHECK(e.texShown("f") == 1);

  Engine a(live()); // "a x₁ plus b x₂", the cue on the last word: the index 1 is x's, not a's, and a is no article here
  timed(a, "mark f tex tex=\"\\begin{bmatrix} a & b \\end{bmatrix} \\begin{bmatrix} x_1 \\\\ x_2 \\end{bmatrix}\"\nSay: \"A row and a column.\"\n"
           "Say: \"Their product is a x₁ plus b |top|x₂,\"\n"
           "@top morph f.tex -> \"\\begin{bmatrix} a & b \\end{bmatrix} \\begin{bmatrix} x_1 \\\\ x_2 \\end{bmatrix} = a x_1 + b x_2\" 0.5s\n");
  REQUIRE(until(a, "Their product", 1.45f)); // "a x₁" said, "b" not yet
  CHECK(a.texShown("f[~a@1]") == 1);
  CHECK(a.texShown("f[~b@1]") == 0);
  runOut(a);
  CHECK(a.texShown("f") == 1);

  Engine t(live()); // "two" and, nine words on, "one": the matrix is not being read, so it is not held back for them
  timed(t, "mark g tex tex=\"L = \\begin{pmatrix} 1 & 0 \\\\ 2 & 1 \\end{pmatrix}\"\n"
           "Say: \"Under the diagonal sits the multiplier two, which we found when we cleared the entry below pivot one.\"\n");
  REQUIRE(until(t, "Under the", 0.3f));
  CHECK(t.texShown("g") == 1);
  CHECK(!logged(t, "texread"));
}

// ---- not only formulas: any thing brought right before the sentence that names it arrives on its word (2026-11-17)

TEST_CASE("two new things a sentence names arrive each on its word, and what hangs on one comes with it") {
  const std::string scene = "schema graph\nmark x1 box label=\"x₁\"\nSay: \"Start with one input.\"\n"
                            "mark x2 box label=\"x₂\"\nmark y1 box label=\"y₁\"\nlink w arrow x2 -> y1\n"
                            "Say: \"Add a second input, x₂, and after it an output, y₁, right here.\"\n";
  Engine e(live());
  timed(e, scene);
  REQUIRE(until(e, "Add a second", 0.3f));
  CHECK(e.heldForWord("x2"));
  CHECK(e.heldForWord("y1"));
  CHECK(e.heldForWord("w"));   // an arrow between two things that are not there yet
  CHECK(!e.heldForWord("x1"));
  REQUIRE(until(e, "Add a second", 1.8f)); // "x₂," said
  CHECK(!e.heldForWord("x2"));
  CHECK(e.heldForWord("y1"));
  CHECK(e.heldForWord("w"));
  REQUIRE(until(e, "Add a second", 4.1f)); // "y₁," said
  CHECK(!e.heldForWord("y1"));
  CHECK(!e.heldForWord("w"));

  Engine s(live()); // skipping ahead leaves nothing waiting
  timed(s, scene);
  REQUIRE(until(s, "Add a second", 0.3f));
  s.skip();
  CHECK(!s.heldForWord("x2"));
  CHECK(!s.heldForWord("y1"));
}

TEST_CASE("one new thing lands before its sentence, between two sentences and in an opening picture") {
  Engine one(live()); // held for its only word it would arrive after the talk about it
  timed(one, "schema graph\nmark x1 box label=\"x₁\"\nSay: \"Start with one input.\"\nmark x2 box label=\"x₂\"\n"
             "Say: \"Add a second input, x₂, right here.\"\n");
  REQUIRE(until(one, "Add a second", 0.05f));
  CHECK(!one.heldForWord("x2"));

  Engine open(live());
  timed(open, "schema graph\nmark x2 box label=\"x₂\"\nmark bias box label=\"bias\"\nSay: \"Add a second input, x₂, right here.\"\n");
  REQUIRE(until(open, "Add a second", 0.05f));
  CHECK(!open.heldForWord("x2"));
  CHECK(!open.heldForWord("bias"));
}

// ---- the opening picture too: it comes in with its first sentence, not ahead of the voice (2026-11-17)

TEST_CASE("an opening picture builds on its first sentence: what the sentence names arrives on its word, the rest as it starts") {
  const std::string scene = "schema graph\nmark bias box label=\"bias\"\nmark x2 box label=\"x₂\"\nmark y1 box label=\"y₁\"\n"
                            "link w arrow x2 -> y1\n"
                            "Say: \"Add a second input, x₂, and after it an output, y₁, right here.\"\n";
  Engine e(live());
  timed(e, scene);
  REQUIRE(until(e, "Add a second", 0.3f));
  CHECK(!e.heldForWord("bias")); // the sentence does not name it: it is there as the voice starts
  CHECK(e.heldForWord("x2"));
  CHECK(e.heldForWord("y1"));
  CHECK(e.heldForWord("w"));
  CHECK(logged(e, "onword x2"));
  REQUIRE(until(e, "Add a second", 1.8f)); // "x₂," said
  CHECK(!e.heldForWord("x2"));
  CHECK(e.heldForWord("y1"));
  REQUIRE(until(e, "Add a second", 4.1f)); // "y₁," said
  CHECK(!e.heldForWord("y1"));
  CHECK(!e.heldForWord("w"));

  Engine late(live()); // nothing else on the stage and the names far into the sentence: it would stand empty, so nothing waits
  timed(late, "schema graph\nmark x2 box label=\"x₂\"\nmark y1 box label=\"y₁\"\n"
              "Say: \"Every layer of a network does exactly this, and here it is with x₂ and y₁.\"\n");
  REQUIRE(until(late, "Every layer", 0.05f));
  CHECK(!late.heldForWord("x2"));
  CHECK(!late.heldForWord("y1"));
  CHECK(!logged(late, "onword"));

  Engine soon(live()); // named within a few words, the picture is built by the voice from an empty stage
  timed(soon, "schema graph\nmark x2 box label=\"x₂\"\nmark y1 box label=\"y₁\"\n"
              "Say: \"Take an input, x₂, and after it an output, y₁, right here.\"\n");
  REQUIRE(until(soon, "Take an", 0.05f));
  CHECK(soon.heldForWord("x2"));
  CHECK(soon.heldForWord("y1"));

  Engine alone(live()); // a formula likewise: alone on the stage and read late in its sentence, it writes itself in at once
  timed(alone, "mark f tex tex=\"2\\,x + 3\\,y\"\nSay: \"Here is the whole thing we are going to study today: two x, plus three y.\"\n");
  REQUIRE(until(alone, "Here is", 0.05f));
  CHECK(alone.texShown("f") == 1);
  CHECK(!logged(alone, "texread"));

  Engine silent(live()); // nobody speaks: nothing to wait for
  timed(silent, "schema graph\nmark x2 box label=\"x₂\"\nmark y1 box label=\"y₁\"\n");
  run(silent, 0.1f);
  CHECK(!silent.heldForWord("x2"));
  CHECK(!silent.heldForWord("y1"));
}

TEST_CASE("live, an opening picture comes with its first sentence in one beat, and lines sent alone are there at once") {
  const std::string formula = "mark f tex tex=\"2\\,x + 3\\,y\"\n", say = "Say: \"Two x, plus three y, is the whole of it.\"\n";
  const std::string boxes = "mark x2 box label=\"x₂\"\nmark y1 box label=\"y₁\"\n",
                    names = "Say: \"Add a second input, x₂, and after it an output, y₁, right here.\"\n";
  Engine warm(instant());
  played(warm, formula + say);
  EngineOptions o = live();
  o.events = true; // lines are streamed
  Engine e(o);     // the chat: a sentence is announced when written, then its beat brings the opening picture with it
  REQUIRE(e.loadText("schema free\n"));
  e.prefetchVoice(say);
  run(e, 2);
  e.appendText(formula + say);
  REQUIRE(until(e, "Two x", 0.05f));
  CHECK(e.texShown("f[#3@0]") == 0);
  runOut(e);
  CHECK(e.texShown("f") == 1);
  CHECK(logged(e, "texread f"));

  Engine g(o);
  REQUIRE(g.loadText("schema graph\n"));
  g.prefetchVoice(names);
  g.appendText(boxes + names);
  REQUIRE(until(g, "Add a second", 0.3f));
  CHECK(g.heldForWord("x2"));
  CHECK(g.heldForWord("y1"));
  runOut(g);
  CHECK(!g.heldForWord("y1"));

  Engine n(o); // the playground: a line typed with no sentence in sight shows as it is typed
  REQUIRE(n.loadText("schema free\n"));
  n.appendText(formula + boxes);
  run(n, 0.2f);
  CHECK(n.texShown("f") == 1);
  CHECK(!n.heldForWord("x2"));
}

// ---- a number line keeps its size and its piles (2026-11-28: a lesson on expectation, labels 8 px tall, "too many dots")

TEST_CASE("a marker that arrives under a number line once the scene has begun leaves the stage its size") {
  initFonts();
  Engine e(live());
  REQUIRE(e.loadText("title \"Two scores\"\nschema numberline prop=score range=[0,10]\nmark f tex tex=\"a + b\"\n"
                     "mark a dot score=2 label=\"a\"\nmark b dot score=8 label=\"b\"\n"
                     "Say: \"Two scores on one line, far apart.\"\nSay: \"And here is their |m|mean.\"\n"
                     "@m mark avg label score=5 label=\"mean\"\nSay: \"It sits between them.\"\n"));
  run(e, 2); // the first sentence: the scores are in, the marker is not
  float apart = inkBox(e, "b").x - inkBox(e, "a").x;
  runOut(e);
  // laid out on a stage 1.65 times as wide and drawn at 0.6 of its size: the marker's first frame counted as far below
  // the stage, and the scale only ever goes down
  CHECK(inkBox(e, "b").x - inkBox(e, "a").x == doctest::Approx(apart));
}

TEST_CASE("a pile of samples keeps to the stage however many land in one bin, and stays a column in the order they came") {
  std::string text = "title \"Many games\"\nschema numberline prop=won range=[-2,5] bin=1\n";
  for (int i = 0; i < 200; i++) text += "mark g" + std::to_string(i) + " dot game won=" + (i % 6 == 3 ? "4" : "-1") + " label=\"\"\n";
  text += "Say: \"Two hundred games.\"\n";
  Engine e(instant());
  played(e, text);
  CHECK(!offScreen(e));
  place::Picture p = e.picture();
  float top = 1e9f;
  for (auto &i : p.ink) if (i.kind == place::Ink::Body && i.id[0] == 'g') top = std::min(top, i.box.y);
  CHECK(top >= 66); // the stage's top: 167 in one bin used to reach 700 px above it
  CHECK(body(p, "g199")->box.y < body(p, "g0")->box.y); // later samples higher
  CHECK(body(p, "g0")->box.y - body(p, "g199")->box.y > 250); // and the tall pile is tall: the column fills the room it has
  // their empty names (label="", what a python list's samples are given) take no room: they used to lift each other,
  // each with a leader line, and the lines ran up through the title
  for (const char *id : {"g1", "g100", "g199"}) CHECK(!e.nameLifted(id));
}

TEST_CASE("two markers close together under a number line keep their names apart") {
  Engine e(instant());
  played(e, "title \"Two markers\"\nschema numberline prop=won range=[-2,8]\n"
            "mark n1 label won=-1 label=\"5 in 6: 5000 games\"\nmark avg label won=0.01 color=yellow label=\"expectation\"\n"
            "mark far label won=7 label=\"1 in 6: 1000 games\"\nSay: \"Two markers side by side, and one far off.\"\n");
  std::vector<std::string> msgs;
  e.layoutCheck(&msgs);
  for (auto &m : msgs) CHECK(m.find("overlaps label") == std::string::npos); // "5 in 6: 5000 gamesexpectation 0.01"
  CHECK(!e.nameLifted("n1"));  // the first keeps its row
  CHECK(e.nameLifted("avg"));  // the one that would run into it drops under it
  CHECK(!e.nameLifted("far")); // and a marker with room stays where it was
}

// ---- the pointer (2026-11-28): one dot that goes to what the voice points at and stays on it (finger.cpp)

static std::string baseOf(const std::string &ref) { return ref.substr(0, ref.find('[')); }
static float apartFrom(Vector2 p, Rectangle b) { // how far a point is from a box (0 inside it)
  float dx = std::max({b.x - p.x, 0.f, p.x - (b.x + b.width)}), dy = std::max({b.y - p.y, 0.f, p.y - (b.y + b.height)});
  return std::hypot(dx, dy);
}
// played until the thing has been pointed at by its word (the old ring's state), or the scene is over
static bool untilSaid(Engine &e, const std::string &id) {
  for (int i = 0; i < 60 * 60 && !e.finished(); i++) {
    e.update(1.f / 60);
    if (!e.pulsing(id).empty()) return true;
  }
  return false;
}

TEST_CASE("the pointer is on a thing when its word is said, and stays on it while the sentence goes on") {
  initFonts();
  Engine e(live());
  REQUIRE(e.loadText("mark a box label=\"alpha\"\nmark b box label=\"beta\"\n"
                     "Say: \"Of these two, look first at [a]alpha, which we will go on about for a good while yet before anything else at all.\"\n"));
  REQUIRE(untilSaid(e, "a"));
  CHECK(e.pointerOn() == "a");
  CHECK(e.pointerThere()); // it left before the word, so it is there on it
  Rectangle box;
  REQUIRE(e.refBox("a", box));
  CHECK(apartFrom(e.pointerAt(), box) < 30);
  run(e, 2.5f); // the ring was gone after 1.1 s, with the voice still on the thing
  CHECK(e.pulsing("a").empty());
  CHECK(!e.sayingNow().empty());
  CHECK(e.pointerOn() == "a");
  CHECK(apartFrom(e.pointerAt(), box) < 30);
  Vector2 was = e.pointerAt();
  run(e, 0.5f);
  CHECK(std::hypot(e.pointerAt().x - was.x, e.pointerAt().y - was.y) < 0.5f); // and it rests there, as a finger does (it used to circle for as long as it stayed)
}

TEST_CASE("the pointer draws a thing once and then rests on it; said again, the thing is drawn again") {
  initFonts();
  Engine e(live());
  REQUIRE(e.loadText("mark a box label=\"alpha\"\nmark b box label=\"beta\"\n"
                     "Say: \"Here are two boxes, standing side by side for a little while.\"\n"
                     "Say: \"Now look at [a]alpha, and keep looking at it for quite a long while, and then once more at [a]alpha before we stop.\"\n"));
  REQUIRE(untilSaid(e, "a"));
  Vector2 at = e.pointerAt();
  float drawn = 0, longest = 0;
  for (int i = 0; i < 150; i++) { // two and a half seconds on it
    e.update(1.f / 60);
    Vector2 now = e.pointerAt();
    float step = std::hypot(now.x - at.x, now.y - at.y);
    if (step > 0.2f) longest = (i + 1) / 60.f;
    drawn += step;
    at = now;
  }
  Rectangle box;
  REQUIRE(e.refBox("a", box));
  float round = 2 * (box.width + box.height);
  CHECK(drawn > 0.5f * round); // it went round the thing
  CHECK(drawn < 1.6f * round); // once (it used to go round and round: some 1.7 turns in its first second, then on and on)
  CHECK(longest < 2.0f);       // and was still within two seconds
  CHECK(e.pointerOn() == "a");
  float again = 0;
  for (int i = 0; i < 60 * 8 && !e.finished(); i++) {
    e.update(1.f / 60);
    Vector2 now = e.pointerAt();
    again += std::hypot(now.x - at.x, now.y - at.y);
    at = now;
  }
  CHECK(again > 0.5f * round); // the second "alpha" drew it again
}

TEST_CASE("what arrives on its word has landed when the word is said: an entrance is a quarter of a second and a cue starts ahead of its word") {
  initFonts();
  Engine e(live());
  REQUIRE(e.loadText("mark a box label=\"alpha\"\nmark d bar v=1 label=\"d\"\n"
                     "Say: \"Here is a box and a bar, and in a moment a second box |go|arrives beside them, and after that the bar |ch|grows as well.\"\n"
                     "@go mark b box label=\"beta\"\n@ch mark d v=5\n"));
  REQUIRE(until(e, "Here is", 0.35f));
  CHECK(e.arrived("a") >= 1); // the opening picture is in as the voice starts (it faded in over a whole second)
  const size_t arrives = 14, grows = 22; // the words the two cues stand on
  for (int i = 0; i < 60 * 30 && e.arrived("b") <= 0; i++) e.update(1.f / 60);
  float started = e.sayingFor();
  for (int i = 0; i < 60 && e.arrived("b") < 1; i++) e.update(1.f / 60);
  float landed = e.sayingFor();
  REQUIRE(e.wordStart(arrives) > 0);
  CHECK(started < e.wordStart(arrives));          // its line began before the word
  CHECK(landed - started <= 0.3f);                // and an entrance is short
  CHECK(landed <= e.wordStart(arrives) + 0.12f);  // so b stands there as "arrives" is said (it was half faded in a second after)
  double v = 0;
  for (int i = 0; i < 60 * 30 && e.sayingFor() < e.wordStart(grows) + 0.3f; i++) e.update(1.f / 60);
  REQUIRE(e.member("d", "v", v));
  CHECK(v > 4.9); // a re-mark has landed a third of a second after its word (it took 0.7 s from the word)
}

TEST_CASE("there is one pointer: the next thing the voice points at takes it, and it lets go when its sentence is over") {
  initFonts();
  Engine e(live());
  REQUIRE(e.loadText("mark a box label=\"alpha\"\nmark b box label=\"beta\"\n"
                     "Say: \"Two boxes stand here, side by side, for a little while.\"\n" // they have stood: a thing that arrives on its word is not pointed at
                     "Say: \"First [a]alpha and then, a little later on, comes [b]beta at last.\"\n"
                     "Say: \"And that is still what this next sentence is about, though it points at nothing.\"\n"
                     "Say: \"But by now we have moved on, and talk only in general.\"\n"));
  REQUIRE(untilSaid(e, "b"));
  run(e, 0.3f);
  Rectangle a, b;
  REQUIRE(e.refBox("a", a));
  REQUIRE(e.refBox("b", b));
  CHECK(e.pointerOn() == "b");
  CHECK(apartFrom(e.pointerAt(), b) < 30);
  CHECK(apartFrom(e.pointerAt(), a) > 30);
  REQUIRE(until(e, "And that", 2.0f)); // a moment into a sentence that points at nothing, it has let go
  CHECK(e.pointerOn().empty());
}

TEST_CASE("a thing that arrives on a word is not pointed at, arriving was the pointing; a thing that changes on a word is; one of several that came together is") {
  initFonts();
  std::string start = "schema numberline prop=won range=[-2,5]\nmark a dot won=-1 label=\"first\"\nmark z dot won=0 label=\"second\"\n"
                      "Say: \"Two of them stand here to begin with, for a little while.\"\n"
                      "Say: \"Then, as we watch, something |x|happens over there, far to the right of it, and we go on talking for a while.\"\n";
  Engine one(live());
  REQUIRE(one.loadText(start + "@x mark n dot won=4 label=\"new\"\n"));
  REQUIRE(until(one, "Then, as", 2.6f));
  CHECK(one.arrived("n") >= 1);
  CHECK(one.pointerOn().empty()); // the dot used to go round what had only just appeared
  Engine moved(live());
  REQUIRE(moved.loadText(start + "@x mark a won=4\n"));
  REQUIRE(until(moved, "Then, as", 2.6f));
  CHECK(moved.pointerOn() == "a"); // what has stood and now changes: the hand goes where the chalk is
  Rectangle box;
  REQUIRE(moved.refBox("a", box));
  CHECK(apartFrom(moved.pointerAt(), box) < 30);
  Engine which(live()); // two things came in together as the sentence began: its word has to say which
  REQUIRE(which.loadText("mark p box label=\"alpha\"\nmark q box label=\"beta\"\nSay: \"Of these, [q]this one matters, and we will say why at some length now.\"\n"));
  REQUIRE(untilSaid(which, "q"));
  run(which, 0.3f);
  CHECK(which.pointerOn() == "q");
  Engine alone(live()); // one thing came in by itself as the sentence began: nothing to tell apart
  REQUIRE(alone.loadText("mark q box label=\"beta\"\nSay: \"Now [q]this one matters, and we will say why at some length now.\"\n"));
  REQUIRE(untilSaid(alone, "q"));
  run(alone, 0.3f);
  CHECK(alone.pointerOn().empty());
  Engine crowd(live());
  REQUIRE(crowd.loadText(start + "@x mark n1 dot won=3 label=\"\"\n@x mark n2 dot won=4 label=\"\"\n@x mark n3 dot won=5 label=\"\"\n"));
  REQUIRE(until(crowd, "Then, as", 2.6f));
  CHECK(crowd.pointerOn().empty()); // it is on none of them
}

TEST_CASE("the pointer rides along with a thing that moves") {
  initFonts();
  Engine e(live());
  REQUIRE(e.loadText("schema numberline prop=won range=[-2,5]\nmark g dot won=-1 label=\"a game\"\n"
                     "mark avg label won=-2 label=\"average\"\n"
                     "Say: \"Your [avg]average now |go|slides a long way over, and we keep talking about it while it goes and after.\"\n"
                     "@go morph avg.won -> 4 1s\n"));
  REQUIRE(untilSaid(e, "avg"));
  Rectangle before;
  REQUIRE(e.refBox("avg", before));
  run(e, 2.5f);
  Rectangle after;
  REQUIRE(e.refBox("avg", after));
  REQUIRE(after.x > before.x + 200);
  CHECK(e.pointerOn() == "avg");
  CHECK(apartFrom(e.pointerAt(), after) < 30);
}

TEST_CASE("the pointer's way is the thing's shape: along an arrow, under a long line of writing, a small loop in something big") {
  initFonts();
  Engine e(instant());
  played(e, "mark x1 box label=\"in\"\nmark h1 box label=\"out\"\nlink w arrow x1 -> h1 label=\"weight\"\n"
            "mark f tex tex=\"a_1 x_1 + a_2 x_2 + a_3 x_3 + a_4 x_4 + a_5 x_5 = b\"\n"
            "mark big card label=\"A long note\" text=\"with a good many words in it, on several lines, so that it is a big thing on the stage and not a small one, whatever the layout does with it\"\n");
  std::vector<Vector2> path;
  bool loop = true;
  REQUIRE(e.fingerPath("w", path, loop)); // a link: its own line, from where it leaves to where it lands
  CHECK(!loop);
  Rectangle from, to, box;
  REQUIRE(e.refBox("x1", from));
  REQUIRE(e.refBox("h1", to));
  CHECK(apartFrom(path.front(), from) < 12);
  CHECK(apartFrom(path.back(), to) < 12);
  REQUIRE(e.fingerPath("f", path, loop)); // a formula: run along underneath, as a finger goes under writing
  REQUIRE(e.refBox("f", box));
  CHECK(!loop);
  for (auto &p : path) CHECK(p.y > box.y + box.height);
  REQUIRE(e.fingerPath("x1", path, loop)); // something small: a loop that clears it
  CHECK(loop);
  for (auto &p : path) CHECK(apartFrom(p, from) > 0);
  REQUIRE(e.fingerPath("big", path, loop)); // something big that is its box (a card, a grid): gone round, whole
  REQUIRE(e.refBox("big", box));
  REQUIRE(box.width > 200);
  CHECK(loop);
  for (auto &p : path) CHECK(apartFrom(p, box) > 0);
  // a thing whose box is not its shape (a plane in space): a loop the size of a hand, in the middle of it
  Engine space(instant());
  played(space, "schema space x=[-3,3] y=[-3,3] z=[-2,3]\nmark P plane normal=[0,0,1] d=1 label=\"z = 1\"\n");
  REQUIRE(space.fingerPath("P", path, loop));
  REQUIRE(space.refBox("P", box));
  CHECK(loop);
  for (auto &p : path) {
    CHECK(std::fabs(p.x - (box.x + box.width / 2)) <= 90.5f);
    CHECK(std::fabs(p.y - (box.y + box.height / 2)) <= 64.5f);
  }
}

TEST_CASE("a thing a word sends away does not take the pointer; one a word brings back does") {
  initFonts();
  std::string start = "schema numberline prop=won range=[-2,5]\nmark a dot won=-1 label=\"first\"\nmark b dot won=4 label=\"second\"\n";
  Engine away(live()); // the hand does not go to what is being rubbed out (it circled a ghost for three seconds)
  REQUIRE(away.loadText(start + "Say: \"Look at [a]this one for now, and keep looking at it for a while.\"\n"
                                "Say: \"Then that other dot |x|goes away again, as quietly as it came, while we watch.\"\n@x hide b\n"));
  REQUIRE(until(away, "Then that", 3.0f));
  CHECK(away.pointerOn().empty());
  Engine back(live());
  REQUIRE(back.loadText(start + "hide b\nSay: \"Look at [a]this one for now, and keep looking at it for a while.\"\n"
                                "Say: \"Then that other dot |x|comes back again, right where it stood, while we watch.\"\n@x show b\n"));
  REQUIRE(until(back, "Then that", 3.0f));
  CHECK(back.pointerOn() == "b");
}

// ---- the pointer on the user's first lesson (2026-11-28, "completely off"): a shuffle of 1 to 8 in a grid, its
// count X in a formula, piles of dots. Each fault below is one that lesson showed.

// played until the pointer is on (or on its way to) the thing, or the scene is over
static bool untilPointerOn(Engine &e, const std::string &ref) {
  for (int i = 0; i < 60 * 60 && !e.finished(); i++) {
    e.update(1.f / 60);
    if (e.pointerOn() == ref) return true;
  }
  return false;
}

TEST_CASE("a grid is pointed at by its cells: the ones a word recolours, or the whole of it gone round, never its middle") {
  initFonts();
  Engine e(live());
  REQUIRE(e.loadText("mark M array cols=8 items=[1,2,3,4,5,6,7,8, 1,3,2,4,6,5,8,7] label=\"position (top), number standing there (bottom)\"\n"
                     "Say: \"A number is in its place when it matches the one above it: the |one|one sits under position one, "
                     "and then a good while later the |four|four sits under four.\"\n"
                     "@one mark M colors=[teal,-,-,-,-,-,-,-, teal,-,-,-,-,-,-,-]\n"
                     "@four mark M colors=[teal,-,-,teal,-,-,-,-, teal,-,-,teal,-,-,-,-]\n"));
  // "the one": the two cells that turned are column 1; the pointer circled cells 4 to 6, the middle of the grid
  REQUIRE(untilPointerOn(e, "M[:][0]"));
  run(e, 0.6f);
  Rectangle one, four, six;
  REQUIRE(e.refBox("M[:][0]", one));
  REQUIRE(e.refBox("M[:][3]", four));
  REQUIRE(e.refBox("M[:][5]", six));
  CHECK(apartFrom(e.pointerAt(), one) < 25);
  CHECK(apartFrom(e.pointerAt(), six) > 60);
  REQUIRE(untilPointerOn(e, "M[:][3]")); // "the four": only the cells that changed now, not the ones already teal
  run(e, 0.6f);
  CHECK(apartFrom(e.pointerAt(), four) < 25);
  // the grid as a whole ("this grid"): round all of its cells, outside them
  std::vector<Vector2> path;
  bool loop = false;
  REQUIRE(e.fingerPath("M", path, loop));
  CHECK(loop);
  Rectangle first, last;
  REQUIRE(e.refBox("M[0]", first));
  REQUIRE(e.refBox("M[15]", last));
  float left = 1e9f, right = -1e9f;
  for (auto &p : path) {
    left = std::min(left, p.x);
    right = std::max(right, p.x);
    CHECK((apartFrom(p, first) > 0 && apartFrom(p, last) > 0));
  }
  CHECK(left < first.x);
  CHECK(right > last.x + last.width);
}

TEST_CASE("a name said in passing does not take the pointer; one said of a thing that is new with the sentence does, and X is the X") {
  initFonts();
  std::string scene = "schema numberline prop=X range=[0,8] bin=1\nmark f tex tex=\"X = 1\"\n"
                      "Say: \"For this ordering the count, which we call X, comes out as one of them.\"\n"
                      "mark s0 dot shuffle X=3 label=\"\"\nmark s1 dot shuffle X=1 label=\"\"\nmark s2 dot shuffle X=1 label=\"\"\n"
                      "Say: \"So X changes every shuffle, and here are three of them piled up by its value, as dots on the line.\"\n";
  Engine e(live());
  timed(e, scene);
  // the formula arrived with the first sentence: "X" is the voice on it, and it is the letter that is pointed at
  REQUIRE(untilSaid(e, "f"));
  run(e, 0.5f);
  Rectangle letter, value;
  REQUIRE(e.refBox("f[~x@0]", letter));
  REQUIRE(e.refBox("f[#1@0]", value));
  CHECK(baseOf(e.pointerOn()) == "f");
  CHECK(apartFrom(e.pointerAt(), letter) < 22);
  CHECK(apartFrom(e.pointerAt(), value) > apartFrom(e.pointerAt(), letter));
  // in the second it has stood there, and the voice is on the dots: the pointer sat on the formula for 18 s
  bool marked = false;
  REQUIRE(until(e, "So X changes", 0.1f));
  for (int i = 0; i < 60 * 30 && !e.sayingNow().empty(); i++) {
    e.update(1.f / 60);
    if (!e.pulsing("f").empty()) marked = true;
    if (e.sayingFor() > 1.6f) CHECK(e.pointerOn().empty());
  }
  CHECK(marked); // the name still gets its quiet line
}

TEST_CASE("a formula part a sentence points at is a part: it is not linted as an unknown colour") {
  // the tutor writes \\textcolor{win}{...} so that [rules[win]] can point at it; the check failed on "neither a thing
  // on stage, a part an annotation points at, nor a color name"
  Engine e(instant());
  played(e, "mark rules tex tex=\"\\textcolor{win}{a + b} + \\textcolor{lose}{c}\"\n"
            "Say: \"The [rules[win]]first two win, and [rules[lose]]the last one loses.\"\n");
  CHECK(!hasLint(e, "textcolor{win}"));
  CHECK(!hasLint(e, "textcolor{lose}"));
  Engine bad(instant());
  played(bad, "mark rules tex tex=\"\\textcolor{nowhere}{a + b}\"\nSay: \"Nothing points at it.\"\n");
  CHECK(hasLint(bad, "textcolor{nowhere}")); // a part nobody points at is still a slip
}

TEST_CASE("cells a word recolours are new, the array is not: a count said then is not the cell that holds that number") {
  initFonts();
  // from the first lesson written with the pointing habit: "Those two are home, so X is two" sent the pointer to the
  // cell holding a 2, because the cue had just recoloured two other cells of that array
  Engine e(live());
  REQUIRE(e.loadText("mark p array items=[1,3,2,4,6,5,8,7] label=\"number that landed there\"\n"
                     "Say: \"Here is [p]the ordering they give us, all eight of its numbers in a row.\"\n"
                     "Say: \"The first and the fourth are |fix|home in it, and so the count we are after is two.\"\n"
                     "@fix mark p colors=[teal,-,-,teal,-,-,-,-]\n"));
  REQUIRE(until(e, "The first and", 0.1f));
  bool onTheTwo = false;
  for (int i = 0; i < 60 * 30 && !e.sayingNow().empty(); i++) {
    e.update(1.f / 60);
    if (e.pointerOn() == "p[2]") onTheTwo = true;
  }
  CHECK(!onTheTwo);
}

TEST_CASE("the pointer lets go a moment after the sentence it was sent in, though the same spoken block goes on") {
  initFonts();
  Engine e(live());
  REQUIRE(e.loadText("mark a box label=\"alpha\"\nmark b box label=\"beta\"\n"
                     "Say: \"Look at [a]alpha now. And then we go on for a good long while about nothing on the stage at all, on and on and on.\"\n"));
  REQUIRE(untilSaid(e, "a"));
  run(e, 0.4f);
  CHECK(e.pointerOn() == "a");
  run(e, 2.5f); // it stayed under a formula through fifteen seconds about something else
  CHECK(!e.sayingNow().empty());
  CHECK(e.pointerOn().empty());
}

TEST_CASE("when a crowd of new things arrives elsewhere, the pointer lets go of what it was on at once") {
  initFonts();
  Engine e(live());
  REQUIRE(e.loadText("schema numberline prop=won range=[-2,5]\nmark a dot won=-1 label=\"first\"\n"
                     "Say: \"One of them stands here to begin with, for a little while.\"\n"
                     "Say: \"Look at [a]this one while more of them |x|land over there, far to the right of it, and we keep on talking.\"\n"
                     "@x mark n1 dot won=3 label=\"\"\n@x mark n2 dot won=4 label=\"\"\n@x mark n3 dot won=5 label=\"\"\n"));
  REQUIRE(untilSaid(e, "a"));
  CHECK(e.pointerOn() == "a");
  for (int i = 0; i < 60 * 10 && e.pointerOn() == "a"; i++) e.update(1.f / 60);
  CHECK(e.pointerOn().empty());
  CHECK(!e.sayingNow().empty()); // the sentence is not over: it was the crowd that took the voice away
}

TEST_CASE("a pointer at a cell of a grid, or at one of its columns, is a pointer: it is not left in the sentence as words") {
  initFonts();
  // the tutor was taught to write [M[1][0]]one; the parser read one bracket inside, and "[M[1][0]]one" stood in the
  // subtitle and was spoken
  Engine e(live());
  REQUIRE(e.loadText("mark M array cols=2 items=[1,2,3,4] label=\"grid\"\n"
                     "Say: \"Look at [M[0][1]]this one first, and then at [M[:][0]]this column, for a good while longer yet.\"\n"));
  for (auto &line : e.spokenLines()) CHECK(line.find('[') == std::string::npos);
  REQUIRE(untilPointerOn(e, "M[0][1]"));
  REQUIRE(untilPointerOn(e, "M[:][0]"));
}

TEST_CASE("a pile is pointed at by the name its things share, and a group by its own: the pointer goes round them all") {
  initFonts();
  Engine e(live());
  REQUIRE(e.loadText("schema numberline prop=won range=[-2,5] bin=1\nmark g1 dot game won=-1 label=\"\"\n"
                     "mark g2 dot game won=-1 label=\"\"\nmark g3 dot game won=4 label=\"\"\n"
                     "Say: \"Three dots stand on the line, for a little while.\"\n" // they have stood: a pile that has just arrived is not pointed at
                     "Say: \"Here are [game]these games, each one a dot on the line, and we look at them for a good while.\"\n"));
  REQUIRE(untilPointerOn(e, "game")); // "these games" had nothing to be pointed at by: the pointer stayed away
  run(e, 0.8f);
  std::vector<Vector2> path;
  bool loop = false;
  REQUIRE(e.fingerPath("game", path, loop));
  CHECK(loop);
  Rectangle first, last;
  REQUIRE(e.refBox("g1", first));
  REQUIRE(e.refBox("g3", last));
  float left = 1e9f, right = -1e9f;
  for (auto &p : path) {
    left = std::min(left, p.x);
    right = std::max(right, p.x);
    CHECK((apartFrom(p, first) > 0 && apartFrom(p, last) > 0));
  }
  CHECK(left < first.x);
  CHECK(right > last.x + last.width);
  Engine g(instant());
  played(g, "mark a box label=\"one\"\nmark b box label=\"two\"\nmark c box label=\"apart\"\ngroup pair part-of=[a,b] label=\"a pair\"\n");
  REQUIRE(g.fingerPath("pair", path, loop));
  Rectangle a, b;
  REQUIRE(g.refBox("a", a));
  REQUIRE(g.refBox("b", b));
  for (auto &p : path) CHECK((apartFrom(p, a) > 0 && apartFrom(p, b) > 0));
}

TEST_CASE("a guess keeps to the thing the voice is on: reading a formula, b is the formula's b") {
  initFonts();
  // from a real lesson: the voice read A^T(b - Ax) aloud, and "b" was sent to the arrow named b, half a stage away
  std::string scene = "schema axes x=[-1,7] y=[-1,4]\nmark b vector x=0 y=0 dx=6 dy=1 label=\"b = (6, 1)\"\n"
                      "mark f tex tex=\"A^{\\top}(b - A x) = 0\"\nSay: \"Here A x is what the line gives, so A transpose, times b minus A x, equals zero.\"\n";
  Engine e(live());
  timed(e, scene);
  bool formula = false, arrow = false;
  for (int i = 0; i < 60 * 30 && !e.finished(); i++) {
    e.update(1.f / 60);
    if (e.pulsing("f").find("~b") != std::string::npos) formula = true;
    if (!e.pulsing("b").empty()) arrow = true;
  }
  CHECK(formula);
  CHECK(!arrow);
  // said with nothing being read, the name is still the arrow's
  Engine alone(instant());
  played(alone, "schema axes x=[-1,7] y=[-1,4]\nmark b vector x=0 y=0 dx=6 dy=1 label=\"b = (6, 1)\"\nSay: \"This arrow is b, the data.\"\n");
  CHECK(alone.pointingReport().find("1 pointed ahead") != std::string::npos);
}

TEST_CASE("a guess is not made from a digit or a letter buried in a label's words") {
  auto pointers = [](const std::string &scene) {
    Engine e(instant());
    played(e, scene);
    return e.pointingReport();
  };
  // "two left", "below zero": a small number said in passing is not the 2 of "Step 2" or the 0 of "both > 0"
  CHECK(pointers("mark s card label=\"Step 2: an analogy\"\nSay: \"Then two are left for the middle.\"\n").find("0 pointed ahead") != std::string::npos);
  CHECK(pointers("mark k card label=\"both > 0\"\nSay: \"Its height drops below zero.\"\n").find("0 pointed ahead") != std::string::npos);
  // a number that says something is still found in a label
  CHECK(pointers("mark d card label=\"16 digits of a double\"\nSay: \"A double holds about sixteen of them.\"\n").find("1 pointed ahead") != std::string::npos);
  // a letter names a thing from the label's name, not from what the label goes on to say
  CHECK(pointers("schema axes x=[0,3] y=[0,7]\nmark L path fn={6-3*x} label=\"y = c + d·t\"\nSay: \"Every c you could pick is here.\"\n").find("0 pointed ahead") != std::string::npos);
  CHECK(pointers("schema axes x=[0,3] y=[0,7]\nmark L path fn={6-3*x} label=\"y = c + d·t\"\nSay: \"Here y is the height.\"\n").find("1 pointed ahead") != std::string::npos);
}

// ---- the frame in a pane: the app shows the stage beside its interface, at whatever size the window leaves it

TEST_CASE("the frame fits a pane of any size, and the pointer is read back through the same transform") {
  rm::fitFrame(640, 415, 1280, 830); // half size, same shape
  CHECK(rm::frameScale() == doctest::Approx(0.5f));
  Vector2 c = rm::inFrame({320, 207.5f});
  CHECK(c.x == doctest::Approx(640));
  CHECK(c.y == doctest::Approx(415));

  rm::fitFrame(1000, 415, 1280, 830); // a wider pane: the frame is centred, bars left and right
  CHECK(rm::frameScale() == doctest::Approx(0.5f));
  Vector2 corner = rm::inFrame({180, 0});
  CHECK(corner.x == doctest::Approx(0));
  CHECK(corner.y == doctest::Approx(0));
  Vector2 far = rm::inFrame({820, 415});
  CHECK(far.x == doctest::Approx(1280));
  CHECK(far.y == doctest::Approx(830));

  rm::fitFrame(1280, 830, 1280, 830); // its own size: nothing changes, as everywhere outside the app
  CHECK(rm::frameScale() == 1);
  Vector2 same = rm::inFrame({77, 99});
  CHECK(same.x == 77);
  CHECK(same.y == 99);
}

// ---- the stage's colours are a theme's: a whole look, read from a few lines; Slate is what is built in

TEST_CASE("a part's name and a tool it leans on are the player's: the stage, the readback and the lints do not change") {
  const std::string scene = "title \"How do two lists become one number?\"\nmark a array items=[1,2,3] label=\"a\"\n"
                            "Say: Multiply them pair by pair, and add.\nmark s tex=\"1\\cdot 4 + 2\\cdot 5 = 14\"\n";
  const std::string told = "part \"Pair by pair\"\n" + scene + "tool \"The dot product\"\nanswer \"It gets bigger\"\n";
  Engine plain(instant()), about(instant());
  played(plain, scene);
  played(about, told);
  CHECK(about.readback(false) == plain.readback(false));
  CHECK(about.readback(false).find("Pair by pair") == std::string::npos);
  CHECK(about.lintMessages() == plain.lintMessages());
}

TEST_CASE("a theme sets every colour of the stage, and a thing's colour follows it without being made again") {
  auto is = [](Color c, int r, int g, int b) { return c.r == r && c.g == g && c.b == b && c.a == 255; };
  CHECK(is(rm::col::bg, 22, 27, 38)); // Slate, with nothing asked for
  CHECK(rm::categoricalCount() == 10);
  Engine e(instant());
  played(e, "mark a box cat label=\"a\"\nmark b box dog label=\"b\"\nmark c box cat label=\"c\"\n");
  CHECK(is(e.colorFor("a"), 167, 176, 252)); // the first kind of thing is blue
  CHECK(is(e.colorFor("b"), 231, 147, 29));  // the second orange

  rm::Theme t;
  std::string err;
  const std::string look = "# a look in two versions\nname Paper\nink #1F1B16\n[day]\nground #F4EFE4\nhues #023E70 #C10746 #2F8573\nred #C10746\n"
                           "[night]\nground #1C1915\nink #EDE6D6\naccent #F2C230\nhues #8FB8F0 #E9407B\n";
  REQUIRE(rm::readTheme(look, false, t, err));
  CHECK(is(t.bg, 0xF4, 0xEF, 0xE4));
  CHECK(is(t.fg, 0x1F, 0x1B, 0x16)); // what stands before both versions belongs to both
  CHECK(t.count == 3);
  CHECK(is(t.band, 0xF4, 0xEF, 0xE4));     // left out: the caption band is the ground, one surface
  CHECK(is(t.accent, 0x02, 0x3E, 0x70));   // left out: the first hue
  CHECK(is(t.named[3], 0xC1, 0x07, 0x46)); // "red" as the theme gives it
  CHECK(is(t.named[0], 0x02, 0x3E, 0x70)); // "blue", not given: the theme's own hue nearest to what blue means
  CHECK(is(t.named[2], 0x2F, 0x85, 0x73)); // and "green"
  CHECK(is(t.bad, 0xC1, 0x07, 0x46));      // a cross is the theme's red
  rm::setTheme(t);
  CHECK(is(rm::col::bg, 0xF4, 0xEF, 0xE4));
  CHECK(rm::categoricalCount() == 3);
  CHECK(is(e.colorFor("a"), 0x02, 0x3E, 0x70)); // the same thing, the new look's first hue
  CHECK(is(e.colorFor("b"), 0xC1, 0x07, 0x46));
  CHECK(sameColor(e.colorFor("a"), e.colorFor("c")));
  Color named;
  CHECK(rm::colorByName("red", named));
  CHECK(is(named, 0xC1, 0x07, 0x46)); // a script's "red" is the look's red

  REQUIRE(rm::readTheme(look, true, t, err)); // the night version of the same look
  CHECK(is(t.bg, 0x1C, 0x19, 0x15));
  CHECK(is(t.fg, 0xED, 0xE6, 0xD6));
  CHECK(t.count == 2);
  CHECK(is(t.accent, 0xF2, 0xC2, 0x30));
  REQUIRE(rm::readTheme("ground #101010\nink #F0F0F0\nhues #3F86F0\n", true, t, err)); // one version: that one, whichever is asked for
  CHECK(is(t.bg, 0x10, 0x10, 0x10));

  // a look that gives the ten names has them given out in one order, whatever order it wrote them in
  REQUIRE(rm::readTheme("ground #101010\nink #F0F0F0\nlime #0A0A0A\nbrown #090909\npink #080808\nteal #070707\npurple #060606\n"
                        "yellow #050505\nred #040404\ngreen #030303\norange #020202\nblue #010101\n", true, t, err));
  CHECK(t.count == 10);
  const int given[10] = {1, 2, 7, 4, 6, 8, 3, 10, 5, 9}; // blue, orange, teal, red, purple, pink, green, lime, yellow, brown
  for (int i = 0; i < 10; i++) CHECK(is(t.hues[i], given[i], given[i], given[i]));
  CHECK(is(t.accent, 1, 1, 1)); // left out: the first hue

  CHECK_FALSE(rm::readTheme("ground #101010\nink #F0F0F0\n", false, t, err)); // no hues
  CHECK_FALSE(rm::readTheme("ground #101010\nink #F0F0F0\nblue #010101\nred #040404\n", false, t, err)); // nor all ten names
  CHECK_FALSE(rm::readTheme("ground #101010\nink #F0F0F0\nhues #3F86F0\ngrund #000000\n", false, t, err));
  CHECK(err.find("line 4") != std::string::npos); // a key spelt wrong is said, with its line
  CHECK_FALSE(rm::readTheme("ground 101010\nink #F0F0F0\nhues #3F86F0\n", false, t, err));
  CHECK_FALSE(rm::readTheme("ground #101010\nink #F0F0F0\nhues #3F86F0 #12\n", false, t, err));

  rm::setTheme(rm::Theme{}); // Slate again, for whatever runs next
  CHECK(is(rm::col::bg, 22, 27, 38));
  CHECK(is(rm::col::accent, 240, 204, 92));
  CHECK(is(rm::col::band, 15, 18, 26));
  CHECK(is(e.colorFor("a"), 167, 176, 252));
}

// ---- the learner's hand on the picture (2026-12-06): a hover names a thing, a click asks about it (touch.cpp)

// the hand held at a place in the frame for some seconds, the lesson playing on (or standing, when it is paused)
static void hand(Engine &e, Vector2 p, float seconds, bool down = false) {
  for (int i = 0; i < (int)std::lround(seconds * 60); i++) { e.touch(p, down, 1.f / 60); e.update(1.f / 60); }
}
static Vector2 spotOf(Engine &e, const std::string &ref) {
  Vector2 p{0, 0};
  REQUIRE(e.touchSpot(ref, p));
  return p;
}
static void click(Engine &e, Vector2 p) {
  hand(e, p, 0.1f, true);
  hand(e, p, 0.05f);
}
static Engine &atHand(Engine &e, const std::string &text) { // a stage with someone at it, its things arrived
  initFonts();
  e.touchable(true);
  REQUIRE(e.loadText(text));
  run(e, 2);
  hand(e, {3, 3}, 0.1f); // the pointer is seen once, in a corner
  return e;
}

TEST_CASE("the pointer resting on a thing names it in the stage's own words; a pass over it names nothing") {
  Engine e(live());
  atHand(e, "schema plane x=[-4,4] y=[-3,3]\nmark u vector x=3 y=1 label=\"u\"\nmark w vector x=-2 y=2\n");
  Vector2 onU = spotOf(e, "u"), nowhere{640, 640};
  hand(e, onU, 0.1f);
  CHECK(e.touching().empty()); // a pass over it: nothing yet
  hand(e, onU, 0.5f);
  CHECK(e.touching() == "u");
  CHECK(e.touchName("u") == "u");
  CHECK(e.touchWhat("u") == "a vector");
  CHECK(e.touchName("w") == "W"); // no label: the name the stage draws on it
  hand(e, nowhere, 0.5f);
  CHECK(e.touching().empty()); // off it: the tag goes
  CHECK(e.pinned().empty());   // and a hover pins nothing
}

TEST_CASE("of the things under the pointer the most particular is named: a dot on its curve, a cell of its array, a link over the box it crosses") {
  Engine e(live());
  atHand(e, "schema plane x=[-1,3] y=[-1,5]\nmark f path fn={x^2} label=\"f\"\nmark p dot x=1 y=1 label=\"P\"\n");
  Rectangle pBox;
  REQUIRE(e.refBox("p", pBox));
  Vector2 onP = spotOf(e, "p");
  CHECK(e.thingAt({pBox.x + pBox.width / 2, pBox.y + pBox.height / 2}, 12) == "p"); // not the curve it rides
  hand(e, onP, 0.5f);
  CHECK(e.touching() == "p");
  CHECK(e.touchWhat("p") == "a point");
  CHECK(e.touchWhat("f") == "a curve");

  Engine a(live());
  atHand(a, "mark nums array items=[4,8,15,16] label=\"numbers\"\nmark x box label=\"left\"\nmark y box label=\"right\"\nlink xy x -> y\n");
  hand(a, spotOf(a, "nums[2]"), 0.5f);
  CHECK(a.touching() == "nums[2]");
  CHECK(a.touchName("nums[2]") == "numbers");
  CHECK(a.touchWhat("nums[2]") == "cell 3");
  hand(a, spotOf(a, "xy"), 0.5f);
  CHECK(a.touching() == "xy");
  CHECK(a.touchWhat("xy") == "an arrow from left to right");
}

TEST_CASE("a hover finds what the script ties to a thing, both ways, and nothing else") {
  Engine e(live());
  atHand(e, "mark a box label=\"alpha\"\nmark b box label=\"beta\"\nmark c box label=\"gamma\"\nlink ab a -> b\nmark note brace of=a label=\"the first\"\n");
  auto has = [](const std::vector<std::string> &v, const std::string &s) { return std::find(v.begin(), v.end(), s) != v.end(); };
  auto ofA = e.relatedTo("a");
  CHECK(has(ofA, "ab"));   // the link at it
  CHECK(has(ofA, "b"));    // and the thing at the link's other end
  CHECK(has(ofA, "note")); // what is written of it
  CHECK(!has(ofA, "c"));
  CHECK(e.relatedTo("c").empty());
  auto ofLink = e.relatedTo("ab");
  CHECK(has(ofLink, "a"));
  CHECK(has(ofLink, "b"));
}

TEST_CASE("a hover does not outline what the script tied to a thing and has since hidden") {
  // a learner hovering a formula saw two empty boxes beside it: the braces under two of its parts, hidden a
  // sentence before, each still outlined where it had stood
  Engine e(live());
  atHand(e, "mark f tex tex=\"\\textcolor{ways}{a} + \\textcolor{each}{b}\"\nmark w1 brace of=f[each] label=\"one\"\nmark w2 brace of=f[ways] label=\"two\"\nmark g box label=\"gamma\"\nlink fg f -> g\n");
  auto has = [](const std::vector<std::string> &v, const std::string &s) { return std::find(v.begin(), v.end(), s) != v.end(); };
  CHECK(has(e.relatedTo("f"), "w1")); // while they stand, they are outlined with it
  CHECK(has(e.relatedTo("f"), "w2"));
  e.appendText("hide w1\nhide w2\n");
  run(e, 1.5f);
  auto ofF = e.relatedTo("f");
  CHECK(!has(ofF, "w1"));
  CHECK(!has(ofF, "w2"));
  CHECK(has(ofF, "g")); // what still stands is still its relation
  e.appendText("show w1\n");
  run(e, 1.5f);
  CHECK(has(e.relatedTo("f"), "w1")); // and a thing shown again is outlined again
}

TEST_CASE("relations: a hover shows what a thing was built from and what was built on it; a learner's number reaches what is built on its thing") {
  Engine e(live());
  atHand(e, std::string(kThree) + "mark k param value=6 min=1 max=8 set=learner label=\"k\"\nmark A dot x={k} y=0\n"
                                  "link oa line O -- A\nmark M dot between=[O,A] label=\"M\"\nmark r line from=B through=M\n");
  auto has = [](const std::vector<std::string> &v, const std::string &s) { return std::find(v.begin(), v.end(), s) != v.end(); };
  auto ofM = e.relatedTo("M");
  CHECK(has(ofM, "O"));
  CHECK(has(ofM, "A"));
  CHECK(has(ofM, "r")); // the ray drawn through it
  CHECK(has(e.relatedTo("A"), "M"));
  CHECK(e.sliderOf("M") == "k"); // M lies between O and A, and A is drawn from k
  CHECK(e.sliderOf("r") == "k"); // ...and the ray is drawn through M
  CHECK(e.sliderOf("B").empty());
}

TEST_CASE("a click asks about a thing only where a lesson is: it pins it, the voice ends its phrase, and a click on nothing lets go") {
  Engine e(live());
  atHand(e, "mark a box label=\"alpha\"\nmark b box label=\"beta\"\n"
            "Say: \"Here we have two boxes standing side by side, and after that comma the sentence goes on for a good long while yet about nothing much.\"\n");
  Vector2 onA = spotOf(e, "a"), nowhere{640, 640};
  hand(e, onA, 0.4f);
  click(e, onA);
  CHECK(e.pinned().empty()); // no lesson to ask in (a stage played by hand): a click asks nothing
  CHECK(!e.paused());

  REQUIRE(e.touchLine("#!touch on"));
  REQUIRE(until(e, "Here we have", 0.5f));
  click(e, onA);
  CHECK(e.pinned() == "a");
  CHECK(!e.paused()); // mid-phrase: the voice is not cut off
  float clickedAt = e.sayingFor();
  for (int i = 0; i < 60 * 8 && !e.paused(); i++) hand(e, onA, 1.f / 60);
  REQUIRE(e.paused());
  CHECK(e.sayingFor() > clickedAt + 0.3f); // it went on to the comma
  CHECK(e.sayingFor() < clickedAt + 2.6f); // and not past it
  CHECK(e.sayingNow().find("Here we have") != std::string::npos);
  CHECK(e.touching() == "a"); // the tag stays on what is pinned, wherever the pointer goes
  hand(e, nowhere, 0.5f);
  CHECK(e.touching() == "a");

  click(e, nowhere); // let go: on with the lesson
  CHECK(e.pinned().empty());
  CHECK(!e.paused());

  click(e, onA); // pinned again, then the player's Play: the hand has let go
  hand(e, onA, 3);
  REQUIRE(e.paused());
  REQUIRE(e.playerLine("#!play"));
  CHECK(e.pinned().empty());
  CHECK(!e.paused());
}

TEST_CASE("the hand is not ink: nothing for the checker or the readback, none on an instant engine, gone with the stage") {
  Engine e(live());
  atHand(e, "mark a box label=\"alpha\"\nmark b box label=\"beta\"\n");
  size_t ink = e.picture().ink.size();
  std::string before = e.readback(false);
  REQUIRE(e.touchLine("#!touch on"));
  Vector2 onA = spotOf(e, "a");
  hand(e, onA, 0.5f);
  click(e, onA);
  hand(e, onA, 0.5f);
  REQUIRE(e.pinned() == "a");
  CHECK(e.picture().ink.size() == ink);
  CHECK(e.readback(false) == before);
  REQUIRE(e.loadText("mark z box label=\"zeta\"\n")); // another scene: what was pinned is gone
  CHECK(e.pinned().empty());
  CHECK(e.touching().empty());

  Engine still(instant());
  still.touchable(true);
  played(still, "mark a box label=\"alpha\"\n");
  Vector2 p{0, 0};
  REQUIRE(still.touchSpot("a", p));
  for (int i = 0; i < 60; i++) still.touch(i ? p : Vector2{3, 3}, false, 1.f / 60);
  CHECK(still.touching().empty());
}

// ---- the moment of a part (2026-12-06): `stress x`, and what the engine does with it

struct Moment { float gap = -1, lowest = 1; double midway = 0; std::string during, inBeat, after; };

TEST_CASE("stress gives a part's one moment room: the rest steps back, the change runs at half speed, the stage holds a beat, and all returns") {
  initFonts();
  const std::string scene = "mark d bar v=1 label=\"d\"\nmark o box label=\"other\"\nSay: \"Here they are, for a little while.\"\n";
  const std::string moment = "Say: \"And now, after all of that, it |go|grows.\"\n@go morph d.v -> 5 1.6s\nSay: \"Two.\"\n";
  auto second = [&](const std::string &text) { // the scene's second sentence, and the way to its third
    Engine e(live());
    REQUIRE(e.loadText(text));
    REQUIRE(until(e, "And now", 0.05f));
    Moment m;
    float end = -1;
    while (!e.sayingNow().empty() && !e.finished()) {
      e.update(1.f / 60);
      m.during = e.stressOn();
      m.lowest = std::min(m.lowest, e.litOf("o"));
    }
    end = e.time();
    e.member("d", "v", m.midway);
    for (int i = 0; i < 60 * 30 && e.sayingNow().empty() && !e.finished(); i++) {
      e.update(1.f / 60);
      if (e.time() - end > 0.3f && m.inBeat.empty()) m.inBeat = e.stressOn().empty() ? "-" : e.stressOn();
    }
    m.gap = e.time() - end;
    m.after = e.stressOn();
    run(e, 0.6f);
    CHECK(e.litOf("o") > 0.9f); // everything is back
    return m;
  };
  Moment plain = second(scene + moment), stressed = second(scene + "stress d\n" + moment);
  CHECK(plain.during.empty());
  CHECK(stressed.during == "d");
  CHECK(stressed.lowest < 0.5f);          // the rest stepped back while it was said
  CHECK(plain.lowest > 0.9f);
  CHECK(stressed.midway < plain.midway - 0.5); // at the sentence's end the bar has grown less far: it runs at half speed
  CHECK(stressed.inBeat == "d");           // the moment outlasts its sentence
  CHECK(stressed.gap >= plain.gap + 1.0f); // by the change's slower end and a beat of stillness
  CHECK(stressed.gap <= 8.5f);
  CHECK(stressed.after.empty());           // and is over when the next sentence starts
}

TEST_CASE("a part has one moment: a second stress is a focus and a lint, and the next part has its own") {
  initFonts();
  const std::string two = "part \"One\"\nmark d bar v=1 label=\"d\"\nmark o box label=\"other\"\nSay: \"Here they are.\"\n"
                          "stress d\nSay: \"First it |a|grows.\"\n@a morph d.v -> 3 0.4s\n"
                          "stress o\nSay: \"Then we look at the other one for a while.\"\nSay: \"And on.\"\n";
  Engine e(live());
  REQUIRE(e.loadText(two));
  REQUIRE(until(e, "Then we look", 0.5f));
  CHECK(e.stressOn().empty());      // it is a focus: the other things step back
  CHECK(e.litOf("d") < 0.6f);
  float end = -1;
  while (!e.sayingNow().empty()) e.update(1.f / 60);
  end = e.time();
  for (int i = 0; i < 600 && e.sayingNow().empty(); i++) e.update(1.f / 60);
  CHECK(e.time() - end < 0.5f);     // and no beat is held for it
  runOut(e);
  CHECK(hasLint(e, "already has its moment"));
  Engine next(live());
  REQUIRE(next.loadText(two + "part \"Two\"\nstress o\nSay: \"A new part, and here is what it turns on.\"\n"));
  REQUIRE(until(next, "A new part", 0.4f));
  CHECK(next.stressOn() == "o");
  Engine inst(instant()); // read, checked and decodable like any line; an instant engine holds nothing
  played(inst, two);
  CHECK(inst.stressOn().empty());
  CHECK(inst.finished());
  Engine bad(instant());
  played(bad, "mark a box\nstress nothere\nSay: \"One.\"\n");
  CHECK(hasLint(bad, "stress:"));
  Engine none(instant());
  CHECK(!none.loadText("mark a box\nstress\n")); // it needs its thing
}

TEST_CASE("the moment of a thing drawn from a number: the number's change runs slowly too, and a stressed number lights what is drawn from it") {
  initFonts();
  const std::string scene = "schema plane x=[0,10] y=[0,6]\nmark t param value=0\nmark ball circle x={1 + 2*t} y=3 r=0.3 label=\"ball\"\n"
                            "mark rider label text=\"here\" at=ball\nmark wall rect x=9 y=3 w=0.4 h=4 label=\"wall\"\nSay: \"A ball and a wall, for a little while.\"\n";
  const std::string moment = "Say: \"And now, after all of that, it |go|rolls.\"\n@go morph t.value -> 3 1.6s ease=linear\nSay: \"Two.\"\n";
  auto atEnd = [&](const std::string &text, float &wall, float &rider) { // the clock when the sentence is over, and how lit the others were
    Engine e(live());
    REQUIRE(e.loadText(text));
    REQUIRE(until(e, "And now", 0.05f));
    wall = rider = 1;
    while (!e.sayingNow().empty() && !e.finished()) {
      e.update(1.f / 60);
      wall = std::min(wall, e.litOf("wall"));
      rider = std::min(rider, e.litOf("rider"));
    }
    double t = 0;
    e.member("t", "value", t);
    runOut(e);
    return t;
  };
  float wall, rider;
  double plain = atEnd(scene + moment, wall, rider);
  double onBall = atEnd(scene + "stress ball\n" + moment, wall, rider);
  CHECK(onBall < plain - 0.3);  // the ball is drawn from the clock: the clock's run is part of the ball's moment
  CHECK(wall < 0.5f);           // the wall is not: it steps back
  double onClock = atEnd(scene + "stress t\n" + moment, wall, rider);
  CHECK(onClock < plain - 0.3); // stressed itself, the clock is slow
  CHECK(wall < 0.5f);           // a number has no ink: what is drawn from it is the picture of it,
  CHECK(rider > 0.9f);          // the ball and what sits on the ball
  Engine e(live());
  REQUIRE(e.loadText(scene + "stress t\n" + moment));
  REQUIRE(until(e, "And now", 0.6f));
  CHECK(e.litOf("ball") > 0.9f);
  // what follows the stressed thing is part of its moment: a score read off a guess that slides
  Engine g(live());
  REQUIRE(g.loadText("mark a box v=1 label=\"guess\"\nmark score label value={(3 - a.v)^2} label=\"how wrong\"\nmark o box label=\"other\"\n"
                     "Say: \"Here they are.\"\nstress a\nSay: \"Now the guess slides, and we watch for a while.\"\n"));
  REQUIRE(until(g, "Now the guess", 0.6f));
  CHECK(g.litOf("score") > 0.9f);
  CHECK(g.litOf("o") < 0.5f);
  // and so is what the same number moves along with it: the point a secant is drawn through
  Engine sec(live());
  REQUIRE(sec.loadText("schema axes x=[-0.5,3] y=[-1,9]\nmark f path fn={x^2} label=\"f\"\nmark h param value=1.5\nmark p dot x=1 y=1 label=\"P\"\n"
                       "mark q dot x={1+h} y={(1+h)^2} label=\"Q\"\nmark s line x1=1 y1=1 x2={1+h} y2={(1+h)^2} extend=1 label=\"secant\"\n"
                       "Say: \"Two points and a line.\"\nstress s\nSay: \"Now one of them slides for a good long while.\"\n"));
  REQUIRE(until(sec, "Now one of them", 0.6f));
  CHECK(sec.litOf("q") > 0.9f);
  CHECK(sec.litOf("p") < 0.5f);
}

// ---- the learner's hand moves things (2026-12-06): a number by the thing drawn from it, a 3D view, a closer look (hand.cpp)

// a press at `from` that moves to `to` over some seconds and lets go; `mid` is asked while it is still down
static void dragHand(Engine &e, Vector2 from, Vector2 to, float seconds = 0.5f, const std::function<void()> &mid = nullptr) {
  hand(e, from, 0.1f);
  hand(e, from, 0.05f, true);
  int n = (int)std::lround(seconds * 60);
  for (int i = 1; i <= n; i++) {
    float k = (float)i / n;
    Vector2 p{from.x + (to.x - from.x) * k, from.y + (to.y - from.y) * k};
    e.touch(p, true, 1.f / 60);
    e.update(1.f / 60);
  }
  if (mid) mid();
  hand(e, to, 0.1f);
}
static double valueOf(Engine &e, const std::string &id, const std::string &prop = "value") {
  double v = 0;
  e.member(id, prop, v);
  return v;
}

TEST_CASE("a thing drawn from a number the learner may set is moved by hand, and only such a thing") {
  const std::string scene = "schema plane x=[0,10] y=[0,6]\nmark k param value=2 range=[0,8] label=\"distance\" set=learner\n"
                            "mark fixed param value=1\nmark ball circle x={1 + k} y=3 r=0.3 label=\"ball\"\n"
                            "mark wall rect x={8.5 + fixed} y=3 w=0.3 h=4 label=\"wall\"\nSay: \"A ball and a wall.\"\n";
  Engine e(live());
  atHand(e, scene);
  CHECK(e.sliderOf("ball") == "k");
  CHECK(e.sliderOf("wall").empty()); // its number has no slider: it is not the learner's to move
  Vector2 at = spotOf(e, "ball");
  std::string doing;
  dragHand(e, at, {at.x + 180, at.y + 6}, 0.5f, [&] { doing = e.handDoing(); });
  CHECK(doing == "number");
  Vector2 now = spotOf(e, "ball");
  CHECK(now.x == doctest::Approx(at.x + 180).epsilon(0.03)); // the ball went with the hand
  CHECK(valueOf(e, "k") > 2.5);
  CHECK(e.pinned().empty());                                  // a drag asks nothing
  CHECK(e.handDoing().empty());
  double k = valueOf(e, "k");
  Vector2 w = spotOf(e, "wall");
  dragHand(e, w, {w.x - 150, w.y});
  CHECK(valueOf(e, "k") == doctest::Approx(k));               // the wall stays, and nothing else moved for it
  CHECK(valueOf(e, "fixed") == doctest::Approx(1));
  dragHand(e, now, {now.x + 4000, now.y});                    // never past the slider's range
  CHECK(valueOf(e, "k") == doctest::Approx(8));

  // a curve is held where the hand is: pulled up, it gets steeper until it passes through the hand again
  Engine c(live());
  atHand(c, "schema axes x=[0,4] y=[0,16]\nmark s param value=1 range=[0,3] label=\"steepness\" set=learner\n"
            "mark f path fn={s*x^2} label=\"curve\"\nSay: \"A curve.\"\n");
  REQUIRE(c.sliderOf("f") == "s");
  Vector2 on = spotOf(c, "f");
  dragHand(c, on, {on.x, on.y - 80});
  CHECK(valueOf(c, "s") > 1.3);
  hand(c, {on.x, on.y - 80}, 0.4f);
  CHECK(c.touching() == "f");                                   // the curve is under the hand where the hand let go
  double steep = valueOf(c, "s");
  dragHand(c, {on.x, on.y - 80}, {on.x + 120, on.y - 80});      // along the curve's own run it barely changes
  CHECK(std::fabs(valueOf(c, "s") - steep) < 1.0);
  // a thing with no place of its own to follow (a bar's length): the hand's way across is the slider's way along
  Engine b(live());
  atHand(b, "mark n param value=2 range=[0,5] label=\"how many\" set=learner\nmark d bar v={2*n} label=\"twice\"\nmark o bar v=3 label=\"other\"\nSay: \"Two bars.\"\n");
  REQUIRE(b.sliderOf("d") == "n");
  Vector2 bar = spotOf(b, "d");
  dragHand(b, bar, {bar.x + 64, bar.y});
  CHECK(valueOf(b, "n") == doctest::Approx(3).epsilon(0.05)); // a fifth of the stretch across: a fifth of the range more

  Engine inst(instant()); // an instant engine has no hand
  played(inst, scene);
  inst.touch({400, 300}, true, 1.f / 60);
  inst.touch({600, 300}, true, 1.f / 60);
  CHECK(inst.handDoing().empty());
}

TEST_CASE("a 3D view turns with the hand, on top of the tutor's camera, and is handed back when the tutor moves it") {
  const std::string scene = "schema space x=[-2,2] y=[-2,2] z=[-2,2]\nmark near dot x=1.3 y=0.75 z=0 label=\"near\"\n"
                            "mark up vector dx=0 dy=0 dz=1.5 label=\"up\"\nSay: \"A point and an arrow.\"\n";
  Engine e(live());
  atHand(e, scene);
  CHECK(!e.turnedByHand());
  std::string before = e.readback(false);
  Vector2 was = spotOf(e, "near"), empty{260, 600};
  REQUIRE(e.thingAt(e.stageAt(empty), 12).empty());
  std::string doing;
  dragHand(e, empty, {empty.x + 120, empty.y}, 0.5f, [&] { doing = e.handDoing(); });
  CHECK(doing == "turn");
  CHECK(e.turnedByHand());
  Vector2 right = spotOf(e, "near");
  CHECK(right.x > was.x + 30);   // the side of the picture nearest the learner went with the hand
  dragHand(e, empty, {empty.x, empty.y + 90});
  CHECK(spotOf(e, "near").y > right.y + 10); // ...and down tips it towards them
  CHECK(e.pinned().empty());
  CHECK(e.readback(false) == before); // only how the stage is drawn: the scene is what it was
  // the tutor moves the camera: its move starts from where the tutor left it, and the learner's turn is given back
  REQUIRE(e.appendText("Say: \"From the front.\"\ncamera view=front\n"));
  runOut(e);
  run(e, 3);
  CHECK(!e.turnedByHand());
  Engine tutor(live());
  atHand(tutor, scene + "Say: \"From the front.\"\ncamera view=front\n");
  runOut(tutor);
  run(tutor, 3);
  CHECK(spotOf(e, "near").x == doctest::Approx(spotOf(tutor, "near").x).epsilon(0.01)); // the view is where the tutor's camera alone puts it

  // two clicks on the empty stage give it back too
  Engine twice(live());
  atHand(twice, scene);
  dragHand(twice, empty, {empty.x - 140, empty.y - 40});
  REQUIRE(twice.turnedByHand());
  click(twice, empty);
  click(twice, empty);
  hand(twice, {3, 3}, 3);
  CHECK(!twice.turnedByHand());
  CHECK(spotOf(twice, "near").x == doctest::Approx(was.x).epsilon(0.01));
}

TEST_CASE("a closer look magnifies the stage about the pointer, moves with the hand, changes nothing in the scene, and gives way to the lesson") {
  const std::string scene = "mark a box label=\"left\"\nmark b box label=\"middle\"\nmark c box label=\"right\"\nlink ab a -> b\nlink bc b -> c\nSay: \"Three boxes in a row.\"\n";
  Engine e(live());
  atHand(e, scene);
  std::string before = e.readback(false);
  Vector2 at = spotOf(e, "a"), corner = e.stageAt({0, 0});
  CHECK(e.looking() == doctest::Approx(1));
  e.lookWith(at, 1.0f, {0, 0}, false); // a pinch to twice the size, the pointer on the left box
  hand(e, at, 0.2f);
  CHECK(e.looking() == doctest::Approx(2));
  Vector2 still = spotOf(e, "a");
  CHECK(std::hypot(still.x - at.x, still.y - at.y) < 1.5f); // what was under the pointer is still under it
  hand(e, at, 0.5f);
  CHECK(e.touching() == "a");                 // and is still found there
  CHECK(e.readback(false) == before);         // nothing in the scene has another size or place for it
  Vector2 f = e.frameAt(e.stageAt({333, 222}));
  CHECK(std::hypot(f.x - 333, f.y - 222) < 0.01f);
  e.lookWith(at, 9.f, {0, 0}, false);         // never closer than three times
  hand(e, at, 0.1f);
  CHECK(e.looking() == doctest::Approx(3));
  e.lookWith(at, -0.99f, {0, 0}, false);      // nor further away than the whole stage
  hand(e, at, 0.1f);
  CHECK(e.looking() == doctest::Approx(1));
  CHECK(std::hypot(e.stageAt({0, 0}).x - corner.x, e.stageAt({0, 0}).y - corner.y) < 0.01f);

  // looked at closer, a drag on the empty stage moves the view; it never shows what lies beyond the picture's edge
  e.lookWith(at, 1.0f, {0, 0}, false);
  hand(e, at, 0.2f);
  Vector2 empty{at.x, at.y + 150};
  REQUIRE(e.thingAt(e.stageAt(empty), 6).empty());
  Vector2 a0 = spotOf(e, "a");
  std::string doing;
  dragHand(e, empty, {empty.x - 90, empty.y - 40}, 0.4f, [&] { doing = e.handDoing(); });
  CHECK(doing == "pan");
  Vector2 a1 = spotOf(e, "a");
  CHECK(a1.x == doctest::Approx(a0.x - 90).epsilon(0.02));
  CHECK(a1.y == doctest::Approx(a0.y - 40).epsilon(0.02));
  dragHand(e, empty, {empty.x + 5000, empty.y + 5000}, 0.4f);
  CHECK(e.stageAt({0, 0}).x >= corner.x - 0.01f);
  CHECK(e.stageAt({0, 0}).y >= corner.y - 0.01f);
  e.lookWith({640, 360}, 0, {-30, 0}, false); // two fingers move it too
  hand(e, {640, 360}, 0.1f);
  CHECK(e.stageAt({0, 0}).x > corner.x + 50);
  CHECK(e.looking() == doctest::Approx(2));

  // the lesson comes first: the tutor points at what is out of view, and the whole stage comes back
  Engine g(live());
  atHand(g, scene);
  Vector2 left = spotOf(g, "a");
  g.lookWith(left, 2.0f, {0, 0}, false);
  hand(g, left, 1.0f);
  REQUIRE(g.looking() == doctest::Approx(3));
  REQUIRE(g.appendText("Say: \"And here is the [c]last one, over on the other side of the stage.\"\n"));
  for (int i = 0; i < 60 * 8 && g.looking() > 1.001f; i++) { g.touch(left, false, 1.f / 60); g.update(1.f / 60); }
  CHECK(g.looking() == doctest::Approx(1));
  // ...and stays while the tutor points at what is in view
  Engine s(live());
  atHand(s, scene);
  s.lookWith(spotOf(s, "a"), 0.5f, {0, 0}, false);
  hand(s, left, 1.0f);
  REQUIRE(s.appendText("Say: \"Look at the [a]first one again, the one on the left, for a while.\"\n"));
  hand(s, left, 4);
  CHECK(s.looking() == doctest::Approx(1.5));
  // two clicks on the empty stage put it back, eased
  click(s, {left.x, left.y + 200});
  click(s, {left.x, left.y + 200});
  hand(s, {3, 3}, 0.1f);
  CHECK(s.looking() < 1.5f);
  CHECK(s.looking() > 1.0f);
  hand(s, {3, 3}, 2);
  CHECK(s.looking() == doctest::Approx(1));

  Engine inst(instant());
  played(inst, scene);
  inst.lookWith({400, 300}, 1.0f, {0, 0}, false);
  CHECK(inst.looking() == doctest::Approx(1));
}

TEST_CASE("a scene's question stands whole on the empty stage, and the axes wait for it to leave") {
  initFonts();
  // one line of a long question ran off both sides of the stage: it is broken into lines of about one length
  float size = 0;
  auto joined = [](const std::vector<std::string> &ls) { std::string s; for (auto &l : ls) s += (s.empty() ? "" : " ") + l; return s; };
  const std::string longQ = "Two arrows in space: what flat sheet are they on, and how do I write it down?";
  auto lines = Engine::headlineLines(longQ, size);
  REQUIRE(lines.size() >= 2);
  CHECK(lines.size() <= 3);
  CHECK(joined(lines) == longQ);
  float widest = 0, narrowest = 1e9f;
  for (auto &l : lines) { widest = std::max(widest, rm::measure(l, size).x); narrowest = std::min(narrowest, rm::measure(l, size).x); }
  CHECK(widest <= rm::W - 160);
  CHECK(narrowest > 0.6f * widest);
  CHECK(size >= 38);
  // it breaks where the sentence pauses when that makes no line much longer
  auto colon = Engine::headlineLines("About 3 emails an hour: how likely is exactly 0, or exactly 5?", size);
  REQUIRE(colon.size() == 2);
  CHECK(colon[0] == "About 3 emails an hour:");
  // a short one keeps its one line at full size; a very long one is set smaller before it takes a fourth line
  CHECK(Engine::headlineLines("Why is the sky blue?", size).size() == 1);
  CHECK(size == doctest::Approx(62));
  const std::string veryLong = longQ + " And then what is the one equation that every point of that sheet has to pass, and why does it work?";
  auto many = Engine::headlineLines(veryLong, size);
  CHECK(many.size() <= 3);
  CHECK(size < 62);
  CHECK(joined(many) == veryLong);
  for (auto &l : many) CHECK(rm::measure(l, size).x <= rm::W - 160);

  // a schema is known from a scene's first line: its axes used to lie under the question while it was large
  Engine e(live());
  REQUIRE(e.loadText("title \"Where does the tangent come from?\"\nschema plane x=[-3,3] y=[-2,6]\n"
                     "Say: \"Here is a question worth a minute of anyone's time.\"\nmark p dot x=1 y=1 label=\"p\"\n"
                     "Say: \"And here is a point.\"\n"));
  for (int i = 0; i < 6; i++) e.update(1.f / 60);
  CHECK(e.furnitureIn() == doctest::Approx(0)); // the question alone
  for (int i = 0; i < 60 * 30 && !e.finished(); i++) e.update(1.f / 60);
  CHECK(e.furnitureIn() == doctest::Approx(1)); // the first thing has come, and the axes with it
  // with no question on the stage nothing waits
  Engine bare(live());
  REQUIRE(bare.loadText("schema plane x=[-3,3] y=[-2,6]\nSay: \"A plane.\"\n"));
  bare.update(1.f / 60);
  CHECK(bare.furnitureIn() == doctest::Approx(1));
}

TEST_CASE("a 3D view is fitted to what is drawn in it, not to the box's empty corners, and eases back when a thing reaches further") {
  initFonts();
  // two short arrows in a tall box: the axes filled under two thirds of the stage's height
  const std::string scene = "schema space x=[-3,3] y=[-3,3] z=[-4,4]\nmark u vector dx=1 dy=0 dz=1 label=\"u\"\n";
  Engine e(instant());
  played(e, scene + "mark top dot x=0 y=0 z=4 label=\"\"\nmark bottom dot x=0 y=0 z=-4 label=\"\"\n");
  auto tallOf = [](Engine &g) { place::Picture p = g.picture(); return body(p, "bottom")->box.y - body(p, "top")->box.y; };
  float tall = tallOf(e);
  CHECK(tall > 0.72f * 614); // the vertical axis, end to end, of the stage's 614 px (it was 0.64)
  CHECK(tall < 614);
  // a sheet that fills the box reaches its top and bottom far from the axis: the view makes room, and never again takes it back
  Engine g(live());
  REQUIRE(g.loadText(scene + "mark top dot x=0 y=0 z=4 label=\"\"\nmark bottom dot x=0 y=0 z=-4 label=\"\"\n"));
  for (int i = 0; i < 120; i++) g.update(1.f / 60);
  float before = tallOf(g);
  CHECK(before == doctest::Approx(tall).epsilon(0.02));
  REQUIRE(g.appendText("mark P plane normal=[-1,-1,1] d=0 label=\"the sheet\"\n"));
  g.update(1.f / 60);
  g.update(1.f / 60);
  float just = tallOf(g);
  CHECK(just > before - 12); // eased, not a jump
  for (int i = 0; i < 180; i++) g.update(1.f / 60);
  float after = tallOf(g);
  CHECK(after < before - 12);
  CHECK(after > 0.64f * 614); // still more than the whole box got
  REQUIRE(g.appendText("hide P\n"));
  for (int i = 0; i < 180; i++) g.update(1.f / 60);
  CHECK(tallOf(g) == doctest::Approx(after).epsilon(0.01)); // the picture does not swell again within a scene
}

TEST_CASE("a video being saved has its voice to keep time by, and plays none of it") {
  // Save video renders faster than it plays: each sentence started through the speakers and was cut off by the next
  REQUIRE(!IsAudioDeviceReady());
  TtsConfig cfg;
  cfg.silent = true;
  cfg.workers = 1;
  {
    Tts t(cfg);
    CHECK(!IsAudioDeviceReady()); // no device was opened
    CHECK(t.hasAudio());          // and the recordings still time the sentences
  }
  CHECK(!IsAudioDeviceReady());
}

TEST_CASE("a marker under a number line is named as it was written when its name has a number, and stands clear of the tick numbers") {
  Engine e(instant());
  played(e, "title \"Emails in an hour\"\nschema numberline prop=emails range=[0,12] bin=1\n"
            "mark l3 label emails=3 label=\"exactly 3: 24%\"\nmark l0 label emails=0 label=\"none: 6%\"\n"
            "mark avg label emails=2.91 color=yellow label=\"average 2.91\"\nmark m label emails=7 label=\"mean\"\n"
            "Say: \"Four markers.\"\n");
  place::Picture p = e.picture();
  auto nameOf = [&](const char *id) { return e.markerNameOf(id); };
  CHECK(nameOf("l3") == "exactly 3: 24%"); // was "exactly 3: 24% 3"
  CHECK(nameOf("l0") == "none: 6%");       // was "none: 6% 0"
  CHECK(nameOf("avg") == "average 2.91");  // was "average 2.91 2.91"
  CHECK(nameOf("m") == "mean 7");          // a bare name still says where it stands
  // the tick numbers are written from 14 to 32 px under the line: the marker's ▲ starts under them (it covered "0" and "3")
  float line = body(p, "l3")->box.y - 36;
  for (const char *id : {"l3", "l0", "avg", "m"}) CHECK(body(p, id)->box.y >= line + 34);
}

TEST_CASE("an axis's finer tick numbers are readable or not there: never faint on a plot at rest") {
  initFonts();
  rm::Axes a; // half the stage, as one of two views side by side
  a.area = {110, 100, 450, 540};
  a.xmin = 0; a.xmax = 7; a.ymin = 0; a.ymax = 1.1f; // a die: faces 64 px apart, tenths 49 px apart
  a.settle(0);
  CHECK(a.xNumbers == 1); // 1 2 3 4 6 7 beside the 5 (they stood at a tenth of their ink)
  CHECK(a.yNumbers == 1);
  rm::Axes far = a; // ones 9 and 13 px apart: no room for them
  far.xmax = 50; far.ymax = 40; far.xNumbers = far.yNumbers = -1;
  far.settle(0);
  CHECK(far.xNumbers == 0);
  CHECK(far.yNumbers == 0);
  rm::Axes plane; // halves between whole numbers only with room to spare: 57 px a half is not that
  plane.area = {30, 70, 1140, 570}; plane.xmin = -5; plane.xmax = 5; plane.ymin = -2.5f; plane.ymax = 2.5f;
  plane.settle(0);
  CHECK(plane.xNumbers == 0);
  for (float hi = 2; hi < 400; hi *= 1.13f) { // whatever the range, a plot that has settled shows a number or does not
    rm::Axes s = a;
    s.xmax = s.ymax = hi; s.xNumbers = s.yNumbers = -1;
    s.settle(0);
    CHECK((s.xNumbers == 0 || s.xNumbers == 1));
    CHECK((s.yNumbers == 0 || s.yNumbers == 1));
  }
  // a view that zooms out: the ones leave in a third of a second, not at once
  a.xmax = 20; // 22 px apart: "20" no longer has room
  a.settle(1.f / 60);
  CHECK(a.xNumbers < 1);
  CHECK(a.xNumbers > 0.9f);
  for (int i = 0; i < 30; i++) a.settle(1.f / 60);
  CHECK(a.xNumbers == 0);
  // further out the steps move on: the fives, which stood as the coarser step, are the finer one now and still stand
  a.xmax = 30;
  a.settle(1.f / 60);
  CHECK(a.xFiner == doctest::Approx(5));
  CHECK(a.xNumbers == 1);
}

TEST_CASE("letters are one size on every system: a system's own font files are brought to the stage's capital") {
  // raylib sizes a face by its line's height, so Windows' Arial taken as it is wrote every letter a fifth
  // larger than the Mac's Arial Unicode does: labels 20% wider in the same boxes (the first frames from
  // Windows, 2026-12-07). The numbers are the Mac's at 64 px (rm/os.hpp); a font file's own rounding may
  // move a letter by a pixel.
  initFonts();
  const float spacing = 64 / 32.f;
  CHECK(rm::measureMetrics("H", 64).x == doctest::Approx(34).epsilon(0.03));
  CHECK(rm::measureMetrics("Hamx0Wi", 64).x - 6 * spacing == doctest::Approx(34 + 26 + 39 + 23 + 26 + 45 + 10).epsilon(0.02));
  CHECK(rm::measureMono("Hamx0Wi", 64).x == doctest::Approx(7 * 34).epsilon(0.02)); // code: Andale Mono's width
}

// ---- a stage that has played another script (in the app: a new chat's opening, then the lesson; a part played again)
static const char *kOpening = "title \"Why does a circle unroll into a wave?\"\nmark c dot x=1 y=1 label=\"\"\n"
                              "mark d dot x=2 y=1 label=\"\"\n";
static const char *kPivot = "mark p param value=2\nmark q param value=1\nmark r param value=2\n"
                            "Say: \"Put |edge|ones everywhere: the second pivot hits {r - q^2/p}, and stays.\"\n"
                            "@edge morph p.value -> 1 2s\nwith morph q.value -> 1 2s\nwith morph r.value -> 1 2s\n"
                            "Say: \"It is {r - q^2/p} still.\"\n";

TEST_CASE("a second script on one stage speaks its own values: the shadow numbers its lines as the stage does") {
  std::vector<std::string> want = {"Put ones everywhere: the second pivot hits 0, and stays.", "It is 0 still."};
  Engine whole(live()), streamed(live());
  REQUIRE(whole.loadText(kOpening));
  REQUIRE(whole.loadText(kPivot)); // nothing of it has played: the values are the ones its own lines will make
  CHECK(whole.spokenLines() == want);
  std::string text = kPivot; // and as the chat sends it: a sentence with the lines after it
  size_t first = text.find("Say:"), second = text.find("Say: \"It is");
  REQUIRE(streamed.loadText(kOpening));
  REQUIRE(streamed.loadText(text.substr(0, first)));
  REQUIRE(streamed.appendText(text.substr(first, second - first)));
  REQUIRE(streamed.appendText(text.substr(second)));
  CHECK(streamed.spokenLines() == want);
}

TEST_CASE("a second script on one stage is pointed at by its own sentences' guesses") {
  Engine e(live());
  REQUIRE(e.loadText(kOpening));
  REQUIRE(e.loadText("mark a array items=[2,5,8,12,16,23] label=\"sorted, looking for 23\"\n"
                     "Say: \"We want twenty-three, and the middle is sixteen.\"\nSay: \"Both are here.\"\n"));
  CHECK(untilPointerOn(e, "a[5]")); // "twenty-three": the cell that shows it
}

TEST_CASE("a beat whose sentence was announced is not said to speak a value that is not there") {
  Engine e(live()); // the chat announces a sentence as it is written and sends it, with its lines, a moment later
  REQUIRE(e.loadText("title \"t\"\n"));
  std::string say = "Say: \"Its height is {h}, twice the |w|width.\"";
  e.prefetchVoice(say);
  e.prefetchVoice("Say: \"That is all of it.\""); // the next sentence is written, so the first one's beat is sent
  REQUIRE(e.appendText("mark h param value=4\n" + say + "\n@w morph h.value -> 6 1s\n"));
  CHECK(e.spokenLines() == std::vector<std::string>{"Its height is 4, twice the width."});
  CHECK(!hasLint(e, "has no value"));
}

// ---- a space's box holds what the script's own points reach, also past a range the author gave
static const char *kBowl = "schema space x=[-0.5,2.5] y=[-0.5,2.5] z=[-3.5,4]\nmark b1 param value=3\n"
                           "mark S surface fn={x^2 + x*y + y^2 - b1*x - 3*y} label=\"the bowl\"\n"
                           "mark sol dot on=S x={(2*b1 - 3)/3} y={(6 - b1)/3} drop=true label=\"the answer\"\n";
static const char *kSlide = "Say: \"Now |slide|slide it.\"\n@slide morph b1.value -> 4.5 2s\n"; // the bowl's bottom: -3 to -5.25

TEST_CASE("space: a box given too small for where a number takes a dot moves that end out; nothing is cut or left outside") {
  Engine still(instant()), slid(instant());
  played(still, kBowl);
  auto box = still.spaceBoxNow();
  CHECK(box[2] == doctest::Approx(-3.5)); // nothing leaves it: the author's range is the box
  CHECK(box[5] == doctest::Approx(4));
  played(slid, std::string(kBowl) + kSlide);
  box = slid.spaceBoxNow();
  CHECK(box[2] <= -5.25); // the answer rode the bowl down to -5.25
  CHECK(box[2] == doctest::Approx(std::round(box[2]))); // to a round number
  CHECK(box[5] == doctest::Approx(4)); // the end nothing passed is the author's
  CHECK(box[0] == doctest::Approx(-0.5));
  CHECK(!hasLint(slid, "outside the box"));
  CHECK(slid.readback(false).find("z=[-3.5, 4]") != std::string::npos); // the scene is still what was written
  Engine again(live()); // a part played again, a cover: the whole script is known, so the box is right from its first frame
  initFonts();
  REQUIRE(again.loadText(std::string(kBowl) + kSlide));
  again.update(1.f / 60);
  CHECK(again.spaceBoxNow()[2] <= -5.25);
}

// ---- the stage's scale is a number whatever the script says of its views
static bool finiteInk(Engine &e) {
  for (auto &i : e.picture().ink)
    if (!std::isfinite(i.box.x + i.box.y + i.box.w + i.box.h)) return false;
  return true;
}

TEST_CASE("layout: a named view that is no plot, holding a curve, leaves every box its place and its size") {
  // a part played by itself: `schema slice` picks a view an earlier part made, the curve makes the schema read as axes
  const char *scene = "schema slice\nmark e tex tex=\"t = 2\"\nmark par path fn={x^2 - x} label=\"the curve\"\n";
  Engine now(instant()), timed(live());
  played(now, scene);
  CHECK(finiteInk(now));
  CHECK(inkBox(now, "e").width > 20); // not shrunk to nothing by a scale without end
  initFonts();
  REQUIRE(timed.loadText(scene));
  run(timed, 2);
  CHECK(finiteInk(timed));
  CHECK(inkBox(timed, "e").width > 20);
}

// ---- the lines of a sentence leave the picture as they are written, whole, in pieces or live
static const char *kWindow = "mark a array items=[2,2,2,8,8,8] label=\"input\"\nmark o array items=[\"?\",\"?\",\"?\",\"?\"] label=\"output\"\n"
                             "mark s label text=\"window\" at=a[0]\nSay: \"Slide again, still six, and then it is |flat|flat.\"\n"
                             "mark s at=a[2]\nmark o items=[0,6,6,\"?\"]\n@flat mark s at=a[3]\nwith mark o items=[0,6,6,0]\n"
                             "Say: \"The output is done.\"\n";

TEST_CASE("cue: a cued line written after un-cued lines that change the same things is not undone by them") {
  Engine whole(instant());
  played(whole, kWindow);
  std::string end = whole.readback(false);
  CHECK(end.find("at=\"a[3]\"") != std::string::npos); // the last line written is where the window is
  CHECK(end.find("items=[0, 6, 6, 0]") != std::string::npos);
  CHECK(hasLint(whole, "hook: @flat on line 7 changes what line 5 changes")); // and the tutor is told
  std::string text = kWindow;
  for (size_t cut = text.find('\n'); cut != std::string::npos && cut + 1 < text.size(); cut = text.find('\n', cut + 1)) {
    Engine parts(instant()); // as the chat sends it: some lines, then the rest
    initFonts();
    REQUIRE(parts.loadText(text.substr(0, cut + 1)));
    parts.runToEnd();
    parts.appendText(text.substr(cut + 1));
    parts.runToEnd();
    for (int i = 0; i < 5; i++) parts.update(1.f / 60);
    CHECK_MESSAGE(parts.readback(false) == end, "cut after " << cut << " characters");
  }
  Engine timed(live()); // and on a stage that takes its time: the window ends where the last line put it
  REQUIRE(timed.loadText(kWindow));
  runOut(timed);
  CHECK(timed.readback(false).find("at=\"a[3]\"") != std::string::npos);
  CHECK(timed.readback(false).find("items=[0, 6, 6, 0]") != std::string::npos);
}


// ---- what a scene states and the engine works out: each, the draws, counts, the bound forms ----

static const char *kDice = "schema numberline prop=total bin=1\n"
                           "each k in 1..40: mark r{k} dot roll total={randint(1,6,k) + randint(1,6,k,2)}\n"
                           "mark avg label total={mean(total)} label=\"mean\"\n"
                           "Say: \"Forty rolls of two dice, and their mean is {mean(total)}.\"\n";

static double worked(const char *fn, const std::vector<double> &args) {
  double out = NAN;
  calc::fn(fn, args, out);
  return out;
}

// the scene however it arrives: whole, and cut after each of its lines as the chat sends it
static void sameInPieces(const std::string &text, const std::string &end) {
  for (size_t cut = text.find('\n'); cut != std::string::npos && cut + 1 < text.size(); cut = text.find('\n', cut + 1)) {
    Engine parts(instant());
    initFonts();
    REQUIRE(parts.loadText(text.substr(0, cut + 1)));
    parts.runToEnd();
    parts.appendText(text.substr(cut + 1));
    parts.runToEnd();
    for (int i = 0; i < 5; i++) parts.update(1.f / 60);
    CHECK_MESSAGE(parts.readback(false) == end, "cut after " << cut << " characters");
  }
}

TEST_CASE("each: forty lines from one are the forty written by hand, read back as plain lines, however they arrive") {
  std::string hand = "schema numberline prop=total bin=1\n";
  for (int k = 1; k <= 40; k++) {
    std::string n = std::to_string(k);
    hand += "mark r" + n + " dot roll total={randint(1,6," + n + ") + randint(1,6," + n + ",2)} label=\"\"\n";
  }
  hand += "mark avg label total={mean(total)} label=\"mean\"\nSay: \"Forty rolls of two dice, and their mean is {mean(total)}.\"\n";
  Engine made(instant()), byHand(instant());
  played(made, kDice);
  played(byHand, hand);
  const std::string end = made.readback(false);
  CHECK(end == byHand.readback(false));
  CHECK(end.find("each ") == std::string::npos); // read back as what the stage was given: plain lines (axiom 6)
  Engine again(instant());
  played(again, end);
  CHECK(again.readback(false) == end);
  double sum = 0;
  for (int k = 1; k <= 40; k++) {
    double roll = worked("randint", {1, 6, (double)k}) + worked("randint", {1, 6, (double)k, 2});
    CHECK(valueOf(made, "r" + std::to_string(k), "total") == roll); // the same roll on every run and every system
    CHECK((roll >= 2 && roll <= 12));
    sum += roll;
  }
  CHECK(valueOf(made, "avg", "total") == doctest::Approx(sum / 40)); // of the forty rolls: the marker is no forty-first
  const std::string said = made.spokenLines().back();
  size_t at = said.find("mean is ");
  REQUIRE(at != std::string::npos);
  CHECK(std::strtod(said.c_str() + at + 8, nullptr) == doctest::Approx(sum / 40).epsilon(0.01)); // and it is said
  for (auto &l : made.lintMessages()) CHECK_MESSAGE(l.find("each") == std::string::npos, l);
  sameInPieces(kDice, end);
}

TEST_CASE("each: a cued line makes its things on the word, a name made from the number is asked like any other") {
  const std::string scene = "mark base param value=160\nSay: \"Four people |row|stand in a row.\"\n"
                            "@row each k in 1..4: mark h{k} dot person height={base + 10k}\n"
                            "each k in 2..4: link l{k} arrow h{k-1} -> h{k}\n"
                            "each k in 1..4: mark o{k} label off={h{k}.height - mean(height)}\n"
                            "Say: \"The tallest is {maxof(height)}.\"\n";
  Engine e(instant());
  played(e, scene);
  for (auto &l : e.lintMessages()) CHECK_MESSAGE(l.find("link:") == std::string::npos, l); // h1..h4 are there for the links
  CHECK(valueOf(e, "h3", "height") == 190);
  CHECK(valueOf(e, "o1", "off") == -15); // 170 against a mean of 185
  CHECK(valueOf(e, "o4", "off") == 15);
  CHECK(e.spokenLines().back().find("200") != std::string::npos);
  sameInPieces(scene, e.readback(false));
  Engine timed(live()); // on a stage that takes its time the four arrive with the word, not before
  REQUIRE(timed.loadText(scene));
  timed.update(1.f / 60);
  CHECK(timed.readback(false).find("mark h1 ") == std::string::npos);
  runOut(timed);
  CHECK(timed.readback(false).find("mark h4 ") != std::string::npos);
}

TEST_CASE("a count reads what the engine works out, and never the thing that shows the count") {
  Engine e(instant());
  played(e, "mark a param value=1\neach k in 1..5: mark d{k} dot piece v={k^2 + a}\n"
            "mark avg label v={mean(v)} label=\"mean\"\nmark n label w={count(v)}\nmark all label w2={sum(v)}\n"
            "mark top label w3={maxof(v)}\nmark spread label w4={sd(v)}\n");
  CHECK(valueOf(e, "avg", "v") == doctest::Approx(12)); // (1 + 4 + 9 + 16 + 25) / 5 + 1
  CHECK(valueOf(e, "n", "w") == 5);                     // five pieces: the marker at their mean is not a sixth
  CHECK(valueOf(e, "all", "w2") == 60);
  CHECK(valueOf(e, "top", "w3") == 26);
  CHECK(valueOf(e, "spread", "w4") == doctest::Approx(std::sqrt(74.8)));
  e.appendText("morph a.value -> 3\n"); // and it follows the number they lean on
  e.runToEnd();
  CHECK(valueOf(e, "avg", "v") == doctest::Approx(14));
  Engine plain(instant()); // numbers written out, as before
  played(plain, "schema numberline prop=score\nmark ana dot student score=62\nmark ben dot student score=70\n"
                "mark avg label score={mean(score)} label=\"mean\"\nmark n label k={count(score)}\nmark s label k2={sum(score)}\n");
  CHECK(valueOf(plain, "avg", "score") == 66);
  CHECK(valueOf(plain, "n", "k") == 2);
  CHECK(valueOf(plain, "s", "k2") == 132);
  Engine noted(instant()); // a note that stands at a value and a slider are not samples (a real answer said "161 games")
  played(noted, "schema numberline prop=heads range=[0,10] bin=1\nmark heads param value=4 label=\"a slider\"\n"
                "each g in 1..6: mark g{g} dot game heads={g}\nmark five label heads=5 label=\"exactly 5\"\n"
                "mark n label w={count(heads)}\nmark m label w2={mean(heads)}\n");
  CHECK(valueOf(noted, "n", "w") == 6);
  CHECK(valueOf(noted, "m", "w2") == doctest::Approx(3.5));
  Engine modes(instant());
  played(modes, "mark x1 dot t v=3\nmark x2 dot t v=5\nmark x3 dot t v=5\nmark x4 dot t v=7\nmark x5 dot t v=3\n"
                "mark m label w={mode(v)}\nmark va label w2={variance(v)}\n");
  CHECK(valueOf(modes, "m", "w") == 3); // of two piles as tall, the first
  CHECK(valueOf(modes, "va", "w2") == doctest::Approx(2.24));
  Engine loop(instant()); // counts that ask each other have no value, and say so instead of hanging
  played(loop, "each k in 1..150: mark q{k} dot t a={mean(b) + k} b={mean(c) + k} c={mean(d) + k} d={mean(a) + k}\nmark out label w={mean(a)}\n");
  double v = 0;
  loop.member("out", "w", v);
  CHECK(std::isnan(v));
}

static const char *kCoin = "schema numberline prop=heads range=[0,10] bin=1\n"
                           "mark p param value=0.5 range=[0,1] set=learner label=\"chance of heads\"\n"
                           "each g in 1..60: mark g{g} dot game heads={sum(i, 1, 10, coin(p, i, g))}\n"
                           "mark avg label heads={mean(heads)} label=\"mean\"\n";

TEST_CASE("a number the learner moves reruns a simulation: the same sixty games, more heads at a higher chance") {
  Engine e(instant());
  played(e, kCoin);
  std::vector<double> half;
  for (int g = 1; g <= 60; g++) half.push_back(valueOf(e, "g" + std::to_string(g), "heads"));
  CHECK(valueOf(e, "avg", "heads") == doctest::Approx(5).epsilon(0.1)); // 600 fair flips
  for (auto [chance, mean] : {std::pair{0.8, 8.0}, {1.0, 10.0}, {0.0, 0.0}}) {
    e.appendText("morph p.value -> " + std::to_string(chance) + "\n");
    e.runToEnd();
    CHECK(valueOf(e, "avg", "heads") == doctest::Approx(mean).epsilon(0.1));
    for (int g = 1; g <= 60; g++) { // a flip that was heads at a lower chance is heads at a higher one
      double now = valueOf(e, "g" + std::to_string(g), "heads");
      CHECK((chance >= 0.5 ? now >= half[g - 1] : now <= half[g - 1]));
    }
  }
  Engine again(instant()); // and the same games on every run
  played(again, kCoin);
  for (int g = 1; g <= 60; g++) CHECK(valueOf(again, "g" + std::to_string(g), "heads") == half[g - 1]);
}


// As a real lesson on the bell curve wrote it: a loaded die is a coin (does this roll come up 1?) and a fair die
// behind it, roll i of game g. The coin needs a draw that is not the die's own, so it is given a number of its own.
static const char *kLoaded = "schema numberline prop=avg range=[1,6] bin=0.25\n"
                             "mark n param value=4 range=[1,30] set=learner label=\"dice\"\n"
                             "mark w param value=0.5 range=[0,1] set=learner label=\"how loaded\"\n"
                             "each g in 1..40: mark g{g} dot game avg={sum(i, 1, n, if(coin(w, i, g, 3), 1, randint(1, 6, i, g)))/n}\n"
                             "each g in 1..40: mark f{g} label fair={sum(i, 1, n, randint(1, 6, i, g))/n} label=\"\"\n";

TEST_CASE("a draw takes a third number: every game of a loaded die has its average, a place and no lint") {
  Engine e(instant());
  played(e, kLoaded);
  CHECK(!hasLint(e, "is not a number"));
  int moved = 0;
  for (int g = 1; g <= 40; g++) {
    const double avg = valueOf(e, "g" + std::to_string(g), "avg"), fair = valueOf(e, "f" + std::to_string(g), "fair");
    REQUIRE_MESSAGE((avg >= 1 && avg <= 6), "game " << g << " has the average " << avg);
    CHECK(avg <= fair); // a roll the coin took is a 1, the others are the fair die's own
    moved += avg < fair;
  }
  CHECK(moved > 25); // four rolls a game at a chance of a half: nearly every game has one
  e.appendText("morph w.value -> 0\n");
  e.runToEnd();
  for (int g = 1; g <= 40; g++) CHECK(valueOf(e, "g" + std::to_string(g), "avg") == valueOf(e, "f" + std::to_string(g), "fair"));
  e.appendText("morph w.value -> 1\n");
  e.runToEnd();
  for (int g = 1; g <= 40; g++) CHECK(valueOf(e, "g" + std::to_string(g), "avg") == 1);
  CHECK(!hasLint(e, "is not a number"));
}

TEST_CASE("a number in a base and a bound form are said as they are shown: 127 plus one in eight bits, the root of two") {
  Engine e(instant());
  played(e, "mark a param value=100 label=\"a\"\nmark b param value=27 label=\"b\"\n"
            "Say: \"In eight bits that is {bin(a + b, 8)}, read as {signed(a + b, 8)}.\"\nmorph b.value -> 28\n"
            "Say: \"One more reads {signed(a + b, 8)}: {bin(a + b, 8)}, or {hex(a + b)} in hex.\"\n"
            "Say: \"The root of two is near {root(x, 0, 3, x^2 - 2)}, and five steps from one land on {iter(x, 1, 5, x - (x^2 - 2)/(2x))}.\"\n");
  auto said = e.spokenLines();
  REQUIRE(said.size() == 3);
  CHECK(said[0].find("01111111") != std::string::npos);
  CHECK(said[0].find("127") != std::string::npos);
  CHECK(said[1].find("-128") != std::string::npos);
  CHECK(said[1].find("10000000") != std::string::npos);
  CHECK(said[1].find("80 in hex") != std::string::npos);
  CHECK(said[2].find("1.41") != std::string::npos);
  CHECK(said[2].find("land on 1.41") != std::string::npos);
  for (auto &l : e.lintMessages()) CHECK_MESSAGE(l.find("value:") == std::string::npos, l);
}

TEST_CASE("a form's own name is its own: a curve asked from inside a sum still reads the stage's number of that name") {
  Engine e(instant());
  played(e, "schema axes x=[0,4] y=[0,8]\nmark k param value=2\nmark f path fn={k*x} label=\"f\"\n"
            "mark out label w={sum(k, 1, 3, f(k))}\nmark own label w2={sum(k, 1, 3, k*k)}\n"
            "mark slope label w3={deriv(t, 1, f(t)^2)}\nmark least label w4={argmin(t, 0, 4, (f(t) - 3)^2)}\n");
  CHECK(valueOf(e, "out", "w") == doctest::Approx(12)); // f(1) + f(2) + f(3) with the stage's k = 2, not 1 + 4 + 9
  CHECK(valueOf(e, "own", "w2") == doctest::Approx(14)); // and here k is the sum's own
  CHECK(valueOf(e, "slope", "w3") == doctest::Approx(8).epsilon(1e-4)); // (2t)^2 at 1
  CHECK(valueOf(e, "least", "w4") == doctest::Approx(1.5).epsilon(1e-4));
  CHECK(valueOf(e, "k") == 2);
}

TEST_CASE("each: more lines than a stage holds are cut and said so, and a sentence is not made many times") {
  Engine e(instant());
  played(e, "each k in 1..500: mark d{k} dot piece v={k}\nmark n label w={count(v)}\n");
  CHECK(valueOf(e, "n", "w") == 200);
  CHECK(hasLint(e, "each: 1..500 is 500 lines, only the first 200 are made"));
  mk::Script s;
  CHECK(!s.parse("each k in 1..3: Say: \"Number {k}.\"\n"));
}

// A count in a form's expression is asked once a run, and many things may each hold such a form. Until 2026-12-08
// the count was read again on every run: 120 things that each integrate over a count of 120 took 73 s to check.
TEST_CASE("a count inside a bound form is read once for the form, is still right, and follows what it counts") {
  Engine e(instant());
  played(e, "mark a box v=2\nmark b box v=4\nmark s label w={sum(i, 1, 3, mean(v) + i)}\nmark t label w={sum(i, 1, 2, count(v)) + mean(v)}\n");
  CHECK(valueOf(e, "s", "w") == 15); // three times the mean, and 1 + 2 + 3
  CHECK(valueOf(e, "t", "w") == 7);  // a count inside a form, then one outside it in the same expression
  REQUIRE(e.appendText("mark b box v=10\n"));
  e.runToEnd();
  CHECK(valueOf(e, "s", "w") == 24); // nothing is remembered from one reading of an expression to the next
  std::string many = "each k in 1..120: mark g{k} dot cell v={integral(x, 0, 1, minof(w) + x)} label=\"\"\n"
                     "each k in 1..120: mark h{k} dot cell w={k} label=\"\"\n";
  Engine big(instant());
  auto began = std::chrono::steady_clock::now();
  played(big, many);
  CHECK(valueOf(big, "g7", "v") == doctest::Approx(1.5));
  CHECK(std::chrono::duration<double>(std::chrono::steady_clock::now() - began).count() < 20); // seconds: it took minutes
}

// The reference's own line for a running average ("Values the stage works out"): a form that is taught is played
TEST_CASE("each: a running average is a sum up to k, each point worked out from the rolls before it") {
  Engine e(instant());
  played(e, "schema axes x=[0,40] y=[1,6]\neach k in 1..40: mark q{k} dot sofar x={k} y={sum(i, 1, k, randint(1,6,i))/k} label=\"\"\n"
            "mark one label v={randint(1,6,1)}\nmark two label v={randint(1,6,2)}\nmark all label v={sum(i, 1, 40, randint(1,6,i))/40}\n");
  CHECK(valueOf(e, "q1", "y") == valueOf(e, "one", "v"));
  CHECK(valueOf(e, "q2", "y") == doctest::Approx((valueOf(e, "one", "v") + valueOf(e, "two", "v")) / 2));
  CHECK(valueOf(e, "q40", "y") == doctest::Approx(valueOf(e, "all", "v")));
  CHECK(valueOf(e, "q40", "y") > 2.5);
  CHECK(valueOf(e, "q40", "y") < 4.5); // forty dice average near three and a half
}

// Dice are whole, their average is not: a marker standing at {mean(face)} read "average 4" for 3.67 (a real answer,
// 2026-12-08), because every number of that property is shown whole. A count going from 3 to 5 still passes 4.
TEST_CASE("a value that averages whole numbers is shown as it comes out, and a whole number being morphed still shows whole") {
  Engine e(instant());
  played(e, "schema numberline prop=face range=[0.5,6.5] bin=1\nmark a dot roll face=3 label=\"\"\nmark b dot roll face=4 label=\"\"\n"
            "mark c dot roll face=4 label=\"\"\nmark m label face={mean(face)} label=\"average\"\nmark top label face={maxof(face)} label=\"highest\"\n");
  CHECK(e.markerNameOf("m") == "average 3.67");
  CHECK(e.markerNameOf("top") == "highest 4");
  Engine moving(live()); // a whole number on its way to another: 3, then 4 as it passes, never 3.37
  initFonts();
  REQUIRE(moving.loadText("schema numberline prop=face range=[0.5,6.5] bin=1\nmark k label face=3 label=\"guess\"\nmorph k.face 6 2s\n"));
  bool whole = true;
  for (int i = 0; i < 90; i++) {
    moving.update(1.f / 60);
    std::string name = moving.markerNameOf("k");
    whole = whole && name.find('.') == std::string::npos;
  }
  CHECK(whole);
}

TEST_CASE("camera: a turn, a tilt or a place that is no number leaves the view as it is, and everything in it its place") {
  Engine e(instant());
  played(e, "schema space x=[-2,2] y=[-2,2] z=[-2,2]\nmark p dot x=1 y=0.5 z=1 label=\"p\"\n"
            "camera orbit=slowly tilt=inf zoom={nothing}\ncamera orbit=60\n");
  CHECK(finiteInk(e)); // taken as numbers they left the view nowhere, and every box in it without a place
  CHECK(hasLint(e, "camera: orbit=slowly is not a number"));
  CHECK(hasLint(e, "camera: tilt=inf is not a number"));
  CHECK(hasLint(e, "camera: zoom={nothing} is not a number"));
  Engine flat(instant());
  played(flat, "schema axes x=[0,4] y=[0,4]\nmark q dot x=1 y=1 label=\"q\"\ncamera x=left y=2 zoom=2\n");
  CHECK(finiteInk(flat));
  CHECK(hasLint(flat, "camera: left is not a number"));
}

TEST_CASE("a cued schema line is the view of the lines under it, and a cued line waits for a view its sentence has not made yet") {
  Engine cued(instant());
  std::string rb = played(cued, "schema a graph label=\"A\"\nmark x1 box label=\"one\"\nSay: \"Now a |second|second view.\"\n"
                                "@second schema b axes x=[0,10] y=[0,10] label=\"B\"\nmark q0 dot x=1 y=1\n"
                                "Say: \"And a |dot|dot in it.\"\n@dot mark q dot x=2 y=2\nmark q2 dot x=3 y=3\n").readback();
  CHECK(under(rb, "x1") == "a");
  CHECK(under(rb, "q0") == "b");
  CHECK(under(rb, "q") == "b"); // it was made in a: only un-cued schema lines counted as written
  CHECK(under(rb, "q2") == "b");
  Engine later(instant()); // the view's own line stands after the sentence: the cued point is made when the view is
  rb = played(later, "schema rolls numberline prop=v range=[1,6] label=\"rolls\"\nmark d1 dot v=3\n"
                     "Say: \"Now the running average |starts|starts beside it.\"\n"
                     "schema run axes x=[0,10] y=[1,6] label=\"running average\"\n@starts mark p1 dot x=1 y=3\nmark p2 dot x=2 y=4\n").readback();
  CHECK(under(rb, "d1") == "rolls");
  CHECK(under(rb, "p1") == "run");
  CHECK(under(rb, "p2") == "run");
}

TEST_CASE("a value worked out by a step, a division or an average is said as it comes out, among whole numbers too") {
  Engine e(instant());
  played(e, "schema axes x=[0,3.2] y=[-2.5,7]\nmark x0 param value=3 range=[0.5,3] label=\"start\"\nmark top dot x=3 y=7 label=\"f(3)\"\n"
            "each k in 0..4: mark s{k} dot step x={iter(x, x0, k, x - (x^2 - 2)/(2x))} y=0\n"
            "Say: \"The first step lands at {s1.x} here.\"\n");
  std::vector<std::string> said = e.spokenLines();
  REQUIRE(said.size() == 1);
  CHECK(said[0].find("lands at 1.83") != std::string::npos); // it said 2: every x written out in the scene is whole
  Engine h(instant());
  played(h, "schema numberline prop=height range=[150,180]\nmark h1 dot person height=160 label=\"\"\nmark h2 dot person height=170 label=\"\"\n"
            "mark h3 dot person height=175 label=\"\"\nmark m label height={avg(height)} label=\"mean\"\n"
            "Say: \"The mean is {m.height}, the tallest {h3.height - mean(height)} above it and {h3.height - h1.height} above the shortest.\"\n");
  said = h.spokenLines();
  REQUIRE(said.size() == 1);
  CHECK(said[0].find("mean is 168.33") != std::string::npos);
  CHECK(said[0].find("tallest 6.67 above") != std::string::npos);
  CHECK(said[0].find("and 15 above") != std::string::npos);
}

TEST_CASE("a count reads the things, not a formula or a card placed at a point") {
  Engine e(instant());
  played(e, "schema axes x=[0,10] y=[0,10]\nmark a dot pt x=2 y=2\nmark b dot pt x=4 y=6\nmark t tex tex=\"y = x/2\" x=9 y=9\n"
            "mark c card x=8 y=1 label=\"note\"\nmark res dot out x={mean(x)} y={count(x)}\n");
  CHECK(valueOf(e, "res", "x") == doctest::Approx(3));
  CHECK(valueOf(e, "res", "y") == doctest::Approx(2));
}

TEST_CASE("a slope field's formula is its own: a name some sum outside runs through is not in it") {
  Engine e(instant());
  played(e, "schema axes x=[0,6] y=[-1,6]\nmark k param value=1 label=\"k\"\nmark S slope fn={k - y}\nmark s1 solution of=S from=[0,0]\n"
            "mark q dot on=s1 x=2\nmark out label v={sum(k, 5, 5, q.y)} label=\"out\"\nmark ref label v={q.y} label=\"ref\"\n");
  CHECK(valueOf(e, "ref", "v") == doctest::Approx(1 - std::exp(-2.0)).epsilon(0.01));
  CHECK(valueOf(e, "out", "v") == doctest::Approx(valueOf(e, "ref", "v"))); // it was 4.32: the field folded with the sum's k
}

// what an expression is on this stage at this moment
static double asked(Engine &e, const std::string &src) {
  std::string err;
  ExprPtr x = parseExpr(src, err);
  REQUIRE_MESSAGE(err.empty(), src << ": " << err);
  return eval(*x, e);
}

TEST_CASE("a whole number on its way to another is a whole number where one is wanted: its bits never read \"?\"") {
  Engine e(live());
  timed(e, "mark a param value=5 label=\"a\"\nmark b param value=2 label=\"b\"\nmark t param value=0 label=\"t\"\n"
           "mark p param value=0 label=\"p\"\nmark h param value=2 label=\"h\"\n"
           "each k in 0..3: mark c{k} box value={bit(unsigned(a + b, 4), 3 - k)} label=\"\"\n"
           "morph b.value -> 3 2s\nwith morph t.value -> 1 2s\nwith morph p.value -> 1 2s\nwith morph h.value -> 2.5 2s\n");
  int moving = 0;
  for (int i = 0; i < 900 && !(asked(e, "b") >= 3); i++) { // b is nothing until its line has run
    e.update(1.f / 60);
    const double b = asked(e, "b"), near = std::round(b);
    if (b < 2.05 || b > 2.95) continue;
    moving++;
    CHECK(asked(e, "unsigned(a + b, 4)") == 5 + near); // 7, then 8: what the stage writes for b meanwhile
    for (int k = 0; k < 4; k++) CHECK(asked(e, "c" + std::to_string(k)) == (((int)(5 + near) >> (3 - k)) & 1));
    CHECK(e.valueShown("bin(a + b, 4)") == (near == 2 ? "0111" : "1000"));
    CHECK(e.valueShown("a + b") == (near == 2 ? "7" : "8")); // beside a b written as 2 or 3: never "5 + 2 = 7.46"
    CHECK(e.valueShown("t * 8") != e.valueShown("t"));       // a clock nothing reads as a whole number: 8t is no count
    CHECK(asked(e, "sum(i, 1, 2 * b, i)") == (near == 2 ? 10 : 21)); // to 4 or to 6, never to 5
    CHECK(asked(e, "b * 2") == doctest::Approx(2 * b));              // where any number will do it is the number it is
    // a clock is no count: under floor() it is read as it is, though it goes from 0 to 1
    CHECK(asked(e, "bit(floor(t * 8), 0)") == ((int)std::floor(asked(e, "t") * 8) & 1));
    // a chance on its way from 0 to 1: the count and the trials are whole numbers, the chance never
    const double p = asked(e, "p");
    CHECK(asked(e, "binompmf(1, 2, p)") == doctest::Approx(2 * p * (1 - p)));
    CHECK(std::isnan(asked(e, "bit(h, 0)"))); // on its way to a half it is no whole number, and has no bits
  }
  CHECK(moving > 20);
  runOut(e);
  CHECK(asked(e, "unsigned(a + b, 4)") == 8);
  CHECK(std::isnan(asked(e, "bit(h, 0)"))); // nor standing at one
  CHECK(e.valueShown("bin(h, 4)") == "?");
}

TEST_CASE("a learner's slider over a count stops at whole numbers; over any other number it stops where it did") {
  auto stops = [](const std::string &scene, const std::string &id) {
    Engine e(instant());
    played(e, scene);
    std::set<double> at;
    for (float x = 0; x < 1280; x += 2) { e.pointer({x, 700}, true); at.insert(asked(e, id)); }
    e.pointer({1279, 700}, false);
    return at;
  };
  auto whole = [](const std::set<double> &at) { return std::all_of(at.begin(), at.end(), [](double v) { return v == std::round(v); }); };

  // read by choose(): at 5.3 things there are no pairs to count
  auto n = stops("mark n param value=5 range=[1,12] label=\"n\" set=learner\nmark pairs box value={choose(n, 2)} label=\"pairs\"\n", "n");
  CHECK(whole(n));
  CHECK(n.size() == 12);
  // through a thing whose own value is written in terms of it, and in a formula's \val
  auto a = stops("mark a param value=5 range=[0,8] label=\"a\" set=learner\nmark s param value={a + 2}\nmark top box value={bit(s, 3)} label=\"top bit\"\n", "a");
  CHECK(whole(a));
  auto w = stops("mark w param value=3 range=[0,15] label=\"w\" set=learner\nmark f tex tex=\"\\val{bin(w, 4)}\"\n", "w");
  CHECK(whole(w));
  CHECK(w.size() == 16);
  // a steepness, and the chance of a coin though the draws beside it are counted, stop as finely as ever
  auto k = stops("mark k param value=1 range=[0,2] label=\"k\" set=learner\nmark y box value={k * 2} label=\"y\"\n", "k");
  CHECK(k.size() > 50);
  auto p = stops("mark p param value=0.5 range=[0,1] label=\"p\" set=learner\neach i in 1..5: mark c{i} box value={coin(p, i)} label=\"\"\n", "p");
  CHECK(p.size() > 50);
}

TEST_CASE("what a count reads is read once for a picture, however many things ask, and afresh for the next") {
  // 60 rolls, and 60 dots that each stand at their roll's distance from the mean: 60 askers of the same 60 values
  Engine many(live());
  timed(many, "schema rolls numberline prop=roll range=[1,6] bin=1\neach k in 1..60: mark r{k} dot roll roll={randint(1, 6, k)}\n"
              "schema devs numberline prop=dev range=[-3,3] bin=0.5\neach k in 1..60: mark d{k} dot dev dev={r{k}.roll - mean(roll)}\n");
  runOut(many);
  CHECK(many.valuesCounted() >= 60);
  CHECK(many.valuesCounted() <= 2 * 60); // 3600 when every dot had the rolls read for itself

  // the next picture is read afresh: one roll moves the mean, and every distance from it follows on the stage
  Engine e(live());
  timed(e, "schema rolls numberline prop=roll range=[0,6]\neach k in 1..4: mark r{k} dot roll roll={k}\n"
           "schema devs numberline prop=dev range=[-6,6]\neach k in 1..4: mark d{k} dot dev dev={r{k}.roll - mean(roll)}\n"
           "wait 1s\nmorph r1.roll -> 5 2s\n");
  for (int i = 0; i < 600 && !(asked(e, "r1.roll") > 1); i++) e.update(1.f / 60); // until the roll starts to move
  const float was = inkBox(e, "d2").x;
  CHECK(asked(e, "d2.dev") == doctest::Approx(-0.5).epsilon(0.05));
  runOut(e);
  CHECK(asked(e, "mean(roll)") == doctest::Approx(3.5));
  CHECK(inkBox(e, "d2").x < was - 40); // a whole unit to the left on a line of twelve
}

TEST_CASE("a value that leans on itself has no value, known the moment it is asked; what leans on none of it keeps its own") {
  // One dot written `v={a.v + a.v + 1}` asks for itself twice a level: 2^48 readings before the first "no value",
  // and the engine before never answered (a learner's stage stood still for good).
  Engine e(instant());
  played(e, "schema free\n"
            "mark a dot v={a.v + a.v + 1} label=\"a\"\n"
            "mark b dot v={c.v + c.v} label=\"b\"\nmark c dot v={b.v * b.v + 1} label=\"c\"\n" // two that lean on each other
            "mark d dot v={b.v + 1} label=\"d\"\n"                                               // what leans on a circle
            "mark k dot v={2 + 3} label=\"k\"\nmark m dot v={k.v * k.v + k.v} label=\"m\"\n"     // and what does not
            "mark o dot v={if(k.v > 0, m.v, o.v)} label=\"o\"\n");                                // a way round that is never taken
  for (const char *circle : {"a.v", "b.v", "c.v", "d.v", "m.v + a.v"}) CHECK_MESSAGE(std::isnan(asked(e, circle)), circle);
  CHECK(asked(e, "m.v") == 30);
  CHECK(asked(e, "o.v") == 30);

  // a curve leans on itself only at the same point: at another it is a function written in terms of itself
  Engine f(instant());
  played(f, "schema plane x=[0,6] y=[0,130]\n"
            "mark f path fn={if(x < 1, 1, x * f(x - 1))} label=\"f\"\n"
            "mark g path fn={g(x) + g(x) + 1} label=\"g\"\n");
  CHECK(asked(f, "f(5)") == 120);
  CHECK(std::isnan(asked(f, "g(2)")));
}

TEST_CASE("a value is worked out once for a reading: a table where each row adds the two before it, forty rows down") {
  // every row asked for both rows before it, and each of those for theirs: 21 s for 32 rows, no end for 40
  Engine e(instant());
  played(e, "schema free\nmark f1 box value=1 label=\"\"\nmark f2 box value=1 label=\"\"\n"
            "each k in 3..40: mark f{k} box value={f{k-1}.value + f{k-2}.value} label=\"\"\n"
            "mark top label w={maxof(value)} label=\"top\"\n");
  CHECK(asked(e, "f40.value") == 102334155);
  CHECK(asked(e, "f12.value") == 144);
  CHECK(asked(e, "top.w") == 102334155);   // and inside a count, which keeps its own answers
  CHECK(asked(e, "sum(i, 1, 2000, f40.value - f39.value)") == 2000.0 * 39088169); // and through every run of a form

  // a line of values one for another is as long as it was allowed to be, whichever of them is asked first
  Engine line(instant());
  played(line, "schema free\nmark s1 dot v=1 label=\"\"\neach k in 2..60: mark s{k} dot v={s{k-1}.v + 1} label=\"\"\n"
               "mark near dot v={s47.v + s49.v} label=\"\"\nmark far dot v={s47.v + s50.v} label=\"\"\n");
  CHECK(std::isnan(asked(line, "s60.v")));
  CHECK(asked(line, "s50.v") == 50);
  CHECK(std::isnan(asked(line, "s51.v")));
  CHECK(asked(line, "near.v") == 96);       // 49 values under it, the longest line there may be
  CHECK(std::isnan(asked(line, "far.v")));  // 50, though the first 47 of them were worked out before it was met
}

TEST_CASE("a count's own rules stand: a thing whose value counts its property is left out, counts in a circle have no value") {
  Engine e(instant());
  played(e, "schema numberline x=[0,20]\nmark d1 dot value=2 label=\"\"\nmark d2 dot value=4 label=\"\"\nmark d3 dot value=9 label=\"\"\n"
            "mark m dot value={mean(value)} label=\"m\"\n"            // the mean of the three, itself left out
            "mark hi dot value={m.value + count(value)} label=\"hi\"\n" // leans on the marker and counts too
            "mark tw dot value={m.value * 2} label=\"tw\"\n");
  CHECK(asked(e, "m.value") == 5);
  CHECK(asked(e, "tw.value") == 10);
  CHECK(asked(e, "count(value)") == 3); // the three dots: what leans on a count of them is not one of them
  CHECK(asked(e, "hi.value") == 8);
  Engine knot(instant());
  played(knot, "schema free\neach k in 1..6: mark g{k} dot cell v={k * 2} label=\"\"\n"
               "mark q dot w={count(v) + total(v)} label=\"q\"\nmark r dot u={count(w) + q.w} label=\"r\"\nmark z dot w={maxof(u)} label=\"z\"\n");
  CHECK(asked(knot, "q.w") == 48);
  CHECK(std::isnan(asked(knot, "r.u"))); // count(w) reads z, whose maxof(u) reads r: a circle of counts
  CHECK(std::isnan(asked(knot, "z.w")));
}

// ---- the board beside the stage (markup/board.cpp): the engine says what every formula has held and in which
// sentence. It is the page's to show and never ink: the scene reads back the same with it kept.
static bool holds(const std::string &all, const std::string &piece) { return all.find(piece) != std::string::npos; }

TEST_CASE("the board: every line a formula held, with the sentence that wrote it; a new scene is a new card") {
  const char *lesson = "schema free\nmark n param value=3 range=[0,9]\nmark f tex tex=\"a = \\val{n}\"\nmark u dot teal label=\"u\"\n"
                       "Say: \"One.\"\nmorph f.tex -> \"a = \\val{n} \\qquad \\textcolor{u}{b} = 2\"\nSay: \"Two |now|.\"\n@now morph n.value -> 5\n"
                       "Say: \"Three.\"\nhide f\nSay: \"Four.\"\nscene \"Again\"\nmark f tex tex=\"c = 1\"\nSay: \"Five.\"\n";
  Engine e(instant());
  e.keepBoard();
  played(e, lesson);
  std::string b = e.boardJson();
  CHECK(holds(b, "\"says\": 5"));
  CHECK(holds(b, "{\"say\": 0, \"cued\": false, \"tex\": \"a = 3\"}"));                                     // written before the first sentence: there as it starts
  CHECK(holds(b, "{\"say\": 1, \"cued\": false, \"tex\": \"a = 3 \\\\qquad \\\\textcolor{u}{b} = 2\"}"));   // the line between two sentences belongs to the second
  CHECK(holds(b, "{\"say\": 1, \"cued\": true, \"tex\": \"a = 5 \\\\qquad \\\\textcolor{u}{b} = 2\"}"));    // a number changed on a word: its value as it then was
  CHECK(holds(b, "{\"say\": 3, \"cued\": false, \"tex\": \"\"}"));                                          // hidden: nothing of it is on the stage
  CHECK(holds(b, "\"scene\": 0, \"id\": \"f\""));
  CHECK(holds(b, "\"scene\": 1, \"id\": \"f\""));                                                           // ids start fresh with a scene
  CHECK(holds(b, "{\"say\": 4, \"cued\": false, \"tex\": \"c = 1\"}"));
  CHECK(holds(b, "\"colours\": {\"u\": \"#"));                                                              // a part written in a thing's name wears that thing's colour

  Engine plain(instant()); // the board is not ink: the scene is what it was without it
  played(plain, lesson);
  CHECK(plain.readback(false) == e.readback(false));
  CHECK(holds(plain.boardJson(), "\"cards\": []")); // and an engine nobody asked keeps none
}

TEST_CASE("the stage says where the pointer goes, so the board can light what it keeps of that thing") {
  initFonts();
  Engine e(live());
  REQUIRE(e.loadText("mark a box label=\"alpha\"\nmark b box label=\"beta\"\n"
                     "Say: \"Of these two, look first at [a]alpha, which we will go on about for a good while yet.\"\n"));
  REQUIRE(untilPointerOn(e, "a"));
  bool told = false;
  for (auto &ev : e.timeline) told = told || ev.find(" point a") != std::string::npos;
  CHECK(told);
}

TEST_CASE("a name's {value} is worked out by the stage and follows it; braces that are writing stay writing") {
  Engine e(instant());
  played(e, "schema axes x=[0,10] y=[0,10]\n"
            "mark mu param value=4\nmark s param value=2\n"
            "mark mid dot x={mu} y=8 label=\"μ = {mu}\"\n"
            "mark sd dot x=2 y=2 label=\"σ = {s}, twice is {2*s}\"\n"
            "mark set dot x=8 y=8 label=\"S = {1, 2, 3}\"\n"
            "mark one dot x=8 y=5 label=\"{3} and {n + 1}\"\n"
            "mark c dot x=2 y=6 label=\"{choose(5, 2)} ways\"\n"
            "mark far dot x=5 y=2 label=\"{mid.x - sd.x} apart\"\n"
            "mark both dot x=5 y=5 label=\"the pair {mu, s}\"\n");
  CHECK(e.touchName("mid") == "μ = 4");
  CHECK(e.touchName("sd") == "σ = 2, twice is 4");
  CHECK(e.touchName("set") == "S = {1, 2, 3}");   // a set
  CHECK(e.touchName("one") == "{3} and {n + 1}"); // a number in braces, and a name nothing on the stage has
  CHECK(e.touchName("c") == "10 ways");           // a function of numbers is worked out too
  CHECK(e.touchName("far") == "2 apart");
  CHECK(e.touchName("both") == "the pair {mu, s}"); // a set of two things that have values is still a set
  std::string back = e.readback(false);
  CHECK(back.find("label=\"μ = {mu}\"") != std::string::npos); // the scene keeps the name as it was written (axiom 6)
  REQUIRE(e.appendText("morph mu.value -> 6\n"));
  e.runToEnd();
  for (int i = 0; i < 5; i++) e.update(1.f / 60);
  CHECK(e.touchName("mid") == "μ = 6");
  CHECK(e.touchName("far") == "4 apart");
}

TEST_CASE("a link's name and a card's head hold values too, and a number a name shows is on the stage for the words") {
  Engine e(instant());
  played(e, "mark n param value=3\nmark a box label=\"start\"\nmark b box label=\"end\"\n"
            "link l a -> b label=\"{n + 4} steps\"\n"
            "Say: \"It takes seven steps to get there.\"\nSay: \"Then it stops.\"\n");
  CHECK(e.touchName("l") == "7 steps");
  CHECK(!hasLint(e, "says \"seven\""));
  Engine raw(instant()); // the same words over a name that shows no seven are still told
  played(raw, "mark a box label=\"start\"\nmark b box label=\"end\"\nlink l a -> b label=\"some steps\"\n"
              "Say: \"It takes seven steps to get there.\"\nSay: \"Then it stops.\"\n");
  CHECK(hasLint(raw, "says \"seven\""));
}

// A point riding a density stood at 0.18 and the voice said 0 for it, in every sentence that read its height (a
// real lesson, 2026-12-09): the one height typed in that scene was a dot on the axis at y=0, so every height was
// taken for a whole number, also the one the curve gives. The tutor then saw its own sentence in the picture of
// its last frame and opened the next part by taking it back.
TEST_CASE("a number a thing gets from its curve, or from what it is built on, is said as it is, whatever was typed elsewhere") {
  Engine e(instant());
  played(e, "schema axes x=[0,7] y=[0,0.55]\nmark f path fn={0.5*exp(-0.5*x)} label=\"f\"\nmark v dot x=2 y=0 label=\"t\"\n"
            "mark p dot on=f x=2 label=\"\"\nmark hv label at=p label=\"height\" value={p.y}\n"
            "Say: \"Here it's {p.y}.\"\nSay: \"Out at |six|six it drops to {p.y}.\"\n@six morph p.x -> 6 1s\n"
            "Say: \"And the point on the axis is at {v.y}.\"\nSay: \"Done.\"\n");
  auto said = e.spokenLines();
  REQUIRE(said.size() == 4);
  CHECK(said[0] == "Here it's 0.18.");            // 0.5 e^-1, as the label beside it shows
  CHECK(said[1] == "Out at six it drops to 0.0249."); // and where the sentence's own cue takes it
  CHECK(said[2] == "And the point on the axis is at 0."); // a typed whole number is still a whole number
  CHECK(!hasLint(e, "says \"0\""));
  Engine built(instant()); // the same for a place built from other things: halfway between 0 and 1 is 0.5, not 1
  played(built, "schema plane x=[0,4] y=[0,4]\nmark A dot x=0 y=0 label=\"A\"\nmark B dot x=1 y=3 label=\"B\"\n"
                "mark M dot between=[A,B] label=\"M\"\nSay: \"The middle is at {M.x} across and {M.y} up.\"\nSay: \"Done.\"\n");
  CHECK(built.spokenLines().front() == "The middle is at 0.5 across and 1.5 up.");
}

TEST_CASE("a shaded area has a place of its own: a value written at it stands by it, and the pointer goes to it") {
  initFonts();
  Engine e(live());
  REQUIRE(e.loadText("schema axes x=[0,8] y=[0,0.6]\nmark f path fn={0.5*exp(-0.5*x)} label=\"f\"\n"
                     "mark r region of=f from=1 to=3 label=\"\"\n"
                     "mark A label at=r label=\"area\" value={integral(f, r.from, r.to)}\n"
                     "Say: \"Of everything under this curve, the chance is only this [r]shaded area, which we will go on about for a good while yet.\"\n"));
  REQUIRE(untilSaid(e, "r"));
  Rectangle area, value;
  REQUIRE(e.refBox("r", area)); // its middle, under the curve between 1 and 3 (it used to answer with the stage's corner)
  CHECK(area.x > 200);
  CHECK(area.y > 200);
  REQUIRE(e.refBox("A", value)); // so what is written at it stands beside it, on the stage
  CHECK(value.x > 40);
  CHECK(apartFrom({value.x + value.width / 2, value.y + value.height / 2}, area) < 120);
  CHECK(e.pointerOn() == "r"); // and "this shaded area" is gone round where it is (the pointer left for the corner)
  run(e, 0.4f);
  CHECK(apartFrom(e.pointerAt(), area) < 260);
  CHECK(e.pointerAt().y > 150);
}

// A row of cells wrote its name over itself from its left edge and did not count the name in its size. Two short
// rows stood one gap apart in the band over a plot, the two long names lay on each other, and the checker, which
// is given a row's box, said 100. A table was sized the same way.
TEST_CASE("the name over a row of cells or a table is part of its size: two long names never run into each other") {
  const std::string nameA = "a name much longer than its two cells", nameB = "another long name for two small cells";
  for (std::string cells : {"array items=[-1,1]", "table cols=2 cells=[1,2,3,4,5,6]"}) {
    CAPTURE(cells);
    Engine e(instant());
    played(e, "schema axes x=[-2,2] y=[-2,2]\nmark v vector dx=1 dy=1 label=\"v\"\n"
              "mark A " + cells + " label=\"" + nameA + "\"\nmark B " + cells + " label=\"" + nameB + "\"\n"
              "Say: \"Two of them over a plot.\"\n");
    Rectangle a, b;
    REQUIRE(e.refBox("A", a));
    REQUIRE(e.refBox("B", b));
    CHECK(a.y == doctest::Approx(b.y)); // side by side, as short blocks over a plot stand
    Rectangle na{a.x, a.y, rm::measure(nameA, 17).x, 26}, nb{b.x, b.y, rm::measure(nameB, 17).x, 26}; // the names, as drawn
    CHECK(!CheckCollisionRecs(na, nb));
    CHECK(a.width >= na.width); // and the box layout and the checker are given holds the name
    CHECK(b.width >= nb.width);
    CHECK(a.x + a.width <= b.x);
    CHECK(!offScreen(e));
  }
  Engine e(instant()); // the cells are as they were, in the middle of the wider block
  played(e, "schema axes x=[-2,2] y=[-2,2]\nmark v vector dx=1 dy=1 label=\"v\"\n"
            "mark A array items=[-1,1] label=\"" + nameA + "\"\nmark S array items=[1,2,3,4,5,6] label=\"six\"\n"
            "mark under brace of=A\nmark round enclose of=A\nSay: \"A long name and a short one.\"\n");
  Rectangle a, first, second, s, s0;
  REQUIRE(e.refBox("A", a));
  REQUIRE(e.refBox("A[0]", first));
  REQUIRE(e.refBox("A[1]", second));
  CHECK(first.width == doctest::Approx(second.width));
  CHECK(first.width < 80); // not stretched to the name's width
  CHECK(second.x == doctest::Approx(first.x + first.width));
  CHECK(first.x + first.width == doctest::Approx(a.x + a.width / 2).epsilon(0.001));
  REQUIRE(e.refBox("S", s)); // a name shorter than its cells changes nothing: the block is its cells
  REQUIRE(e.refBox("S[0]", s0));
  CHECK(s.width == doctest::Approx(6 * s0.width));
  CHECK(s0.x == doctest::Approx(s.x));
  place::Picture p = e.picture(); // a brace on the whole row is under its cells; a frame goes round the name too
  const place::Ink *under = anyInk(p, "under"), *round = anyInk(p, "round");
  REQUIRE(under);
  REQUIRE(round);
  CHECK(under->box.w < round->box.w * 0.7f);
  CHECK(round->box.w >= a.width);
}

// ---------------------------------------------------------------------------------------------------------------
// Changes still being proven (Features, engine.hpp): each has a name and is off until it has met its bar.

static EngineOptions with(const char *features) {
  EngineOptions o = instant();
  std::string unknown;
  REQUIRE(o.features.take(features, unknown));
  return o;
}

TEST_CASE("a change still being proven has a name: off unless asked for, an unknown name refused, on and off live") {
  Features none;
  CHECK(none.on().empty()); // nothing is on by itself
  std::string unknown;
  Features f;
  CHECK(f.take("names", unknown));
  CHECK(f.names);
  CHECK(f.on() == "names");
  CHECK(!f.take("names,nope", unknown)); // refused, and it says which
  CHECK(unknown == "nope");
  CHECK(f.take("", unknown)); // nothing asked for is no fault

  Engine e(instant());
  CHECK(!e.features().names);
  CHECK(e.setFeature("names", true));
  CHECK(e.features().names);
  CHECK(!e.setFeature("nope", true)); // no such feature: nothing changes
  CHECK(e.features().on() == "names");
  CHECK(e.featureLine("#!feature names off")); // the live line
  CHECK(!e.features().names);
  CHECK(e.featureLine("#!feature nope on")); // a line of this kind, though it switches nothing
  CHECK(e.features().on().empty());
  CHECK(!e.featureLine("#!touch on")); // another line is not its business
  CHECK(Engine(with("names")).features().names);
}

// ---- names that stand clear (Features::names). Each scene is a cause from the diagnosis of real lessons
// (research_notes/layout-ahead/names.md): with the switch off the checker finds the overlap, as released; with it
// on there is none.

static std::vector<std::string> overlapsSaid(Engine &e) {
  std::vector<std::string> msgs, found;
  e.layoutCheck(&msgs);
  for (auto &m : msgs)
    if (m.find("overlaps") != std::string::npos || m.find("passes through") != std::string::npos) found.push_back(m);
  return found;
}
static bool says(const std::vector<std::string> &msgs, const std::string &part) {
  for (auto &m : msgs) if (m.find(part) != std::string::npos) return true;
  return false;
}
static std::string all(const std::vector<std::string> &msgs) {
  std::string out;
  for (auto &m : msgs) out += m + "; ";
  return out;
}
static place::Rect nameBox(Engine &e, const std::string &id) {
  place::Picture p = e.picture();
  for (auto &i : p.ink) if (i.kind == place::Ink::Label && i.id == id) return i.box;
  FAIL("no name of " << id << " is drawn");
  return {};
}
static place::Rect bodyBox(Engine &e, const std::string &id) { // the thing itself: a body, or a shape's own ink
  place::Picture p = e.picture();
  for (auto &i : p.ink) if (i.kind != place::Ink::Label && i.id == id) return i.box;
  FAIL("nothing of " << id << " is drawn");
  return {};
}

static const char *kStackedDots = "schema numberline prop=min range=[2,12] bin=1\n"
                                  "mark a1 dot ride min=6 label=\"-1\"\nmark a2 dot ride min=7 label=\"0\"\n"
                                  "mark a3 dot ride min=7 label=\"0\"\nmark a4 dot ride min=8 label=\"+1\"\n";

TEST_CASE("names: on a number line the lower dot of a stack keeps its name out from under the dot above") {
  Engine released(instant());
  played(released, kStackedDots);
  CHECK(says(overlapsSaid(released), "dot 'a3' overlaps name of 'a2'")); // the name stood over its dot, where the next dot is
  Engine e(with("names"));
  played(e, kStackedDots);
  CHECK_MESSAGE(overlapsSaid(e).empty(), all(overlapsSaid(e)));
  place::Rect lower = nameBox(e, "a2"), dot = bodyBox(e, "a2"), top = nameBox(e, "a3"), topDot = bodyBox(e, "a3");
  CHECK(lower.center().y > dot.y - 2);       // beside its own dot
  CHECK(lower.center().y < dot.bottom() + 2);
  CHECK(top.bottom() <= topDot.y + 1);       // the top dot's name: over it, as every lone dot's still is
  place::Rect lone = nameBox(e, "a1"), loneDot = bodyBox(e, "a1");
  CHECK(lone.bottom() <= loneDot.y + 1);
  CHECK(std::fabs(lone.center().x - loneDot.center().x) < 2);
}

static const char *kNameInShape = "schema plane x=[-2.5,2.5] y=[-1.8,1.8] grid=false\n"
                                  "mark Q rect region x=0 y=0 w=2 h=2 label=\"Q1(0,0)\"\n";

TEST_CASE("names: a shape's name stays inside it, off the axis numbers that run through its middle") {
  Engine released(instant());
  played(released, kNameInShape);
  CHECK(says(overlapsSaid(released), "name of 'Q' overlaps the axis numbers"));
  Engine e(with("names"));
  played(e, kNameInShape);
  CHECK_MESSAGE(overlapsSaid(e).empty(), all(overlapsSaid(e)));
  place::Rect name = nameBox(e, "Q"), shape = bodyBox(e, "Q");
  CHECK(place::contains(shape, name, 1)); // still inside: a quarter of it, clear of both axes
  // a shape with nothing through it keeps its name where it always was
  const char *clear = "schema plane x=[-2.5,2.5] y=[-1.8,1.8] grid=false axes=false\nmark Q rect region x=1 y=0.8 w=2 h=1.2 label=\"Q1\"\n";
  Engine was(instant()), is(with("names"));
  played(was, clear);
  played(is, clear);
  CHECK(nameBox(was, "Q") == nameBox(is, "Q"));
}

static const char *kThinArea = "schema axes x=[145,195] y=[0,31] xlabel=\"height (cm)\" ylabel=\"people\"\n"
                               "mark f path fn={400/(8*sqrt(2*pi))*exp(-((x-170)^2)/128)} label=\"a smooth curve\"\n";

TEST_CASE("names: a shaded area too thin for its name has it just over the curve, not under the curve's line") {
  std::string thin = std::string(kThinArea) + "mark R region of=f from=180 to=195 color=orange label=\"taller than 180\"\n";
  Engine released(instant());
  played(released, thin);
  CHECK(says(overlapsSaid(released), "curve 'f' overlaps name of 'R'"));
  Engine e(with("names"));
  played(e, thin);
  CHECK_MESSAGE(overlapsSaid(e).empty(), all(overlapsSaid(e)));
  // an area with room keeps its name in its middle, at half its height
  std::string roomy = std::string(kThinArea) + "mark R region of=f from=160 to=180 color=orange label=\"most\"\n";
  Engine was(instant()), is(with("names"));
  played(was, roomy);
  played(is, roomy);
  CHECK(nameBox(was, "R") == nameBox(is, "R"));
  CHECK(overlapsSaid(is).empty());
}

static const char *kAtTheFoot = "schema axes x=[-4,4] y=[0,0.5] xlabel=\"heads, measured from the middle\" ylabel=\"chance per unit width\"\n"
                                "mark phi path fn={exp(-x^2/2)/sqrt(2*pi)} label=\"bell curve\"\n"
                                "mark m dot point x=0 y=0 label=\"32 heads\"\n";

TEST_CASE("names: a name by a plot's x-axis is on the stage: the room the subtitles once took is the stage's now") {
  Engine released(instant());
  played(released, kAtTheFoot);
  CHECK(says(overlapsSaid(released), "name of 'm' overlaps the axis numbers")); // every spot near it was "off the stage"
  Engine e(with("names"));
  played(e, kAtTheFoot);
  CHECK_MESSAGE(overlapsSaid(e).empty(), all(overlapsSaid(e)));
  place::Rect name = nameBox(e, "m"), dot = bodyBox(e, "m");
  CHECK(name.bottom() <= dot.y + 1); // above its dot, beside it: near, not flung to a far ring
  CHECK(dot.y - name.bottom() < 16);
}

static const char *kPointerLow = "schema axes x=[0,7] y=[0,0.55] xlabel=\"t: years the bulb lasts\" ylabel=\"f(t): density\"\n"
                                 "mark f path fn={0.5*exp(-0.5*x)} label=\"f(t)\"\nmark v dot x=6 y=0 label=\"t\"\n"
                                 "mark p dot on=f x=6 label=\"\"\nlink st line v -- p\n"
                                 "mark hv label at=p label=\"height f(t)\" value={p.y}\n";

TEST_CASE("names: a pointer's label sees the axis numbers and the curves, and takes a side clear of them") {
  Engine released(instant());
  played(released, kPointerLow);
  CHECK(says(overlapsSaid(released), "pointer 'hv' overlaps the axis numbers")); // under its thing: on the numbers
  Engine e(with("names"));
  played(e, kPointerLow);
  CHECK_MESSAGE(overlapsSaid(e).empty(), all(overlapsSaid(e)));
}

static const char *kGhostLine = "schema axes x=[0,4] y=[0,4]\nmark g path fn={x} label=\"\"\n"
                                "mark p dot x=2 y=1.92 label=\"P\"\nhide g\n";

TEST_CASE("names: a hidden thing's ghost is nothing to keep off, and its own name is placed after every shown one") {
  Engine released(instant());
  played(released, kGhostLine);
  place::Rect was = nameBox(released, "p"), dot = bodyBox(released, "p");
  Engine e(with("names"));
  played(e, kGhostLine);
  place::Rect is = nameBox(e, "p");
  CHECK(is.x >= dot.right());     // its first choice, up and to the right, though the ghost of g runs there
  CHECK(is.bottom() <= dot.y + 1);
  CHECK(!(was == is));            // as released the ghost's line kept it off that spot
  // two dots a hair apart, the first hidden: the shown one's name has the first choice now
  const char *pair = "schema axes x=[0,4] y=[0,4]\nmark q dot old x=2 y=2 label=\"Q\"\nmark p dot new x=2.03 y=2 label=\"P\"\nhide q\n";
  Engine first(instant()), last(with("names"));
  played(first, pair);
  played(last, pair);
  place::Rect shown = nameBox(last, "p"), its = bodyBox(last, "p");
  CHECK(shown.x >= its.right());
  CHECK(shown.bottom() <= its.y + 1);
  CHECK(!(nameBox(first, "p") == shown)); // as released the hidden dot's name was placed first and took it
}

// how far a name's middle stands from the line through an arrow, and how far past the arrow's tip along it
static void byTip(Engine &e, const std::string &id, float &along, float &aside) {
  place::Picture p = e.picture();
  place::Rect name = nameBox(e, id);
  const place::Ink *arrow = nullptr;
  for (auto &i : p.ink) if (i.kind == place::Ink::Link && i.id == id) arrow = &i;
  REQUIRE(arrow);
  REQUIRE(arrow->line.size() >= 2);
  place::Vec tail = arrow->line.front(), tip = arrow->line.back(), d = tip - tail, to = name.center() - tip;
  along = (d.x * to.x + d.y * to.y) / std::max(1.f, place::length(d));
  aside = std::fabs(d.x * to.y - d.y * to.x) / std::max(1.f, place::length(d));
}

TEST_CASE("names: an arrow's name stands beside its tip and turns with the arrow; a longer arrow along it runs clear") {
  // as the arrow turns its name keeps the same spot beside the tip: as released it stood up and to the right of
  // the tip whichever way the arrow pointed, so its distance from the arrow's line changed with the direction
  float along, aside, least = 1e9f, most = 0, wasLeast = 1e9f, wasMost = 0;
  for (const char *way : {"dx=-2 dy=-0.4", "dx=0.4 dy=2", "dx=2 dy=-0.8", "dx=-1.5 dy=1.5"}) {
    std::string arrow = std::string("schema plane x=[-3,3] y=[-3,3]\nmark v vector x=0 y=0 ") + way + " label=\"v\"\n";
    Engine released(instant()), e(with("names"));
    played(released, arrow);
    played(e, arrow);
    byTip(released, "v", along, aside);
    wasLeast = std::min(wasLeast, aside);
    wasMost = std::max(wasMost, aside);
    byTip(e, "v", along, aside);
    least = std::min(least, aside);
    most = std::max(most, aside);
    CHECK(std::fabs(along) < 12); // level with the tip
    CHECK(overlapsSaid(e).empty());
  }
  CHECK(most - least < 8);        // beside the arrow, about as far whichever way it points
  CHECK(wasMost - wasLeast > 10);
  // twice the arrow, drawn along it: the first arrow's name is not in its way
  const char *twice = "schema plane x=[-2,5] y=[-1,4]\nmark b1 vector x=0 y=0 dx=2 dy=1 label=\"b1\"\n"
                      "mark s1 vector x=0 y=0 dx=4 dy=2 label=\"2 b1\"\n";
  Engine e(with("names"));
  played(e, twice);
  CHECK_MESSAGE(overlapsSaid(e).empty(), all(overlapsSaid(e)));
}

// seconds the checker finds `message` while the scene plays (a live engine, a sixtieth of a second a frame)
static float secondsSaid(Engine &e, const std::string &message) {
  int frames = 0;
  for (int g = 0; g < 60 * 60 && !e.finished(); g++) {
    e.update(1.f / 60);
    if (says(overlapsSaid(e), message)) frames++;
  }
  for (int g = 0; g < 120; g++) { // and two seconds after its end
    e.update(1.f / 60);
    if (says(overlapsSaid(e), message)) frames++;
  }
  return frames / 60.f;
}

TEST_CASE("names: an arrow that arrives across a name and stays is left as soon as it has stopped, not ridden out") {
  // tip to tail: the second arrow starts at the first one's tip, across the name that stands beside it. Nothing
  // looks ahead yet, so the name is crossed for a moment; it leaves when the arrow has stopped growing through
  // it (three tenths of a second), where a line that might be passing is ridden out for six
  const char *scene = "schema plane x=[-2,5] y=[-1,4]\nmark s1 vector x=0 y=0 dx=4 dy=2 label=\"2 b1\"\n"
                      "Say: \"Stretch the first arrow to twice its length.\"\n"
                      "mark s2 vector x=4 y=2 dx=-1 dy=1 label=\"b2\"\nSay: \"Then add the other one, tip to tail.\"\n";
  EngineOptions o = live();
  o.features.names = true;
  Engine e(o);
  timed(e, scene);
  float crossed = secondsSaid(e, "vector 's2' overlaps name of 's1'");
  CHECK(crossed > 0);
  CHECK(crossed < 0.55f);
  CHECK(overlapsSaid(e).empty()); // and at rest nothing stands on anything
}

// ---- the stage looks ahead (Features::ahead, markup/ahead.cpp). What a stretch of the script will need is taken
// from its first content, and a thing placed by what else is there stands from the start where it will end. Each
// scene is a cause counted in real lessons (reports/Layout ahead preregistration.md): with the switch off the
// thing is pushed, as released; with it on it is not.

static EngineOptions liveWith(const char *features) {
  EngineOptions o = live();
  std::string unknown;
  REQUIRE(o.features.take(features, unknown));
  return o;
}
// how far `id` strays from where it stood when first asked, until the script has played out (and settled)
static float strays(Engine &e, const std::string &id) {
  Vector2 from = bodyCentre(e, id);
  float most = 0;
  for (int g = 0; g < 60 * 120 && !e.finished(); g++) {
    e.update(1.f / 60);
    Vector2 at = bodyCentre(e, id);
    most = std::max(most, std::hypot(at.x - from.x, at.y - from.y));
  }
  for (int g = 0; g < 60; g++) {
    e.update(1.f / 60);
    Vector2 at = bodyCentre(e, id);
    most = std::max(most, std::hypot(at.x - from.x, at.y - from.y));
  }
  return most;
}
// the same scene on a stage as released and on one that looks ahead: how far `id` strays after `said` has begun
static void straysBoth(const std::string &scene, const std::string &said, const std::string &id, float &released, float &ahead) {
  for (bool on : {false, true}) {
    Engine e(liveWith(on ? "ahead" : ""));
    timed(e, scene);
    REQUIRE(until(e, said, 0.5f));
    (on ? ahead : released) = strays(e, id);
  }
}

TEST_CASE("the switch `ahead` is a feature like any other") {
  Features f;
  std::string unknown;
  CHECK(f.take("ahead", unknown));
  CHECK(f.ahead);
  CHECK(!f.names);
  CHECK(f.on() == "ahead");
  CHECK(f.take("names", unknown));
  CHECK(f.on() == "names,ahead");
}

static const char *kFormulaOverPlot = "schema axes x=[0,4] y=[0,4]\nmark p dot x=2 y=2 label=\"p\"\n"
                                      "Say: \"Here is a point on the plane, and nothing else yet.\"\n"
                                      "mark f tex tex=\"y = \\frac{x^2}{2}\"\nSay: \"And here is the rule it obeys.\"\n";

TEST_CASE("ahead: a formula that arrives over a plot finds its room there: the plot does not move for it") {
  float released, ahead;
  straysBoth(kFormulaOverPlot, "Here is a point", "p", released, ahead);
  CHECK(released > 20); // as released the band grows when the formula comes, and the plot slides down under it
  CHECK(ahead < 1);
  // and the formula does not stand on the plot for a moment as it lands
  Engine was(liveWith("")), is(liveWith("ahead"));
  timed(was, kFormulaOverPlot);
  timed(is, kFormulaOverPlot);
  CHECK(secondsSaid(was, "formula 'f' overlaps the plot") > 0);
  CHECK(secondsSaid(is, "formula 'f' overlaps the plot") == 0);
}

static const char *kRowFills = "mark a box label=\"first\"\nSay: \"One box stands here, by itself for now.\"\n"
                               "mark b box label=\"second\"\nSay: \"A second one comes to stand beside it.\"\n"
                               "mark c box label=\"the third and widest\"\nSay: \"And a third.\"\n";

TEST_CASE("ahead: a box in a row stands from the start where the row ends, at the size the row ends at") {
  float released, ahead;
  straysBoth(kRowFills, "One box", "a", released, ahead);
  CHECK(released > 40); // the row closes up round each newcomer
  CHECK(ahead < 1);
}

TEST_CASE("ahead: a scene is drawn from its first content at the scale it ends at") {
  // a dozen messages are more than the stage is tall: the whole conversation is drawn smaller for them
  std::string scene = "schema sequence\nmark you box label=\"you\"\nmark shop box label=\"shop\"\nlink m0 arrow you -> shop label=\"hello\"\n"
                      "Say: \"You greet the shop, and that is all so far.\"\n";
  for (int k = 1; k <= 12; k++) scene += "link m" + std::to_string(k) + " arrow " + (k % 2 ? "shop -> you" : "you -> shop") + " label=\"and again\"\n";
  scene += "Say: \"Twelve more messages go back and forth.\"\n";
  float early[2], late[2];
  for (bool on : {false, true}) {
    Engine e(liveWith(on ? "ahead" : ""));
    timed(e, scene);
    REQUIRE(until(e, "You greet", 0.5f));
    early[on] = e.scaleNow();
    runOut(e);
    late[on] = e.scaleNow();
  }
  CHECK(early[0] > late[0] * 1.2f); // as released it is drawn large, and shrinks when the rest comes
  CHECK(early[1] == doctest::Approx(late[1]).epsilon(0.01));
  CHECK(late[1] == doctest::Approx(late[0]).epsilon(0.01)); // and the scene ends as it always did
}

static const char *kGraphGrows = "schema graph\nmark a box label=\"read\"\nmark b box label=\"parse\"\nSay: \"Two steps, not yet joined.\"\n"
                                 "link l arrow a -> b\nmark c box label=\"check\"\nlink m arrow b -> c\nSay: \"Joined, and a third after them.\"\n"
                                 "mark d box label=\"emit\"\nlink n arrow c -> d\nlink o arrow a -> d\nSay: \"And a fourth, reached two ways.\"\n";

TEST_CASE("ahead: a graph is laid out as it will be: its nodes do not travel as links come") {
  float released, ahead;
  straysBoth(kGraphGrows, "Two steps", "a", released, ahead);
  CHECK(released > 40);
  CHECK(ahead < 1);
}

static const char *kLineGrows = "schema axes x=[0,4] y=[0,4]\nmark p dot x=1 y=1 label=\"\"\n"
                                "mark A array items=[1,2,3] label=\"A\"\nmark f tex tex=\"a = 1\"\nmark g tex tex=\"b = 2\"\nmark h tex tex=\"c = 3\"\n"
                                "Say: \"Four things stand in a row over the plot.\"\n"
                                "morph f.tex -> \"a = 1 + 2 + 3 + 4 + 5 + 6 + 7\" 0.5s\nSay: \"One of them is written out at length.\"\n"
                                "morph f.tex -> \"a = 28\" 0.5s\nSay: \"And then it is short again.\"\n";

TEST_CASE("ahead: a row keeps room for the longest line a formula holds: its neighbours are not pushed when it grows") {
  float released, ahead;
  straysBoth(kLineGrows, "Four things", "g", released, ahead);
  CHECK(released > 20); // the longer line pushes what stands beside it, and the shorter one lets it back
  CHECK(ahead < 1);
  Engine e(liveWith("ahead"));
  timed(e, kLineGrows);
  CHECK(secondsSaid(e, "formula 'f' overlaps") == 0); // standing still, the neighbour is not written over either
  // the same when it grows on one word of a sentence and is short again on another: no sentence ever finds it long
  const char *within = "schema axes x=[0,4] y=[0,4]\nmark p dot x=1 y=1 label=\"\"\n"
                       "mark A array items=[1,2,3] label=\"A\"\nmark f tex tex=\"a = 1\"\nmark g tex tex=\"b = 2\"\nmark h tex tex=\"c = 3\"\n"
                       "Say: \"Four things stand in a row over the plot.\"\n"
                       "Say: \"One of them is |long|written out at length, and then it is |short|short again.\"\n"
                       "@long morph f.tex -> \"a = 1 + 2 + 3 + 4 + 5 + 6 + 7\" 0.3s\n@short morph f.tex -> \"a = 28\" 0.3s\n"
                       "Say: \"And that is all there is to it.\"\n";
  Engine w(liveWith("ahead"));
  timed(w, within);
  CHECK(secondsSaid(w, "formula 'f' overlaps") == 0);
}

TEST_CASE("ahead: a scene on its way out keeps its places while it fades") {
  // the row above has room for the long line; laid out for what is left at the scene's end it would close up.
  // The next stretch begins with the `scene` line, while the old picture is still fading
  std::string two = std::string(kLineGrows) + "scene \"Another\"\nmark z box label=\"z\"\nSay: \"Something else.\"\n";
  Engine e(liveWith("ahead"));
  timed(e, two);
  REQUIRE(until(e, "And then it is short", 0.5f));
  Vector2 stood = bodyCentre(e, "g");
  float most = 0;
  for (int g = 0; g < 60 * 30 && e.sayingNow().find("Something else") == std::string::npos; g++) {
    e.update(1.f / 60);
    place::Picture p = e.picture();
    if (!body(p, "g")) continue; // gone with its scene
    Vector2 at = bodyCentre(e, "g");
    most = std::max(most, std::hypot(at.x - stood.x, at.y - stood.y));
  }
  CHECK(most < 1);
}

TEST_CASE("ahead: what is known ends at the next part: a part is one answer, and the next is not written yet") {
  // two parts of one scene. While the first is played the row is laid out for the first alone: as the app plays
  // it, which holds no more than that part. The second part's box makes the row move once, when that part begins
  const char *first = "part \"One\"\nmark a box label=\"first\"\nSay: \"One box.\"\nmark b box label=\"second\"\nSay: \"And another.\"\n";
  std::string both = std::string(first) + "part \"Two\"\nmark c box label=\"third\"\nSay: \"A third, in the next part.\"\n";
  Engine alone(liveWith("ahead")), joined(liveWith("ahead"));
  timed(alone, first);
  timed(joined, both);
  REQUIRE(until(alone, "One box", 0.5f));
  REQUIRE(until(joined, "One box", 0.5f));
  CHECK(samePlace(bodyCentre(alone, "a"), bodyCentre(joined, "a"))); // the second part is not looked at
  REQUIRE(until(joined, "A third", 1.5f));
  CHECK(!samePlace(bodyCentre(alone, "a"), bodyCentre(joined, "a"))); // until it is being played
}

TEST_CASE("ahead: lines that arrive while a sentence is said join when it is over, and end as the whole script does") {
  const char *first = "mark a box label=\"first\"\nSay: \"One box stands here, by itself for now.\"\n";
  const char *second = "mark b box label=\"second\"\nSay: \"A second one comes to stand beside it.\"\n";
  Engine e(liveWith("ahead")), whole(liveWith("ahead"));
  timed(whole, std::string(first) + second);
  timed(e, first);
  REQUIRE(until(e, "One box", 0.5f));
  Vector2 stood = bodyCentre(e, "a");
  e.appendText(second); // the tutor has written on, mid-sentence
  for (int g = 0; g < 30; g++) e.update(1.f / 60);
  REQUIRE(e.sayingNow().find("One box") != std::string::npos);
  CHECK(samePlace(bodyCentre(e, "a"), stood)); // nothing shifts under the voice for what is still to come
  runOut(e);
  runOut(whole);
  CHECK(samePlace(bodyCentre(e, "a"), bodyCentre(whole, "a")));
  CHECK(samePlace(bodyCentre(e, "b"), bodyCentre(whole, "b")));
}

TEST_CASE("ahead: a stage sought to the middle of a stretch stands as one that played to there") {
  Engine played(liveWith("ahead")), sought(liveWith("ahead"));
  timed(played, kRowFills);
  timed(sought, kRowFills);
  REQUIRE(until(played, "A second one", 0.5f));
  sought.seekStep(sought.stepAtLine(4)); // the second sentence's line
  run(sought, 0.5f);
  CHECK(samePlace(bodyCentre(played, "a"), bodyCentre(sought, "a")));
  CHECK(samePlace(bodyCentre(played, "b"), bodyCentre(sought, "b")));
}

TEST_CASE("ahead: the scene reads back the same, and a stage that is no stage looks at nothing") {
  for (const char *scene : {kFormulaOverPlot, kRowFills, kGraphGrows, kLineGrows}) {
    Engine was(liveWith("")), is(liveWith("ahead"));
    timed(was, scene);
    timed(is, scene);
    runOut(was);
    runOut(is);
    CHECK(was.readback(false) == is.readback(false)); // what the script says is what it said (axiom 6)
    Engine check(with("ahead")); // an instant engine (a check, a cover's last frame) has no future to look at
    played(check, scene);
    Engine plain(instant());
    played(plain, scene);
    CHECK(check.layoutCheck().score == plain.layoutCheck().score);
  }
}

// the most a piece of ink moves or changes size between two frames, until the script has played out. `what` is a
// body's id, or the words the checker has for something that is no body ("the title of view 'left'")
static float fastestStep(Engine &e, const std::string &what) {
  auto boxOf = [&](place::Rect &out) {
    place::Picture p = e.picture();
    for (auto &i : p.ink)
      if ((i.kind == place::Ink::Body && i.id == what) || i.what == what) { out = i.box; return true; }
    return false;
  };
  place::Rect was, now;
  bool seen = boxOf(was);
  float most = 0;
  for (int g = 0; g < 60 * 120 && !e.finished(); g++) {
    e.update(1.f / 60);
    if (!boxOf(now)) continue;
    if (seen) most = std::max({most, std::fabs(now.x - was.x), std::fabs(now.y - was.y), std::fabs(now.w - was.w), std::fabs(now.h - was.h)});
    was = now;
    seen = true;
  }
  return most;
}
static void fastestBoth(const std::string &scene, const std::string &said, const std::string &what, float &released, float &ahead) {
  for (bool on : {false, true}) {
    Engine e(liveWith(on ? "ahead" : ""));
    timed(e, scene);
    REQUIRE(until(e, said, 0.5f));
    (on ? ahead : released) = fastestStep(e, what);
  }
}

TEST_CASE("ahead: a thing placed by a number is where its number is at every frame, however fast the number goes") {
  // (a first build eased a thing whose place leapt, and could not tell a leap from a number going fast: a dot
  // trailed its own morph by 200 px, and a point left the curve it rides. A thing placed by a number follows it at
  // once, as it always has)
  const char *line = "schema numberline prop=v range=[0,12]\nmark a dot v=1 label=\"a\"\nSay: \"One value on the line.\"\n"
                     "morph a.v -> 11 0.5s\nSay: \"It slides far out.\"\n";
  const char *rider = "schema axes x=[0,10] y=[0,10]\nmark f path fn={x*x/10} label=\"\"\nmark k param value=1\n"
                      "mark a dot on=f x={k} label=\"a\"\nSay: \"A point on a curve.\"\nmorph k.value -> 9 0.5s\nSay: \"It runs up the curve.\"\n";
  for (const char *scene : {line, rider})
    for (float dt : {1.f / 60, 1.f / 30}) {
      Engine was(liveWith("")), is(liveWith("ahead"));
      timed(was, scene);
      timed(is, scene);
      float apart = 0, went = 0;
      bool seen = false;
      Vector2 from{0, 0};
      for (int i = 0; i < (int)std::lround(8 / dt); i++) {
        was.update(dt);
        is.update(dt);
        if (!hasBody(was, "a") || !hasBody(is, "a")) continue; // (it arrives on its word)
        Vector2 a = bodyCentre(was, "a"), b = bodyCentre(is, "a");
        if (!seen) from = a;
        seen = true;
        apart = std::max(apart, std::hypot(a.x - b.x, a.y - b.y));
        went = std::max(went, std::hypot(a.x - from.x, a.y - from.y));
      }
      CHECK(went > 300);  // it did cross the stage
      CHECK(apart < 1.f); // and was never anywhere but where the released stage has it
    }
}

TEST_CASE("ahead: the plan is a floor, never a ceiling: what it did not see is still fitted") {
  // a learner's slider makes a formula four times as tall over a plot: no plan knows of that
  const char *scene = "schema axes x=[0,4] y=[0,4]\nmark p dot x=2 y=3.8 label=\"\"\nmark s param value=38 range=[38,150] set=learner label=\"size\"\n"
                      "mark f tex tex=\"y = \\frac{x^2}{2}\" size={s}\nSay: \"A rule over a plot, as large as you like.\"\n";
  Rectangle stands[2];
  float scale[2];
  for (int on = 0; on < 2; on++) {
    Engine e(liveWith(on ? "ahead" : ""));
    timed(e, scene);
    runOut(e);
    const float tall = inkBox(e, "f").height;
    for (float x = 0; x < 1280; x += 4) e.pointer({x, 700}, true);
    e.pointer({1279, 700}, false);
    run(e, 3);
    CAPTURE(on);
    CHECK(inkBox(e, "f").height > 3 * tall);
    CHECK(overlapsSaid(e).empty()); // (with the band held to the plan's height the formula lay on the plot and its dot)
    stands[on] = inkBox(e, "f");
    scale[on] = e.scaleNow();
  }
  CHECK(scale[0] < 0.9f); // the whole stage is drawn smaller for it,
  CHECK(scale[1] == doctest::Approx(scale[0]).epsilon(0.01)); // by as much as the released stage is,
  CHECK(std::fabs(stands[1].y - stands[0].y) < 2);            // and the formula stands where the released stage has it
}

TEST_CASE("ahead: a second script on one stage is planned by itself; a second scene keeps no room for the first one's things") {
  // the app's stage plays a new chat's opening and then the lesson: the lesson's plan is not the opening's
  Engine twice(liveWith("ahead")), fresh(liveWith("ahead"));
  timed(twice, kGraphGrows);
  runOut(twice);
  timed(twice, kRowFills);
  timed(fresh, kRowFills);
  REQUIRE(until(twice, "One box", 0.5f));
  REQUIRE(until(fresh, "One box", 0.5f));
  CHECK(samePlace(bodyCentre(twice, "a"), bodyCentre(fresh, "a"))); // (from its first content: laid out from the other script's planner it stood 21 px off)
  runOut(twice);
  runOut(fresh);
  for (const char *id : {"a", "b", "c"}) CHECK(samePlace(bodyCentre(twice, id), bodyCentre(fresh, id)));
  CHECK(twice.scaleNow() == doctest::Approx(fresh.scaleNow()).epsilon(0.005));

  // the same name in the next scene is another thing: a card that was six lines tall in the first scene leaves
  // no room over a plot in the second
  const std::string second = "scene \"two\"\nschema axes x=[0,4] y=[0,4]\nmark p dot x=2 y=2 label=\"\"\n"
                             "mark note tex tex=\"y = x\"\nSay: \"A plot under one short rule.\"\n";
  const std::string first = "mark note tex tex=\"\\begin{aligned} a &= 1 \\\\ b &= 2 \\\\ c &= 3 \\\\ d &= 4 \\\\ e &= 5 \\\\ f &= 6 \\end{aligned}\"\n"
                            "Say: \"Six lines stand here.\"\n";
  Engine after(liveWith("ahead")), alone(liveWith("ahead"));
  timed(after, first + second);
  timed(alone, second);
  runOut(after);
  runOut(alone);
  CHECK(inkBox(after, "p").y == doctest::Approx(inkBox(alone, "p").y).epsilon(0.01));
  CHECK(after.scaleNow() == doctest::Approx(alone.scaleNow()).epsilon(0.005));
}

TEST_CASE("ahead: a pile that closes up as more arrive shrinks, it does not snap") {
  const char *scene = "schema numberline prop=v range=[0,4] bin=1\nmark a dot v=2 label=\"\"\nmark b dot v=2 label=\"\"\nmark c dot v=1 label=\"\"\n"
                      "Say: \"Three samples, each a round dot.\"\n"
                      "each k in 1..60: mark d{k} dot v=2 label=\"\"\nSay: \"Sixty more land on the same value.\"\n";
  float released, ahead;
  fastestBoth(scene, "Three samples", "c", released, ahead);
  CHECK(released > 8); // the dot is a quarter of its size from one frame to the next
  CHECK(ahead < 4);
  // and the stage is drawn no smaller for it: the column is never taller than its room on the way
  Engine was(liveWith("")), is(liveWith("ahead"));
  timed(was, scene);
  timed(is, scene);
  runOut(was);
  runOut(is);
  CHECK(samePlace(bodyCentre(was, "c"), bodyCentre(is, "c")));
}

TEST_CASE("ahead: a view given another share of the stage travels there with what it holds") {
  // the second view comes in the next part, which nobody could know of: the first has to make room when it
  // arrives. Its own furniture then moves as its things do
  const char *scene = "part \"One\"\nschema left axes x=[0,4] y=[0,4] label=\"left\"\nmark a dot x=2 y=2 label=\"\"\nSay: \"One view, alone on the stage.\"\n"
                      "part \"Two\"\nschema right axes x=[0,4] y=[0,4] label=\"right\"\nmark b dot x=2 y=2 label=\"\"\nSay: \"A second view comes to stand with it.\"\n";
  float released, ahead;
  fastestBoth(scene, "One view", "the plot 'left'", released, ahead);
  CHECK(released > 100);       // half its width from one frame to the next
  CHECK(ahead < released / 4);
}

static const char *kViewToCome = "schema left axes x=[0,4] y=[0,4] label=\"left\"\nmark p dot x=2 y=2 label=\"\"\nSay: \"One plot, with a point in it.\"\n"
                                 "schema right axes x=[0,4] y=[0,4] label=\"right\"\nmark q dot x=1 y=3 label=\"\"\nSay: \"And a second plot beside it.\"\n";

TEST_CASE("ahead: a view keeps the share of the stage it will have when the others have come") {
  float released, ahead;
  straysBoth(kViewToCome, "One plot", "p", released, ahead);
  CHECK(released > 100); // the first plot has the whole stage until the second takes half of it
  CHECK(ahead < 1);
  // and a scene's own plot, which becomes a view when a named one joins it
  const char *own = "schema axes x=[0,4] y=[0,4]\nmark p dot x=2 y=2 label=\"\"\nSay: \"One plot, with a point in it.\"\n"
                    "schema steps graph label=\"the steps\"\nmark a box label=\"read\"\nmark b box label=\"write\"\nlink l arrow a -> b\nSay: \"And two steps beside it.\"\n";
  straysBoth(own, "One plot", "p", released, ahead);
  CHECK(released > 100);
  CHECK(ahead < 1);
}

TEST_CASE("ahead: a formula that will have a picture under it stands over it from the start") {
  const char *scene = "mark f tex tex=\"a^2 + b^2 = c^2\"\nSay: \"A formula, alone on the stage for now.\"\n"
                      "mark t box label=\"a right triangle\"\nSay: \"And the thing it is about.\"\n";
  float released, ahead;
  straysBoth(scene, "A formula", "f", released, ahead);
  CHECK(released > 100); // alone it fills the middle of the stage, and goes up when the box comes
  CHECK(ahead < 1);
}

TEST_CASE("ahead: the parties to a conversation stand from the start where they stand when all have come") {
  const char *scene = "schema sequence\nmark you box label=\"you\"\nmark shop box label=\"shop\"\nlink ask arrow you -> shop label=\"order\"\n"
                      "Say: \"You send the shop an order.\"\nmark bank box label=\"bank\"\nlink pay arrow shop -> bank label=\"charge\"\nSay: \"The shop asks the bank.\"\n";
  float released, ahead;
  straysBoth(scene, "You send", "you", released, ahead);
  CHECK(released > 40);
  CHECK(ahead < 1);
}

TEST_CASE("ahead: a plot opens at the scale it keeps, also when its band will be tall") {
  // five lines over a plot are more than the band's share: the whole stage is drawn smaller for them. Known from
  // the start, that is how the scene opens: it is not seen shrinking while nothing has happened yet
  const char *scene = "schema axes x=[0,4] y=[0,4]\nmark p dot x=0.5 y=3.5 label=\"\"\nSay: \"A point on the plane, and nothing else yet.\"\n"
                      "mark f tex tex=\"\\begin{aligned} a &= 1 \\\\ b &= 2 \\\\ c &= 3 \\\\ d &= 4 \\\\ e &= 5 \\\\ g &= 6 \\end{aligned}\"\n"
                      "Say: \"Six lines stand over it.\"\n";
  Engine e(liveWith("ahead"));
  timed(e, scene);
  e.update(1.f / 60);
  e.update(1.f / 60); // its first frames
  CHECK(strays(e, "p") < 1);
}

static place::Rect linkBox(Engine &e, const std::string &id) {
  place::Picture p = e.picture();
  for (auto &i : p.ink) if (i.kind == place::Ink::Link && i.id == id) return i.box;
  FAIL("no link " << id);
  return {};
}
static bool sameBox(place::Rect a, place::Rect b) {
  return std::fabs(a.x - b.x) < 1.5f && std::fabs(a.y - b.y) < 1.5f && std::fabs(a.w - b.w) < 1.5f && std::fabs(a.h - b.h) < 1.5f;
}

TEST_CASE("ahead: a link takes from the start the way it will take when the graph is whole") {
  // a long link is led round what stands between its ends: which way depends on everything else in the graph
  const char *led = "schema graph\nmark a box label=\"read\"\nmark b box label=\"parse\"\nmark c box label=\"check\"\nmark d box label=\"emit\"\n"
                    "link l arrow a -> b\nlink m arrow b -> c\nlink n arrow c -> d\nlink far arrow a -> d\nSay: \"Four steps in a row, and one way past two of them.\"\n"
                    "mark e box label=\"log\"\nlink x arrow b -> e\nlink y arrow e -> d\nSay: \"A fifth step, off to the side, changes where everything stands.\"\n";
  Engine e(liveWith("ahead"));
  timed(e, led);
  REQUIRE(until(e, "Four steps", 1.5f));
  place::Rect early = linkBox(e, "far");
  runOut(e);
  CHECK(sameBox(early, linkBox(e, "far")));
  // and a graph that ends as a ring has no ways at all: its links run straight from the first one on
  const char *ring = "schema graph\nmark a box label=\"rain\"\nmark b box label=\"river\"\nlink l arrow a -> b\nSay: \"Rain feeds the river.\"\n"
                     "mark c box label=\"sea\"\nlink m arrow b -> c\nlink n arrow c -> a\nSay: \"The river the sea, and the sea the rain.\"\n";
  Engine r(liveWith("ahead"));
  timed(r, ring);
  REQUIRE(until(r, "Rain feeds", 1.5f));
  early = linkBox(r, "l");
  runOut(r);
  CHECK(sameBox(early, linkBox(r, "l")));
}

TEST_CASE("ahead: a note that comes and goes within the stretch has its room from the start") {
  // a brace under a formula over a plot, shown for one sentence and hidden again: at the stretch's end it takes no
  // room, and the band laid out for that end alone left the brace's name on the plot for as long as it was shown
  const char *scene = "schema axes x=[0,4] y=[0,4]\nmark p dot x=2 y=2 label=\"\"\nmark f tex tex=\"y = \\textcolor{slope}{m} x + b\"\n"
                      "Say: \"A line, and the number that tilts it.\"\n@slope mark br brace of=f[slope] label=\"rise over run\"\n"
                      "Say: \"This one is the slope of the line.\"\nhide br\nSay: \"And that is all there is to it for now.\"\n";
  for (bool on : {false, true}) {
    Engine e(liveWith(on ? "ahead" : ""));
    timed(e, scene);
    CHECK(secondsSaid(e, "name of brace 'br' overlaps the plot") < 0.1f); // (as released it is pushed clear at once)
  }
  float released, ahead;
  straysBoth(scene, "A line", "p", released, ahead);
  CHECK(released > 10); // as released the plot is pushed down when the brace comes
  CHECK(ahead < 1);
  // the same within one sentence: shown on one word and hidden on another
  const char *within = "schema axes x=[0,4] y=[0,4]\nmark p dot x=2 y=2 label=\"\"\nmark f tex tex=\"y = \\textcolor{slope}{m} x + b\"\n"
                       "Say: \"A line, and the number that tilts it.\"\n@slope mark br brace of=f[slope] label=\"rise over run\"\n@gone hide br\n"
                       "Say: \"This is the |slope|slope of the line, and now it is |gone|gone again.\"\nSay: \"And that is all there is to it for now.\"\n";
  straysBoth(within, "A line", "p", released, ahead);
  CHECK(released > 10);
  CHECK(ahead < 1);
  Engine w(liveWith("ahead"));
  timed(w, within);
  CHECK(secondsSaid(w, "name of brace 'br' overlaps the plot") < 0.1f); // no sentence finds it shown, and it still has its room
}

// with the stage looking ahead, while the sentence starting `said` is said: where `a` begins, and the room between
// it and `b` to its right
static float leftAhead(const std::string &scene, const std::string &said, const std::string &a) {
  Engine e(liveWith("ahead"));
  timed(e, scene);
  REQUIRE(until(e, said, 0.5f));
  return inkBox(e, a).x;
}
static float roomAhead(const std::string &scene, const std::string &said, const std::string &a, const std::string &b) {
  Engine e(liveWith("ahead"));
  timed(e, scene);
  REQUIRE(until(e, said, 0.5f));
  Rectangle left = inkBox(e, a);
  return inkBox(e, b).x - (left.x + left.width);
}

TEST_CASE("ahead: a link's name that is taken off again has its room from the start") {
  // a row of two boxes joined by a link: the link's name pushes them apart, and without it they close up again
  const char *scene = "schema free\nmark a box label=\"water\"\nmark b box label=\"steam\"\nlink l arrow a -> b\nSay: \"Water turns to steam.\"\n"
                      "link l arrow a -> b label=\"at a hundred degrees, at sea level\"\nSay: \"That takes heat.\"\n"
                      "link l arrow a -> b label=\"\"\nSay: \"And that is the whole story.\"\n";
  float released, ahead;
  straysBoth(scene, "Water turns", "a", released, ahead);
  CHECK(released > 5);
  CHECK(ahead < 1);
  // standing still, the two leave the name the room it will take: more than they stand apart when it never comes
  const char *unnamed = "schema free\nmark a box label=\"water\"\nmark b box label=\"steam\"\nlink l arrow a -> b\nSay: \"Water turns to steam.\"\n"
                        "Say: \"That takes heat.\"\nSay: \"And that is the whole story.\"\n";
  CHECK(roomAhead(scene, "Water turns", "a", "b") > roomAhead(unnamed, "Water turns", "a", "b") + 100);
  // and in a graph, where a link's name sets how far apart its two columns stand
  const char *graph = "schema graph\nmark a box label=\"read\"\nmark b box label=\"parse\"\nmark c box label=\"emit\"\nlink l arrow a -> b\nlink m arrow b -> c\n"
                      "Say: \"Reading comes before parsing.\"\nlink l arrow a -> b label=\"one token at a time, and never more than one\"\nSay: \"A token at a time.\"\n"
                      "link l arrow a -> b label=\"\"\nSay: \"And that is the whole pipeline.\"\n";
  straysBoth(graph, "Reading comes", "a", released, ahead);
  CHECK(released > 5);
  CHECK(ahead < 1);
  const char *plain = "schema graph\nmark a box label=\"read\"\nmark b box label=\"parse\"\nmark c box label=\"emit\"\nlink l arrow a -> b\nlink m arrow b -> c\n"
                      "Say: \"Reading comes before parsing.\"\nSay: \"A token at a time.\"\nSay: \"And that is the whole pipeline.\"\n";
  CHECK(roomAhead(graph, "Reading comes", "a", "b") > roomAhead(plain, "Reading comes", "a", "b") + 20);
}

TEST_CASE("ahead: a brace beside a graph that is hidden again has its room from the start") {
  const char *scene = "schema graph\nmark a box label=\"first input\"\nmark b box label=\"second input\"\nmark c box label=\"their sum\"\n"
                      "link l arrow a -> c\nlink m arrow b -> c\nSay: \"Two inputs feed a sum.\"\n"
                      "mark br brace of=[a,b] label=\"what the layer is given\"\nSay: \"These two are what it is given.\"\nhide br\nSay: \"And the sum is what it gives.\"\n";
  float released, ahead;
  straysBoth(scene, "Two inputs", "c", released, ahead);
  CHECK(released > 5);
  CHECK(ahead < 1);
  // the graph stands in from the stage's edge by the room the brace will take, from its first sentence
  const char *bare = "schema graph\nmark a box label=\"first input\"\nmark b box label=\"second input\"\nmark c box label=\"their sum\"\n"
                     "link l arrow a -> c\nlink m arrow b -> c\nSay: \"Two inputs feed a sum.\"\n"
                     "Say: \"These two are what it is given.\"\nSay: \"And the sum is what it gives.\"\n";
  CHECK(leftAhead(scene, "Two inputs", "a") > leftAhead(bare, "Two inputs", "a") + 20);
}

TEST_CASE("ahead: a stretch met before a formula of it had a size is played again once it has one") {
  // Live, a formula nobody has set yet is asked of the typesetter and answered some frames later. Until then the
  // stretch's room is not known; once it is, the stage has it as if the formula had been set all along. (The
  // formula is one no run has set before, or the answer would come at once from what is kept of earlier runs.)
  long stamp = (long)(std::chrono::system_clock::now().time_since_epoch().count() % 100000000);
  std::string scene = "schema axes x=[0,4] y=[0,4]\nmark p dot x=2 y=2 label=\"\"\nSay: \"A point on the plane, and nothing else yet.\"\n"
                      "mark f tex tex=\"u_{" + std::to_string(stamp) + "} = 1\"\nSay: \"A formula stands over it now.\"\n";
  Engine e(liveWith("ahead"));
  REQUIRE(e.loadText(scene)); // not typeset beforehand
  e.update(0);
  CHECK(!e.knowsAhead());
  for (int tries = 0; tries < 2000 && !e.knowsAhead(); tries++) { // the typesetter answers within seconds
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
    e.update(0);
  }
  REQUIRE(e.knowsAhead());
  for (int g = 0; g < 30; g++) e.update(1.f / 60); // the plot goes to the place it will keep
  CHECK(strays(e, "p") < 1);
}

TEST_CASE("ahead: a graph with a note beside it is not drawn larger and tighter round after round") {
  // a flow fills the room it is given, less what a brace beside it takes: at any scale it looks a little small.
  // A scale that followed it round after round ended at its largest, the boxes so close that a link's name lay on
  // them for as long as the graph stood
  const char *scene = "schema graph\nmark F box label=\"forces on a part\"\nmark S box label=\"stress in it\"\nmark E box label=\"strain, its stretch\"\n"
                      "mark Y box label=\"yield\"\nmark K box label=\"fracture\"\nlink a1 arrow F -> S\nlink a2 arrow S -> E label=\"Hooke\"\n"
                      "link a3 arrow E -> Y label=\"too far\"\nlink a4 arrow Y -> K\nSay: \"Forces cause stress, stress causes strain, and past a point the part yields and breaks.\"\n"
                      "mark n brace of=[S,E] label=\"seen\"\nSay: \"The first half you have seen.\"\n";
  Engine e(liveWith("ahead"));
  timed(e, scene);
  CHECK(secondsSaid(e, "overlaps label of link") == 0);
  CHECK(e.scaleNow() < 1.2f);
}

TEST_CASE("a script cut into beats as a lesson being given sends them") {
  const char *script = "part \"One\"\ntitle \"Why?\"\nmark a box label=\"a\"\nSay: \"One two three.\"\n@two mark b box label=\"b\"\n"
                       "Say: \"Four five six seven eight nine.\"\nmark c box label=\"c\"\nSay: \"Ten.\"\n"
                       "part \"Two\"\nmark d box label=\"d\"\nsay: \"Eleven twelve.\"\n";
  std::vector<mk::Beat> beats = mk::asWritten(script, 2);
  REQUIRE(beats.size() == 4);
  // the lines before an answer's first sentence go with it, and each sentence takes the lines after it
  CHECK(beats[0].text == "part \"One\"\ntitle \"Why?\"\nmark a box label=\"a\"\nSay: \"One two three.\"\n@two mark b box label=\"b\"\n");
  CHECK(beats[1].text == "Say: \"Four five six seven eight nine.\"\nmark c box label=\"c\"\n");
  CHECK(beats[2].text == "Say: \"Ten.\"\n");
  CHECK(beats[3].text == "part \"Two\"\nmark d box label=\"d\"\nsay: \"Eleven twelve.\"\n");
  // an answer's first beat waits for what came before to be played; the others for the writing
  CHECK(beats[0].opens);
  CHECK(!beats[1].opens);
  CHECK(!beats[2].opens);
  CHECK(beats[3].opens);
  // the second leaves when the third sentence ("Say: Ten.": two words) is written, at twice the voice's pace;
  // the third, the answer's last, when the answer is
  CHECK(beats[1].after == doctest::Approx((2 * 0.33f + 0.55f) / 2));
  CHECK(beats[2].after == doctest::Approx(2 * (2 * 0.33f + 0.55f) / 2));
  // nothing is lost: put together again they are the script
  std::string whole;
  for (auto &b : beats) whole += b.text;
  CHECK(whole == script);
  CHECK(mk::asWritten("", 3).empty());
  CHECK(mk::asWritten("mark a box\n", 3).size() == 1); // a script with no sentence is one beat
}

TEST_CASE("ahead: a script that arrives a beat at a time ends in the picture of the script loaded whole") {
  // the stage knows less while it plays; at the end it stands where the stage that knew everything stands
  const std::string scene = kGraphGrows;
  Engine whole(liveWith("ahead")), fed(liveWith("ahead"));
  timed(whole, scene);
  runOut(whole);
  std::vector<mk::Beat> beats = mk::asWritten(scene, 3);
  REQUIRE(beats.size() > 2);
  REQUIRE(fed.loadText(beats[0].text));
  size_t next = 1;
  for (int g = 0; g < 60 * 120 && (next < beats.size() || !fed.finished()); g++) {
    if (next < beats.size() && fed.sayingFor() > 0.3f) fed.appendText(beats[next++].text); // while a sentence is being said
    else if (next < beats.size() && fed.finished()) fed.appendText(beats[next++].text);
    fed.update(1.f / 60);
  }
  for (int g = 0; g < 120; g++) fed.update(1.f / 60);
  CHECK(fed.readback(false) == whole.readback(false));
  for (const char *id : {"a", "b", "c", "d"}) CHECK(samePlace(bodyCentre(fed, id), bodyCentre(whole, id)));
}

TEST_CASE("ahead: a box whose written number grows long for a sentence has its room from the start") {
  // no line changes the box: the number it writes moves. Each sentence finds the stage, and what it finds is noted
  const char *scene = "mark k param value=5\nmark a box label=\"sold so far: {k}\"\nmark b box label=\"next\"\nSay: \"A count, and what comes after it.\"\n"
                      "morph k.value -> 123456789 0.4s\nSay: \"For a while the count is very large.\"\n"
                      "morph k.value -> 5 0.4s\nSay: \"And then it is small again.\"\n";
  float released, ahead;
  straysBoth(scene, "A count", "b", released, ahead);
  CHECK(released > 5);
  CHECK(ahead < 1);
  // and it is room: the next box stands further off than beside a count that never grows
  const char *steady = "mark k param value=5\nmark a box label=\"sold so far: {k}\"\nmark b box label=\"next\"\nSay: \"A count, and what comes after it.\"\n"
                       "Say: \"For a while the count is very large.\"\nSay: \"And then it is small again.\"\n";
  CHECK(roomAhead(scene, "A count", "a", "b") > roomAhead(steady, "A count", "a", "b") + 20);
}

// three rows of cells are drawn large; the rule that comes next finds no room beside them at that scale and goes
// under them. Laid out for its end alone, the four fit one row at the stage's own size, and stay one small row
static const char *kRuleUnderRows = "mark a array items=[2,2,2,8,8,8] label=\"input: a row of pixels\"\nmark k array items=[-1,0,1] label=\"kernel: 3 weights\"\n"
                                    "mark o array items=[0,6,6,0] label=\"output\"\nSay: \"Three rows of cells stand side by side.\"\n"
                                    "mark eq tex tex=\"y_i = \\sum_{j} w_j\\,x_{i+j}\"\nSay: \"And this is the rule that fills the last of them.\"\n";

TEST_CASE("ahead: a stretch ends in the picture a stage that filled up ends in, and stands in it from the start") {
  Engine released(liveWith("")), ahead(liveWith("ahead"));
  timed(released, kRuleUnderRows);
  timed(ahead, kRuleUnderRows);
  REQUIRE(until(ahead, "Three rows", 0.5f));
  Vector2 first = bodyCentre(ahead, "a");
  runOut(released);
  runOut(ahead);
  CHECK(bodyCentre(released, "eq").y > bodyCentre(released, "a").y + 60); // as released: the rule is under the rows
  for (const char *id : {"a", "k", "o", "eq"}) CHECK(samePlace(bodyCentre(ahead, id), bodyCentre(released, id)));
  CHECK(ahead.scaleNow() == doctest::Approx(released.scaleNow()).epsilon(0.01)); // and drawn as large
  CHECK(samePlace(first, bodyCentre(ahead, "a")));                                // where the rows stood all along
}

TEST_CASE("ahead: a row that fills up ends at the scale a stage that filled up ends at") {
  // one small box is drawn large; a wide row then arrives, and the scale pulls back for it. The plan's scale goes
  // the same way (large for the first content, pulled back for the rest), so the scene ends as large as released
  const char *scene = "mark a box label=\"one\"\nSay: \"One small box, drawn large.\"\n"
                      "mark b box label=\"a second box with a long name\"\nmark c box label=\"a third box with a long name\"\n"
                      "mark d box label=\"a fourth box with a long name\"\nmark e box label=\"a fifth box with a long name\"\n"
                      "Say: \"Four more, and the row is full.\"\nhide b\nhide c\nhide d\nhide e\nSay: \"And now only the first is left.\"\n";
  Engine released(liveWith("")), ahead(liveWith("ahead"));
  timed(released, scene);
  timed(ahead, scene);
  runOut(released);
  runOut(ahead);
  CHECK(ahead.scaleNow() == doctest::Approx(released.scaleNow()).epsilon(0.01));
  CHECK(samePlace(bodyCentre(ahead, "a"), bodyCentre(released, "a")));
}

TEST_CASE("ahead: a scene's first frames do not pull its scale back") {
  // a pointer's label under a row of cells: on the row's first frame it has no place yet, and the label was measured
  // far from where it will stand. As released the scale follows the content for a scene's first moments, and ends
  // large; a stage that looked ahead took that first measure for something unforeseen, and drew the whole scene smaller
  const char *scene = "mark a array items=[2,5,8,12,16,23,38,56,72] label=\"sorted\"\nmark lo label text=\"lo\" at=a[0]\nmark hi label text=\"hi\" at=a[8]\n"
                      "Say: \"The list is sorted, so every look can rule out half of it.\"\nSay: \"And that is the whole idea.\"\n";
  Engine released(liveWith("")), ahead(liveWith("ahead"));
  timed(released, scene);
  timed(ahead, scene);
  REQUIRE(until(released, "And that", 0.5f));
  REQUIRE(until(ahead, "And that", 0.5f));
  CHECK(released.scaleNow() > 1.3f);
  CHECK(ahead.scaleNow() == doctest::Approx(released.scaleNow()).epsilon(0.01));
}

TEST_CASE("ahead: a pointer under a row of cells that arrives later is measured where the row will stand") {
  // the same row and its pointer, arriving after the scene's first sentence. As released the label is measured for
  // one frame under a row that is nowhere yet, far off the stage, and the scene is drawn smaller for its rest than
  // the same things need when they are there from the start
  const char *things = "mark a array items=[\"0x2000\",\"0x2004\",\"0x2008\",\"0x200C\",\"0x2010\"] label=\"addresses\"\n"
                       "mark start label text=\"starts here\" at=a[0]\n";
  const std::string first = "schema free\nmark f tex tex=\"x = p[i]\"\n", says = "Say: \"One line of code.\"\n",
                    ends = "Say: \"And the row it reads from.\"\nSay: \"That is all of it.\"\n";
  const std::string later = first + says + things + ends, fromTheStart = first + things + says + ends;
  Engine needs(liveWith("")), released(liveWith("")), ahead(liveWith("ahead"));
  timed(needs, fromTheStart);
  timed(released, later);
  timed(ahead, later);
  REQUIRE(until(ahead, "One line", 0.5f));
  float opened = ahead.scaleNow();
  for (Engine *e : {&needs, &released, &ahead}) REQUIRE(until(*e, "That is all", 0.5f));
  CHECK(released.scaleNow() < needs.scaleNow() - 0.05f); // the fault, as released
  CHECK(ahead.scaleNow() == doctest::Approx(needs.scaleNow()).epsilon(0.01));
  CHECK(opened == doctest::Approx(ahead.scaleNow()).epsilon(0.002)); // and it stood at that scale from its first sentence
}

// ---------------------------------------------------------------- the engine solves the law (2026-12-26)

TEST_CASE("a line fitted to the dots on the stage: its slope, where it starts, and its height at a place") {
  Engine e(instant());
  played(e, "schema axes x=[0,6] y=[0,10]\nmark a dot pt x=1 y=2\nmark b dot pt x=2 y=2\nmark c dot pt x=3 y=5\n"
            "mark l path fn={fit(x, y, x)} label=\"best line\"\n"
            "mark out label x=5 y=1 s={slope(x, y)} i={intercept(x, y)} r={corr(x, y)} at4={fit(x, y, 4)}\n");
  // means 2 and 3; the slope is 3/2, and the line goes through the means
  CHECK(valueOf(e, "out", "s") == doctest::Approx(1.5));
  CHECK(valueOf(e, "out", "i") == doctest::Approx(0).scale(1));
  CHECK(valueOf(e, "out", "at4") == doctest::Approx(6));
  CHECK(valueOf(e, "out", "r") == doctest::Approx(3 / std::sqrt(2 * 6.0)));
  CHECK(asked(e, "l(4)") == doctest::Approx(6)); // the curve drawn from it is that line
  CHECK(asked(e, "l(0)") == doctest::Approx(0).scale(1));
  CHECK(e.valueShown("slope(x, y)") == "1.5"); // whole numbers went in: what comes out is not written as one
  CHECK(asked(e, "mean(x) + slope(x, y)") == doctest::Approx(3.5)); // a count of x beside it reads the x's, not the pairs
  // it follows a dot that moves
  e.appendText("morph c.y -> 8\n");
  e.runToEnd();
  CHECK(valueOf(e, "out", "s") == doctest::Approx(3));
  CHECK(valueOf(e, "out", "i") == doctest::Approx(-2));
  CHECK(asked(e, "l(4)") == doctest::Approx(10));
  // and one more dot is one more point
  e.appendText("mark d dot pt x=4 y=8\n");
  e.runToEnd();
  CHECK(valueOf(e, "out", "s") == doctest::Approx(2.4)); // (1,2) (2,2) (3,8) (4,8): 12 over 5
}

TEST_CASE("a fitted line's points are the dots with both numbers: not a guess standing on it, not a note, not an arrow") {
  Engine e(instant());
  played(e, "schema axes x=[0,6] y=[0,10]\nmark a dot pt x=1 y=2\nmark b dot pt x=2 y=2\nmark c dot pt x=3 y=5\n"
            "mark guess dot at x=5 y={fit(x, y, 5) + 2}\n"                    // two above the line at five: it asks the line
            "mark t tex tex=\"y = a + b x\" x=5 y=9\nmark n label x=0 y=9 text=\"a note\"\n" // writing placed at a point
            "mark v vector x=6 y=0\nmark rider dot on=l x=4\n"                 // an arrow; a dot riding the curve (it has no y)
            "mark l path fn={fit(x, y, x)}\nmark out label x=5 y=1 s={slope(x, y)}\n");
  CHECK(valueOf(e, "out", "s") == doctest::Approx(1.5));
  CHECK(valueOf(e, "guess", "y") == doctest::Approx(9.5));
  // the numbers may be any two the dots carry, and may be worked out
  Engine made(instant());
  played(made, "each k in 1..6: mark s{k} dot student hours={k} score={50 + 6*k + if(k == 3, 0, 0)}\n"
               "mark out label s={slope(hours, score)} i={intercept(hours, score)} r={corr(hours, score)}\n");
  CHECK(valueOf(made, "out", "s") == doctest::Approx(6));
  CHECK(valueOf(made, "out", "i") == doctest::Approx(50));
  CHECK(valueOf(made, "out", "r") == doctest::Approx(1));
}

TEST_CASE("the misses of a fitted line and the squares on them are worked out by the stage, once a picture") {
  // under every dot its foot on the line: thirty feet that each ask the line, which is read once for a picture
  // (the feet are dots too, and are read to learn that they ask the line: 60 dots, two numbers each)
  const std::string scene = "schema axes x=[0,31] y=[0,40]\n"
                            "each k in 1..30: mark d{k} dot pt x={k} y={k + 3*rand(k)}\n"
                            "each k in 1..30: mark f{k} dot foot x={k} y={fit(x, y, k)} sq={(d{k}.y - fit(x, y, k))^2}\n";
  Engine many(live());
  timed(many, scene);
  runOut(many);
  CHECK(many.valuesCounted() >= 120);
  CHECK(many.valuesCounted() <= 2 * 120); // 3600 when every foot had the dots read for itself
  Engine e(instant());
  played(e, scene);
  // a count of x read for the same picture is another reading than the pairs: a note at the mean of the x's
  // (1, 2, 3 and 6: three across from 6) and a dot the line carries to x = 6 are both drawn where they belong
  Engine two(live());
  timed(two, "schema axes x=[0,8] y=[0,8]\nmark a dot pt x=1 y=1\nmark b dot pt x=2 y=2\nmark c dot pt x=3 y=3\n"
             "mark mid label x={mean(x)} y=7 text=\"mean\"\nmark far dot on x=6 y={fit(x, y, 6)} label=\"\"\n");
  runOut(two);
  const float across = bodyCentre(two, "b").x - bodyCentre(two, "a").x, up = bodyCentre(two, "a").y - bodyCentre(two, "b").y;
  CHECK(bodyCentre(two, "far").x - bodyCentre(two, "mid").x == doctest::Approx(3 * across).epsilon(0.02));
  CHECK(bodyCentre(two, "c").y - bodyCentre(two, "far").y == doctest::Approx(3 * up).epsilon(0.02)); // the line through (1,1) (2,2) (3,3), at 6
  // the least of all lines: the squares add up to less than for a line a little steeper, or a little higher
  double best = asked(e, "total(sq)"), s = asked(e, "slope(x, y)"), i = asked(e, "intercept(x, y)");
  auto squares = [&](double slope, double start) {
    double sum = 0;
    for (int k = 1; k <= 30; k++) sum += std::pow(asked(e, "d" + std::to_string(k) + ".y") - (start + slope * k), 2);
    return sum;
  };
  CHECK(best == doctest::Approx(squares(s, i)));
  CHECK(squares(s + 0.01, i) > best);
  CHECK(squares(s - 0.01, i) > best);
  CHECK(squares(s, i + 0.1) > best);
  CHECK(squares(s, i - 0.1) > best);
}

TEST_CASE("a point the learner drags pulls the fitted line; too few points have no line, and the stage says so") {
  Engine e(instant());
  played(e, "schema axes x=[0,6] y=[0,10]\nmark h param value=5 range=[0,10] set=learner label=\"height\"\n"
            "mark a dot pt x=1 y=2\nmark b dot pt x=2 y=2\nmark c dot pt x=3 y={h}\nmark l path fn={fit(x, y, x)}\n");
  CHECK(e.sliderOf("c") == "h"); // the dot is the learner's to move
  CHECK(asked(e, "slope(x, y)") == doctest::Approx(1.5));
  e.appendText("mark h value=8\n"); // (what a drag of the dot sets)
  e.runToEnd();
  CHECK(asked(e, "slope(x, y)") == doctest::Approx(3));
  CHECK(asked(e, "l(4)") == doctest::Approx(10));
  // one point, or all of them over one place: no line is the best, the value is no number and is said to be none
  Engine one(instant());
  played(one, "schema axes x=[0,6] y=[0,10]\nmark a dot pt x=1 y=2\nmark g dot at x=4 y={fit(x, y, 4)}\nSay: \"The slope is {slope(x, y)}.\"\nSay: \"Done.\"\n");
  CHECK(std::isnan(asked(one, "slope(x, y)")));
  CHECK(std::isnan(asked(one, "fit(x, y, 4)")));
  CHECK(hasLint(one, "{slope(x, y)} has no value on stage"));
  one.readback(); // (what a check reads: every worked-out number, and the ones that are none)
  CHECK(hasLint(one, "value: g.y"));
  Engine tower(instant());
  played(tower, "schema axes x=[0,6] y=[0,10]\nmark a dot pt x=2 y=1\nmark b dot pt x=2 y=5\nmark c dot pt x=2 y=9\nmark out label s={slope(x, y)}\n");
  CHECK(std::isnan(valueOf(tower, "out", "s")));
  // and the scene reads back as it was written
  Engine back(instant());
  played(back, "schema axes x=[0,6] y=[0,10]\nmark a dot pt x=1 y=2\nmark b dot pt x=2 y=2\nmark l path fn={fit(x, y, x)}\n");
  CHECK(back.readback().find("fit(x, y, x)") != std::string::npos);
}

// ---------------------------------------------------------------- a trail's past is kept
TEST_CASE("a trail's past is worked out once, not at every frame") {
  // a point placed by a method of forty steps, drawn with its whole path: before, every point of the path was
  // worked out again at every frame (some 30,000 here), and a lesson with a hundred steps played at a third of
  // its speed
  Engine e(live());
  REQUIRE(e.loadText("schema axes x=[0,10] y=[0,10]\nmark t param value=0\n"
                     "mark p dot x={t} y={5 + iter(a, 1, b, 2, 40, a + 0.01*b, b - 0.01*a, a)*sin(t)} trail=all\n"
                     "morph t.value -> 8 4s ease=linear\n"));
  for (int i = 0; i < 240; i++) { e.update(1.f / 60); e.picture(); }
  CHECK(e.trailPointsWorked() > 250);  // four seconds, a point every 64th of one
  CHECK(e.trailPointsWorked() < 3000); // each once, and the trail's two ends at every asking
}

// every point a trail takes from memory, worked out again and held against it, over a scene and what follows it
static long trailsWrong(Engine &e, const std::string &text, const std::function<void()> &then = nullptr) {
  e.checkTrails(true);
  REQUIRE(e.loadText(text));
  for (int i = 0; i < 200; i++) { e.update(1.f / 60); e.picture(); }
  if (then) then();
  for (int i = 0; i < 100; i++) { e.update(1.f / 60); e.picture(); }
  REQUIRE(e.trailPointsWorked() > 2000); // (the check did run)
  return e.trailsWrong();
}

TEST_CASE("what a trail kept is what it would work out afresh, whatever changes the past") {
  const std::string walk = "schema axes x=[0,10] y=[0,10]\nmark t param value=0\n";
  SUBCASE("a number on its way, a thing given another value, a second walk") {
    Engine e(live());
    CHECK(trailsWrong(e, walk + "mark c param value=1\nmark p dot x={t} y={c*t} trail=all\nmorph t.value -> 4 2s ease=linear\n"
                                "mark c value=2\nmorph t.value -> 8 1s\n") == 0);
  }
  SUBCASE("a line that changes what the past is read from: a place written as an expression is given a morph") {
    Engine e(live());
    CHECK(trailsWrong(e, walk + "mark p dot x={t} y={t} trail=all\nmorph t.value -> 4 2s ease=linear\nmorph p.y -> 1 1s\n") == 0);
  }
  SUBCASE("a curve on its way to another, under a rider that has walked it") {
    Engine e(live());
    CHECK(trailsWrong(e, "schema axes x=[0,6] y=[0,6]\nmark f path fn={x}\nmark q dot on=f x=1 trail=all\n"
                         "morph q.x -> 5 2s\nmorph f.fn -> {x*x/5} 2s\n") == 0);
  }
  SUBCASE("a learner's slider: the path is the path under the number as it now is") {
    Engine e(live());
    CHECK(trailsWrong(e, walk + "mark k param value=1 range=[0,2] label=\"k\" set=learner\nmark p dot x={t} y={k*t} trail=all\n"
                                "morph t.value -> 4 2s ease=linear\n",
                      [&] {
                        for (float x = 0; x < 1280; x += 16) { e.pointer({x, 700}, true); e.update(1.f / 60); e.picture(); }
                        e.pointer({1279, 700}, false);
                      }) == 0);
    CHECK(valueOf(e, "k") == doctest::Approx(2));
  }
  SUBCASE("a learner's hand on the thing itself") {
    Engine e(live());
    initFonts();
    e.touchable(true);
    Vector2 at{0, 0};
    CHECK(trailsWrong(e, "schema axes x=[0,10] y=[0,10]\nmark t param value=0\n"
                         "mark k param value=1 range=[0,2] label=\"k\" set=learner\nmark p dot x={t} y={2 + k*t} trail=all label=\"p\"\n"
                         "morph t.value -> 4 2s ease=linear\n",
                      [&] {
                        hand(e, {3, 3}, 0.1f); // the pointer is seen once, in a corner
                        CHECK(e.sliderOf("p") == "k");
                        at = spotOf(e, "p");
                        dragHand(e, at, {at.x, at.y - 120}, 0.5f, [&] { e.picture(); });
                      }) == 0);
    CHECK(valueOf(e, "k") > 1.2);
  }
}

// ---------------------------------------------------------------- a formula's change, term by term
// a formula as the typesetter would hand it over: each term a word of one letter a glyph ("3x" is two glyphs),
// "|" a relation and "+" a sign, which belong to no term
static TexLayout formulaOf(const std::string &line, bool terms = true) {
  TexLayout L;
  L.ok = true;
  std::string word;
  auto close = [&] {
    if (!word.empty() && terms) L.termShape.push_back(word);
    word.clear();
  };
  for (char c : line) {
    if (c == ' ') { close(); continue; }
    const bool loose = c == '|' || c == '+';
    if (loose) close();
    TexGlyph g;
    g.key = std::string(1, c);
    L.glyphs.push_back(g);
    if (terms) L.term.push_back(loose ? -1 : (int)L.termShape.size());
    if (!loose) word += c;
  }
  close();
  return L;
}

TEST_CASE("terms: a term keeps its glyphs when a formula changes; what is left pairs glyph by glyph") {
  //                      0 1 2 3 4 5 6 7 8                    0 1 2 3 4 5 6 7 8
  TexLayout from = formulaOf("3x + 2 | 2x + 7"), to = formulaOf("3x + 2x | 7 + 2");
  CHECK(tex::pairing(from, to) == std::vector<int>{0, 1, 2, 5, 6, 4, 8, 7, 3}); // 2x came over whole from the right, the lone 2 went there
  // glyph by glyph, as it always was, the k-th of a character goes to the k-th: the lone 2 becomes the 2 of 2x,
  // whose x comes from the other side
  CHECK(tex::pairing(formulaOf("3x + 2 | 2x + 7", false), formulaOf("3x + 2x | 7 + 2", false)) == std::vector<int>{0, 1, 2, 3, 6, 4, 8, 7, 5});
  // one of the two read without its terms: glyph by glyph
  CHECK(tex::pairing(formulaOf("3x + 2 | 2x + 7", false), to) == std::vector<int>{0, 1, 2, 3, 6, 4, 8, 7, 5});

  // terms alike are taken in the order they stand: the first ab is the first ab, the second the second, and
  // a lone a is neither's: a(0) +(1) ab(2,3) |(4) ab(5,6) +(7) b(8)   to   ab(0,1) +(2) ab(3,4) |(5) a(6) +(7) b(8) +(9) c(10)
  from = formulaOf("a + ab | ab + b"), to = formulaOf("ab + ab | a + b + c");
  CHECK(tex::pairing(from, to) == std::vector<int>{2, 3, 1, 5, 6, 4, 0, 7, 8, -1, -1});

  // a term that is gone gives its glyphs to whoever has such a character and no term to come from
  from = formulaOf("ab | c"), to = formulaOf("b | c");
  CHECK(tex::pairing(from, to) == std::vector<int>{1, 2, 3});
}

TEST_CASE("terms: a formula on its way to another moves term by term, with the switch; a change that began glyph by glyph stays so") {
  if (!tex::available()) return;
  const char *scene = "mark f tex tex=\"3x + 2 = 2x + 7\"\nSay: \"An equation with x on both sides.\"\n"
                      "morph f.tex -> \"3x - 2x = 7 - 2\" 2s\nSay: \"Bring the x terms to one side.\"\n"
                      "morph f.tex -> \"x = 5\" 2s\nSay: \"And there it is.\"\n";
  // the typesetter's glyphs of both lines, in order:  3 x + 2 = 2 x + 7   and   3 x - 2 x = 7 - 2
  for (const char *src : {"3x + 2 = 2x + 7", "3x - 2x = 7 - 2", "x = 5"}) REQUIRE(tex::typesetTerms(src)->hasTerms());
  auto midChange = [&](Engine &e) {
    timed(e, scene);
    REQUIRE(until(e, "An equation", 0.0f));
    for (int i = 0; i < 900 && e.formulaPairing("f").empty(); i++) e.update(1.f / 60); // (the change begins when the sentence is over)
    return e.formulaPairing("f");
  };
  Engine off(liveWith("")), on(liveWith("terms"));
  std::vector<int> byGlyph = midChange(off), byTerm = midChange(on);
  REQUIRE(byGlyph.size() == 9);
  REQUIRE(byTerm.size() == 9);
  CHECK(byGlyph[3] == 3); // glyph by glyph the lone 2 becomes the 2 of 2x
  CHECK(byGlyph[8] == 5);
  CHECK(byTerm[3] == 5);  // by term 2x comes over whole
  CHECK(byTerm[4] == 6);
  CHECK(byTerm[8] == 3);  // and the lone 2 goes to the other side
  CHECK(byTerm[6] == 8);

  // how a change moves is said as it begins, whoever looks at it and when: a stage nobody drew until the change
  // was half way (a picture taken of that moment) has it by term too
  Engine unseen(liveWith("terms"));
  timed(unseen, scene);
  for (int i = 0; i < 900 && unseen.readback().find("3x - 2x") == std::string::npos; i++) unseen.update(1.f / 60);
  run(unseen, 1.f);
  CHECK(unseen.formulaPairing("f") == byTerm);

  // the switch thrown while a change is on its way: that change goes on as it began, the next one is by term
  Engine late(liveWith(""));
  REQUIRE(midChange(late) == byGlyph);
  run(late, 1.f); // half the change's time: well on its way
  late.setFeature("terms", true);
  CHECK(late.formulaPairing("f") == byGlyph);
  for (int i = 0; i < 900 && late.formulaPairing("f").size() != 3; i++) late.update(1.f / 60);
  std::vector<int> last = late.formulaPairing("f"); // x = 5 from 3x - 2x = 7 - 2: nothing of it was a term there
  REQUIRE(last.size() == 3);
  CHECK(last[1] == 5);                              // the relation is the relation
}
