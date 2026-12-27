// The pairing by term held against the pairing glyph by glyph, over every change of a formula in the kept lessons
// (the bar's lines 3 and 4). A measuring test, not part of the suite: in a scratch copy, append this file to
// tests/test_engine.cpp, build it, and run
//   FORMULA_CHANGES=changes.tsv ./tests/test_engine -tc="MEASURE*"
// changes.tsv: a change a line: lesson, formula, the source it was, the source it became (tabs between).
// It prints one line a change where the two pairings differ (lesson, glyphs paired differently, terms torn glyph
// by glyph, terms torn by term, the two sources), then the sums.
TEST_CASE("MEASURE every change of a formula: by term against glyph by glyph") {
  const char *list = std::getenv("FORMULA_CHANGES");
  if (!list || !tex::available()) return;
  std::ifstream in(list);
  std::string row;
  long changes = 0, differ = 0, fewer = 0, other = 0, has = 0, tornGlyph = 0, tornTerm = 0, changesTornGlyph = 0, changesTornTerm = 0;
  // of the terms of `to` that `from` also has (the first min(n, m) of a shape): those whose glyphs do not all
  // come from one term of `from`
  auto torn = [&](const TexLayout &from, const TexLayout &to, const std::vector<int> &was, long *counted) {
    std::map<std::string, int> there, met;
    for (auto &s : from.termShape) there[s]++;
    std::vector<std::set<int>> sources(to.termShape.size());
    for (size_t i = 0; i < to.glyphs.size(); i++)
      if (to.term[i] >= 0) sources[to.term[i]].insert(was[i] < 0 ? -1 : from.term[was[i]] < 0 ? -2 - was[i] : from.term[was[i]]);
    long n = 0;
    for (size_t t = 0; t < to.termShape.size(); t++) {
      if (met[to.termShape[t]]++ >= there[to.termShape[t]] || sources[t].empty()) continue;
      if (counted) (*counted)++;
      if (sources[t].size() > 1 || *sources[t].begin() < 0) n++;
    }
    return n;
  };
  while (std::getline(in, row)) {
    std::vector<std::string> f;
    for (size_t at = 0;;) {
      size_t tab = row.find('\t', at);
      f.push_back(row.substr(at, tab == std::string::npos ? tab : tab - at));
      if (tab == std::string::npos) break;
      at = tab + 1;
    }
    if (f.size() < 4) continue;
    TexPtr a = tex::typesetTerms(f[2]), b = tex::typesetTerms(f[3]);
    if (!a || !b || !a->ok || !b->ok || !a->hasTerms() || !b->hasTerms()) continue;
    TexLayout plainA = *a, plainB = *b;
    plainA.term.clear();
    plainB.term.clear();
    const std::vector<int> byGlyph = tex::pairing(plainA, plainB), byTerm = tex::pairing(*a, *b);
    changes++;
    long apart = 0, pairedGlyph = 0, pairedTerm = 0;
    for (size_t i = 0; i < byTerm.size(); i++) {
      apart += byTerm[i] != byGlyph[i];
      pairedGlyph += byGlyph[i] >= 0;
      pairedTerm += byTerm[i] >= 0;
      if (byTerm[i] >= 0 && a->glyphs[byTerm[i]].key != b->glyphs[i].key) other++;
    }
    if (pairedTerm < pairedGlyph) fewer++;
    const long tg = torn(*a, *b, byGlyph, &has), tt = torn(*a, *b, byTerm, nullptr);
    tornGlyph += tg;
    tornTerm += tt;
    changesTornGlyph += tg > 0;
    changesTornTerm += tt > 0;
    if (!apart) continue;
    differ++;
    std::printf("DIFFER\t%s\t%ld\t%ld\t%ld\t%s\t%s\n", f[0].c_str(), apart, tg, tt, f[2].c_str(), f[3].c_str());
  }
  std::printf("changes %ld; the two pairings differ in %ld\n", changes, differ);
  std::printf("terms the old formula also has %ld; torn glyph by glyph %ld (in %ld changes), by term %ld (in %ld changes)\n", has, tornGlyph, changesTornGlyph, tornTerm, changesTornTerm);
  std::printf("changes where fewer glyphs travel by term %ld; glyphs paired with one of another character %ld\n", fewer, other);
}
