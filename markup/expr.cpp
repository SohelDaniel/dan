#include "expr.hpp"
#include "calc.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <set>

namespace mk {

namespace {

void readAs(Expr &call); // which of its arguments are whole numbers (below): said once, as the call is parsed

struct Parser {
  const std::string &s;
  size_t i = 0;
  std::string err;
  int deep = 0; // brackets and signs open: ten thousand "(" in a row must not take the program's stack
  int joined = 0; // operators met: a thousand terms added in a row are a tree a thousand deep
  static constexpr int kJoined = 2000;

  // one level further in; false (and the rest of the text given up) past what any real expression needs
  bool enter() {
    if (++deep <= 200) return true;
    if (err.empty()) err = "nested too deeply";
    i = s.size();
    return false;
  }
  void ws() { while (i < s.size() && std::isspace((unsigned char)s[i])) i++; }
  bool eat(char c) {
    ws();
    if (i < s.size() && s[i] == c) { i++; return true; }
    return false;
  }
  ExprPtr bin(char op, ExprPtr a, ExprPtr b) {
    if (++joined > kJoined) { // a chain of operators is a tree as deep as it is long, walked by functions that call themselves
      if (err.empty()) err = "too long";
      i = s.size();
    }
    auto e = std::make_shared<Expr>();
    e->kind = Expr::BIN; e->op = op; e->args = {a, b};
    return e;
  }
  ExprPtr compare() { // < > <= >= == !=, once: 1 or 0
    ExprPtr a = expr();
    ws();
    char op = 0;
    if (i + 1 < s.size() && s[i + 1] == '=' && (s[i] == '<' || s[i] == '>' || s[i] == '=' || s[i] == '!')) {
      op = s[i] == '<' ? 'l' : s[i] == '>' ? 'g' : s[i];
      i += 2;
    } else if (i < s.size() && (s[i] == '<' || s[i] == '>')) {
      op = s[i++];
    }
    return op ? bin(op, a, expr()) : a;
  }
  ExprPtr expr() { // + -
    ExprPtr a = term();
    for (;;) {
      if (eat('+')) a = bin('+', a, term());
      else if (eat('-')) a = bin('-', a, term());
      else return a;
    }
  }
  ExprPtr term() { // * /  and implicit multiplication like 2x
    ExprPtr a = unary();
    for (;;) {
      if (eat('*')) a = bin('*', a, unary());
      else if (eat('/')) a = bin('/', a, unary());
      else {
        ws();
        if (i < s.size() && (std::isalpha((unsigned char)s[i]) || s[i] == '(')) a = bin('*', a, unary());
        else return a;
      }
    }
  }
  ExprPtr unary() {
    if (eat('-')) {
      auto e = std::make_shared<Expr>();
      e->kind = Expr::NEG; e->args = {enter() ? unary() : num(0)};
      deep--;
      return e;
    }
    if (eat('+')) {
      ExprPtr e = enter() ? unary() : num(0);
      deep--;
      return e;
    }
    return power();
  }
  ExprPtr power() {
    ExprPtr a = atom();
    if (!eat('^')) return a;
    ExprPtr b = enter() ? unary() : num(0); // right assoc: each ^ is one level down
    deep--;
    return bin('^', a, b);
  }
  ExprPtr atom() {
    ws();
    if (i >= s.size()) { err = "unexpected end"; return num(0); }
    char c = s[i];
    if (c == '(') {
      i++;
      ExprPtr e = enter() ? compare() : num(0);
      deep--;
      if (!eat(')') && err.empty()) err = "missing )";
      return e;
    }
    if (std::isdigit((unsigned char)c) || c == '.') {
      size_t j = i;
      while (j < s.size() && (std::isdigit((unsigned char)s[j]) || s[j] == '.')) j++;
      if (std::count(s.begin() + (long)i, s.begin() + (long)j, '.') > 1 && err.empty()) err = "'" + s.substr(i, j - i) + "' is not a number";
      if (j < s.size() && (s[j] == 'e' || s[j] == 'E')) { // 1e5, 1e-3, 2E+6: an exponent only with its digits (2e is twice e)
        size_t k = j + 1;
        if (k < s.size() && (s[k] == '+' || s[k] == '-')) k++;
        if (k < s.size() && std::isdigit((unsigned char)s[k])) {
          j = k;
          while (j < s.size() && std::isdigit((unsigned char)s[j])) j++;
        }
      }
      double v = std::atof(s.substr(i, j - i).c_str());
      i = j;
      return num(v);
    }
    if (std::isalpha((unsigned char)c) || c == '_') {
      size_t j = i;
      while (j < s.size() && (std::isalnum((unsigned char)s[j]) || s[j] == '_')) j++;
      std::string name = s.substr(i, j - i);
      i = j;
      auto e = std::make_shared<Expr>();
      e->name = name;
      if (i < s.size() && s[i] == '.' && i + 1 < s.size() && std::isalpha((unsigned char)s[i + 1])) {
        i++;
        size_t k = i;
        while (k < s.size() && (std::isalnum((unsigned char)s[k]) || s[k] == '_')) k++;
        e->kind = Expr::MEMBER;
        e->member = s.substr(i, k - i);
        i = k;
        return e;
      }
      ws();
      if (i < s.size() && s[i] == '(') {
        i++;
        e->kind = Expr::CALL;
        if (!eat(')')) {
          do e->args.push_back(enter() ? compare() : num(0)), deep--; while (eat(','));
          if (!eat(')') && err.empty()) err = "missing ) after arguments of " + name;
        }
        readAs(*e);
        return e;
      }
      e->kind = Expr::VAR;
      return e;
    }
    err = std::string("unexpected '") + c + "'";
    i++;
    return num(0);
  }
  ExprPtr num(double v) {
    auto e = std::make_shared<Expr>();
    e->kind = Expr::NUM; e->num = v;
    return e;
  }
};

const double NaN = std::numeric_limits<double>::quiet_NaN();

} // namespace
double eval(const Expr &e, EvalCtx &ctx, int depth);
namespace {

bool builtin(const std::string &n, const std::vector<double> &a, double &out) {
  auto one = [&](double (*f)(double)) { if (a.size() != 1) return false; out = f(a[0]); return true; };
  if (n == "sin") return one(std::sin);
  if (n == "cos") return one(std::cos);
  if (n == "tan") return one(std::tan);
  if (n == "asin") return one(std::asin);
  if (n == "acos") return one(std::acos);
  if (n == "atan") return one(std::atan);
  if (n == "exp") return one(std::exp);
  if (n == "log" || n == "ln") return one(std::log);
  if (n == "log10") return one(std::log10);
  if (n == "sqrt") return one(std::sqrt);
  if (n == "abs") return one(std::fabs);
  if (n == "floor") return one(std::floor);
  if (n == "ceil") return one(std::ceil);
  if (n == "round") return one(std::round);
  if (n == "sign" && a.size() == 1) { out = (a[0] > 0) - (a[0] < 0); return true; }
  if (n == "pow" && a.size() == 2) { out = std::pow(a[0], a[1]); return true; }
  if (n == "atan2" && a.size() == 2) { out = std::atan2(a[0], a[1]); return true; }
  if ((n == "min" || n == "max") && !a.empty()) {
    out = a[0];
    for (double v : a) out = n == "min" ? std::fmin(out, v) : std::fmax(out, v);
    return true;
  }
  if (n == "clamp" && a.size() == 3) { out = std::fmin(std::fmax(a[0], a[1]), a[2]); return true; }
  return calc::fn(n, a, out);
}

// The forms that bind a name: sum(k, 1, n, 1/k^2) is 1/k² added up for k from 1 to n. The first argument is the
// name and the last the expression it runs through; inside it the name is that number, whatever else is called so.
//
// An iteration may carry two or three numbers from step to step: iter(lo, 0, hi, 2, n, <next lo>, <next hi>, <what
// to read>). Each name with its start, the count of steps, a rule for each name, and last what is read after the
// steps. The rules and what is read are in the names' scope; the starts and the count are not.
enum class Bound { None, Sum, Prod, Root, ArgMin, ArgMax, Iter, Integral, Deriv, Carry };
// how many numbers a carried iteration carries (0: it is none)
size_t carries(const Expr &e) {
  if (e.kind != Expr::CALL || e.name != "iter" || (e.args.size() != 8 && e.args.size() != 11)) return 0;
  const size_t m = e.args.size() == 8 ? 2 : 3;
  for (size_t i = 0; i < m; i++) if (e.args[2 * i]->kind != Expr::VAR) return 0;
  return m;
}
Bound boundForm(const Expr &e) {
  if (e.kind != Expr::CALL || e.args.empty() || e.args[0]->kind != Expr::VAR) return Bound::None;
  if (carries(e)) return Bound::Carry;
  if (e.args.size() == 3) return e.name == "deriv" ? Bound::Deriv : Bound::None; // deriv(x, 2, x^3): the slope at 2
  if (e.args.size() != 4) return Bound::None;
  static const std::pair<const char *, Bound> forms[] = {{"sum", Bound::Sum}, {"prod", Bound::Prod}, {"root", Bound::Root},
    {"argmin", Bound::ArgMin}, {"argmax", Bound::ArgMax}, {"iter", Bound::Iter}, {"integral", Bound::Integral}};
  for (auto &[name, form] : forms) if (e.name == name) return form;
  return Bound::None;
}

// Which of a call's arguments are read as whole numbers. `whole`: the ones a function takes as whole numbers by
// what it is (calc::wholeArgs), and the ends a sum, a product and a count of steps run between. `same`: the ones
// read as the call itself is read: what a function hands on (the smaller of two, a remainder), the branches of an
// if. Anything else reads any number, so floor(t * 8) inside bit() still has its t as it is.
void readAs(Expr &call) {
  static const std::set<std::string> passes = {"abs", "min", "max", "mod", "div", "clamp"};
  const Bound form = boundForm(call);
  if (call.name == "if" && call.args.size() == 3) call.same = 0b110;
  else if (form == Bound::Sum || form == Bound::Prod) call.whole = 0b110;
  else if (form == Bound::Iter) call.whole = 0b100;
  else if (form == Bound::Carry) call.whole = 1u << (2 * carries(call));
  else if (form != Bound::None) return;
  else if (passes.count(call.name)) call.same = ~0u;
  else call.whole = calc::wholeArgs(call.name);
}
bool argWhole(const Expr &call, size_t i, bool around) {
  return i < 32 && ((call.whole >> i & 1) || (around && (call.same >> i & 1)));
}

// A bound form runs its expression many times, and one may sit inside another: together they get this many runs,
// then the answer is "not a number". A sum to a million inside a curve would hold the stage up.
const int kRuns = 20000;

thread_local int inside = 0, runs = 0; // the forms being worked out now, one inside another, and the runs they have had
thread_local long long outermost = 0;  // a number for each outermost one
thread_local long cuts = 0;            // answers cut short for where they were asked: a form's runs spent, an expression too deep

// iter carrying two or three numbers. Every rule is worked out from the numbers as they were before the step, and
// then all of them move at once: bisection's two ends, a point in a field, the last two of a recurrence
double carried(const Expr &e, EvalCtx &ctx, int depth) {
  const size_t m = carries(e);
  std::vector<double> now(m), next(m);
  for (size_t i = 0; i < m; i++) now[i] = eval(*e.args[2 * i + 1], ctx, depth); // the starts: outside the names' scope
  double steps;
  { ReadAs as(ctx, true); steps = eval(*e.args[2 * m], ctx, depth); }
  if (inside++ == 0) { runs = 0; outermost++; }
  const size_t slot = ctx.locals.size(); // by place: a form inside this one grows the list
  for (size_t i = 0; i < m; i++) ctx.locals.emplace_back(e.args[2 * i]->name, now[i]);
  double out = NaN;
  if (std::isfinite(steps) && steps >= 0 && std::round(steps) <= kRuns) {
    for (int k = 0, n = (int)std::round(steps); k < n && runs <= kRuns; k++) {
      if (runs >= kRuns) { runs = kRuns + 1; cuts++; break; } // spent: counted no further, so it cannot run over
      runs++;
      for (size_t i = 0; i < m; i++) next[i] = eval(*e.args[2 * m + 1 + i], ctx, depth);
      for (size_t i = 0; i < m; i++) ctx.locals[slot + i].second = next[i];
    }
    if (runs <= kRuns) out = eval(*e.args.back(), ctx, depth);
  }
  ctx.locals.resize(slot);
  inside--;
  return runs > kRuns ? NaN : out;
}

double bound(Bound form, const Expr &e, EvalCtx &ctx, int depth) {
  if (form == Bound::Carry) return carried(e, ctx, depth);
  // what stands before the expression is read outside the name's scope: the ends of a range are not in it
  auto end = [&](size_t i) { ReadAs as(ctx, argWhole(e, i, false)); return eval(*e.args[i], ctx, depth); };
  const double a = end(1), b = form == Bound::Deriv ? 0 : end(2);
  if (inside++ == 0) { runs = 0; outermost++; }
  ctx.locals.emplace_back(e.args[0]->name, 0.0);
  const size_t slot = ctx.locals.size() - 1; // by place: a form inside this one grows the list
  const Expr &body = *e.args.back();
  auto at = [&](double v) {
    if (runs >= kRuns) { runs = kRuns + 1; cuts++; return NaN; } // spent: counted no further, so it cannot run over
    runs++;
    ctx.locals[slot].second = v;
    return eval(body, ctx, depth);
  };
  double out = NaN;
  switch (form) {
  case Bound::Sum:
  case Bound::Prod: { // every whole number from a to b; none when b is below a
    const double first = std::round(a), last = std::round(b);
    if (!std::isfinite(a) || !std::isfinite(b) || last - first >= kRuns) break;
    out = form == Bound::Sum ? 0 : 1;
    // counted by how many there are: past 2^53 a number plus one is itself, and a loop over the numbers never ends
    for (int i = 0, n = last < first ? 0 : (int)(last - first) + 1; i < n && runs <= kRuns; i++)
      out = form == Bound::Sum ? out + at(first + i) : out * at(first + i);
    break;
  }
  case Bound::Iter: { // x <- expression, b times, from a: Newton's steps, a loan's months, a chain's days
    if (!std::isfinite(b) || b < 0 || std::round(b) > kRuns) break;
    out = a;
    for (int k = 0, n = (int)std::round(b); k < n && runs <= kRuns; k++) out = at(out);
    break;
  }
  case Bound::Integral: { // Simpson's rule on 200 strips, as integral(f, a, b) of a drawn curve
    if (!std::isfinite(a) || !std::isfinite(b)) break;
    const int n = inside > 1 ? 40 : 200; // inside another form 40: an area under an area, or a root of one, keeps to the runs
    const double h = (b - a) / n;
    out = at(a) + at(b);
    for (int i = 1; i < n; i++) out += at(a + i * h) * (i % 2 ? 4 : 2);
    out *= h / 3;
    break;
  }
  case Bound::Deriv: { // the slope at a: a central difference, as deriv(f, x), its step in proportion far from zero
    const double h = 1e-4 * std::fmax(1.0, std::fabs(a));
    out = (at(a + h) - at(a - h)) / (2 * h);
    break;
  }
  case Bound::Root: { // where the expression is zero between a and b: the first change of sign, then halving
    if (!std::isfinite(a) || !std::isfinite(b)) break;
    const int cuts = 64;
    double lo = a, flo = at(a);
    for (int i = 1; i <= cuts && std::isnan(out); i++) {
      double hi = a + (b - a) * i / cuts, fhi = at(hi);
      if (flo == 0) out = lo;
      else if (fhi == 0) out = hi;
      else if (std::isfinite(flo) && std::isfinite(fhi) && (flo < 0) != (fhi < 0)) {
        double l = lo, h = hi, fl = flo; // the halving's own ends: the look along the range goes on from where it was
        for (int k = 0; k < 60 && !std::isnan(l); k++) {
          double mid = (l + h) / 2, fmid = at(mid);
          if (std::isnan(fmid)) l = NaN;
          else if ((fmid < 0) == (fl < 0)) { l = mid; fl = fmid; }
          else h = mid;
        }
        // across a pole or a jump the sign changes too (1/(x - 1.5)): at a zero the expression shrinks to nothing as the
        // ends close in, there it does not
        if (double r = (l + h) / 2; std::fabs(at(r)) <= 1e-3 * std::fmax(std::fabs(flo), std::fabs(fhi))) out = r;
      }
      lo = hi; flo = fhi;
    }
    break;
  }
  case Bound::ArgMin:
  case Bound::ArgMax: { // where the expression is least (most) between a and b: the best of 128 looks, then a golden-section search beside it
    if (!std::isfinite(a) || !std::isfinite(b)) break;
    const double sign = form == Bound::ArgMin ? 1 : -1;
    const int looks = 128;
    // where the expression has no value it is never the least: the search keeps out of there (sqrt(1 - x) past 1)
    auto high = [&](double x) { double v = sign * at(x); return std::isnan(v) ? std::numeric_limits<double>::infinity() : v; };
    int best = 0;
    double least = high(a);
    for (int i = 1; i <= looks; i++)
      if (double v = high(a + (b - a) * i / looks); v < least) { least = v; best = i; }
    if (std::isinf(least) && least > 0) break;
    double lo = a + (b - a) * std::max(best - 1, 0) / looks, hi = a + (b - a) * std::min(best + 1, looks) / looks;
    const double g = (std::sqrt(5.0) - 1) / 2;
    double c = hi - g * (hi - lo), d = lo + g * (hi - lo), fc = high(c), fd = high(d);
    for (int k = 0; k < 60; k++) {
      if (fc <= fd) { hi = d; d = c; fd = fc; c = hi - g * (hi - lo); fc = high(c); } // level ground: the first place
      else { lo = c; c = d; fc = fd; d = lo + g * (hi - lo); fd = high(d); }
    }
    out = (lo + hi) / 2;
    break;
  }
  case Bound::Carry: // (worked out above)
  case Bound::None: break;
  }
  ctx.locals.pop_back();
  inside--;
  return runs > kRuns ? NaN : out;
}

} // namespace

long long boundRun() { return inside > 0 ? outermost : 0; }
long exprCuts() { return cuts; }

ExprPtr parseExpr(const std::string &src, std::string &err) {
  Parser p{src};
  ExprPtr e = p.compare();
  p.ws();
  if (p.err.empty() && p.i < src.size()) p.err = "trailing text '" + src.substr(p.i) + "'";
  err = p.err;
  return e;
}

double eval(const Expr &e, EvalCtx &ctx, int depth) {
  if (depth > 64) { cuts++; return NaN; } // one expression inside another, too deep
  switch (e.kind) {
  case Expr::NUM: return e.num;
  case Expr::NEG: return -eval(*e.args[0], ctx, depth + 1);
  case Expr::BIN: {
    double a = eval(*e.args[0], ctx, depth + 1), b = eval(*e.args[1], ctx, depth + 1);
    switch (e.op) {
    case '+': return a + b;
    case '-': return a - b;
    case '*': return a * b;
    case '/': return a / b;
    case '^': return std::pow(a, b);
    }
    if (std::isnan(a) || std::isnan(b)) return NaN; // a comparison with what is not a number is not known either
    switch (e.op) {
    case '<': return a < b;
    case '>': return a > b;
    case 'l': return a <= b;
    case 'g': return a >= b;
    case '=': return a == b;
    case '!': return a != b;
    }
    return NaN;
  }
  case Expr::VAR: {
    for (auto it = ctx.locals.rbegin(); it != ctx.locals.rend(); ++it) if (it->first == e.name) return it->second;
    if (ctx.hasX && e.name == ctx.xName) return ctx.x;
    if (ctx.hasY && e.name == ctx.yName) return ctx.y;
    if (e.name == "pi") return M_PI;
    if (e.name == "tau") return 2 * M_PI;
    if (e.name == "e") return M_E;
    double v;
    if (ctx.var(e.name, v)) return v;
    return NaN;
  }
  case Expr::MEMBER: {
    double v;
    if (ctx.member(e.name, e.member, v)) return v;
    return NaN;
  }
  case Expr::CALL: {
    double v;
    if (e.name == "if" && e.args.size() == 3) { // only the branch taken is read: the other may be nothing yet
      double c;
      { ReadAs any(ctx, false); c = eval(*e.args[0], ctx, depth + 1); }
      return std::isnan(c) ? NaN : eval(*e.args[c != 0 ? 1 : 2], ctx, depth + 1);
    }
    {
      ReadAs any(ctx, false); // a form's runs, a curve, a count: what they read is any number
      if (Bound form = boundForm(e); form != Bound::None) return bound(form, e, ctx, depth + 1);
      if (ctx.call(e.name, e.args, v, depth + 1)) return v;
    }
    const bool around = ctx.whole;
    std::vector<double> a;
    for (size_t i = 0; i < e.args.size(); i++) {
      ReadAs as(ctx, argWhole(e, i, around));
      a.push_back(eval(*e.args[i], ctx, depth + 1));
    }
    if (builtin(e.name, a, v)) return v;
    return NaN;
  }
  }
  return NaN;
}

void exprNames(const Expr &e, std::vector<std::string> &out) {
  if (e.kind == Expr::VAR || e.kind == Expr::MEMBER || e.kind == Expr::CALL) out.push_back(e.name);
  for (auto &a : e.args) exprNames(*a, out);
}

void exprWholeNames(const Expr &e, std::vector<std::string> &out, bool whole) {
  if (e.kind == Expr::VAR || e.kind == Expr::MEMBER) {
    if (whole) out.push_back(e.name);
    return;
  }
  for (size_t i = 0; i < e.args.size(); i++) exprWholeNames(*e.args[i], out, e.kind == Expr::CALL ? argWhole(e, i, whole) : whole);
}

bool exprUses(const Expr &e, const std::string &name) {
  if (e.kind == Expr::VAR && e.name == name) return true;
  if (const size_t m = carries(e)) { // its own names inside its rules and what it reads; its starts and its count are outside
    bool own = false;
    for (size_t i = 0; i < m; i++) own = own || e.args[2 * i]->name == name;
    for (size_t i = 0; i < e.args.size(); i++)
      if (!(own && (i > 2 * m || (i < 2 * m && i % 2 == 0))) && exprUses(*e.args[i], name)) return true;
    return false;
  }
  const bool binds = boundForm(e) != Bound::None && e.args[0]->name == name; // its own name inside its expression
  for (size_t i = binds ? 1 : 0; i + (binds ? 1 : 0) < e.args.size(); i++) if (exprUses(*e.args[i], name)) return true;
  return false;
}

// ---------------------------------------------------------------- compiled programs
namespace {
enum Fn1 : unsigned char { SIN, COS, TAN, ASIN, ACOS, ATAN, EXP, LOG, LOG10, SQRT, ABS, FLOOR, CEIL, ROUND, SIGN };
enum Fn2 : unsigned char { POW2, ATAN2 };
int fn1Of(const std::string &n) {
  static const char *names[] = {"sin", "cos", "tan", "asin", "acos", "atan", "exp", "log", "log10", "sqrt", "abs", "floor", "ceil", "round", "sign"};
  for (int i = 0; i < 15; i++) if (n == names[i]) return i;
  if (n == "ln") return LOG;
  return -1;
}

struct Compiler {
  EvalCtx &ctx;
  Program &p;
  bool fail = false;
  bool free(const Expr &e) { return exprUses(e, ctx.xName) || exprUses(e, ctx.yName); }
  void emit(const Expr &e) {
    if (!free(e)) { // fold: evaluate once with x and y hidden
      bool hx = ctx.hasX, hy = ctx.hasY;
      ctx.hasX = ctx.hasY = false;
      p.ops.push_back({Program::K, 0, 0, eval(e, ctx)});
      ctx.hasX = hx; ctx.hasY = hy;
      return;
    }
    switch (e.kind) {
    case Expr::NUM: p.ops.push_back({Program::K, 0, 0, e.num}); return;
    case Expr::VAR:
      if (e.name == ctx.xName) { p.ops.push_back({Program::X}); p.usesX = true; }
      else { p.ops.push_back({Program::Y}); p.usesY = true; }
      return;
    case Expr::NEG: emit(*e.args[0]); p.ops.push_back({Program::NEG}); return;
    case Expr::BIN: {
      if (e.op != '+' && e.op != '-' && e.op != '*' && e.op != '/' && e.op != '^') { fail = true; return; } // a comparison: read by eval
      emit(*e.args[0]);
      emit(*e.args[1]);
      Program::Code c = e.op == '+' ? Program::ADD : e.op == '-' ? Program::SUB : e.op == '*' ? Program::MUL
                       : e.op == '/' ? Program::DIV : Program::POW;
      p.ops.push_back({c});
      return;
    }
    case Expr::CALL: {
      int f = fn1Of(e.name);
      size_t n = e.args.size();
      if (f >= 0 && n == 1) { emit(*e.args[0]); p.ops.push_back({Program::FN1, (unsigned char)f}); return; }
      if ((e.name == "pow" || e.name == "atan2") && n == 2) {
        emit(*e.args[0]); emit(*e.args[1]);
        p.ops.push_back({Program::FN2, (unsigned char)(e.name == "pow" ? POW2 : ATAN2)});
        return;
      }
      if ((e.name == "min" || e.name == "max") && n >= 1 && n < 255) {
        for (auto &a : e.args) emit(*a);
        p.ops.push_back({e.name == "min" ? Program::FNN_MIN : Program::FNN_MAX, 0, (unsigned char)n});
        return;
      }
      if (e.name == "clamp" && n == 3) {
        for (auto &a : e.args) emit(*a);
        p.ops.push_back({Program::CLAMP});
        return;
      }
      fail = true; // an engine function of x or y (a path call, deriv ...)
      return;
    }
    default: fail = true; return; // a member can't depend on x or y
    }
  }
};
} // namespace

Program compile(const Expr &e, EvalCtx &ctx) {
  Program p;
  Compiler c{ctx, p};
  c.emit(e);
  p.ok = !c.fail;
  return p;
}

double Program::run(double x, double y) const {
  double st[64];
  int sp = 0;
  for (const Op &o : ops) {
    switch (o.code) {
    case K: st[sp++] = o.k; break;
    case X: st[sp++] = x; break;
    case Y: st[sp++] = y; break;
    case ADD: sp--; st[sp - 1] += st[sp]; break;
    case SUB: sp--; st[sp - 1] -= st[sp]; break;
    case MUL: sp--; st[sp - 1] *= st[sp]; break;
    case DIV: sp--; st[sp - 1] /= st[sp]; break;
    case POW: sp--; st[sp - 1] = std::pow(st[sp - 1], st[sp]); break;
    case NEG: st[sp - 1] = -st[sp - 1]; break;
    case FN1: {
      double &a = st[sp - 1];
      switch (o.fn) {
      case SIN: a = std::sin(a); break;
      case COS: a = std::cos(a); break;
      case TAN: a = std::tan(a); break;
      case ASIN: a = std::asin(a); break;
      case ACOS: a = std::acos(a); break;
      case ATAN: a = std::atan(a); break;
      case EXP: a = std::exp(a); break;
      case LOG: a = std::log(a); break;
      case LOG10: a = std::log10(a); break;
      case SQRT: a = std::sqrt(a); break;
      case ABS: a = std::fabs(a); break;
      case FLOOR: a = std::floor(a); break;
      case CEIL: a = std::ceil(a); break;
      case ROUND: a = std::round(a); break;
      default: a = (a > 0) - (a < 0); break;
      }
      break;
    }
    case FN2: sp--; st[sp - 1] = o.fn == POW2 ? std::pow(st[sp - 1], st[sp]) : std::atan2(st[sp - 1], st[sp]); break;
    case FNN_MIN: case FNN_MAX: {
      double r = st[sp - o.n];
      for (int i = sp - o.n + 1; i < sp; i++) r = o.code == FNN_MIN ? std::fmin(r, st[i]) : std::fmax(r, st[i]);
      sp -= o.n;
      st[sp++] = r;
      break;
    }
    case CLAMP: sp -= 2; st[sp - 1] = std::fmin(std::fmax(st[sp - 1], st[sp]), st[sp + 1]); break;
    }
    if (sp >= 62) return NaN; // too deep for the fixed stack: the caller can fall back to eval
  }
  return sp == 1 ? st[0] : NaN;
}

} // namespace mk
