// Tiny arithmetic expression language used inside {braces} in the markup.
//   {1 + h}   {f(1+h)}   {mean(score)}   {sin(x)*2}   {alice.balance - bob.balance}
// A comparison is 1 or 0 ({h < 0.5}), `if(c, a, b)` reads only the branch it takes, and some forms bind a name
// and run an expression through it: {sum(k, 1, n, 1/k^2)}, {root(x, 0, 2, x^2 - 2)}, {iter(x, 1, 5, (x + 2/x)/2)}.
// What can be called beyond the calculator's own functions is calc.hpp.
#pragma once
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace mk {

struct Expr;
using ExprPtr = std::shared_ptr<Expr>;

struct Expr {
  enum Kind { NUM, VAR, MEMBER, CALL, BIN, NEG } kind = NUM;
  double num = 0;
  std::string name, member; // VAR: name; MEMBER: name.member; CALL: name(args)
  char op = 0;              // BIN: + - * / ^, and comparisons: < > l (<=) g (>=) = (==) ! (!=)
  std::vector<ExprPtr> args;
  // CALL, said once when it is parsed: the arguments read as whole numbers (bit i: the n of bit(n, 0)), and those
  // read as the call itself is (what min, abs or a remainder hand on, the branches of an if)
  unsigned whole = 0, same = 0;
};

// The engine resolves names; return false from a hook to fall back to built-ins.
struct EvalCtx {
  double x = 0;
  bool hasX = false;
  const char *xName = "x";  // "t" while sampling a parametric path, "u" for a parametric surface
  double y = 0;             // the second free variable of a field f(x, y)
  bool hasY = false;
  const char *yName = "y";  // "v" for a parametric surface
  // the names bound around what is being read, innermost last: the k of sum(k, 1, n, …)
  std::vector<std::pair<std::string, double>> locals;
  // Inside an argument that is a whole number by what its function is (the n of bit(n, 0)): the engine reads a
  // number that is on its way from one whole number to another as the nearer of them
  bool whole = false;
  virtual ~EvalCtx() = default;
  virtual bool var(const std::string &name, double &out) = 0;
  virtual bool member(const std::string &id, const std::string &prop, double &out) = 0;
  virtual bool call(const std::string &name, const std::vector<ExprPtr> &args, double &out, int depth) = 0;
};

// While another thing's own expression is read (a curve a sum calls, a property an expression names), the names
// bound around the call are not its names: hidden, and back when it is done.
struct Elsewhere {
  EvalCtx &ctx;
  std::vector<std::pair<std::string, double>> kept;
  explicit Elsewhere(EvalCtx &c) : ctx(c) { kept.swap(ctx.locals); }
  ~Elsewhere() { kept.swap(ctx.locals); }
  Elsewhere(const Elsewhere &) = delete;
  Elsewhere &operator=(const Elsewhere &) = delete;
};

// What is written inside an argument is read as that argument is: as whole numbers, or as any numbers
struct ReadAs {
  EvalCtx &ctx;
  bool kept;
  ReadAs(EvalCtx &c, bool whole) : ctx(c), kept(c.whole) { c.whole = whole; }
  ~ReadAs() { ctx.whole = kept; }
  ReadAs(const ReadAs &) = delete;
};

ExprPtr parseExpr(const std::string &src, std::string &err);
// Which outermost bound form is being worked out: a number of its own while one runs, 0 outside any. Its name is
// hidden from every other thing's value, so nothing it asks of the stage changes from one run to the next.
long long boundRun();
// How many answers have been cut short for where they were asked from (a form's runs spent by the form around it,
// an expression too deep inside others): one that grew while a value was worked out says that value is that
// asking's alone.
long exprCuts();
double eval(const Expr &e, EvalCtx &ctx, int depth = 0);
// every identifier the expression mentions (ids of marks it depends on)
void exprNames(const Expr &e, std::vector<std::string> &out);
// the names it reads as whole numbers: what stands in an argument that is one (the n and k of choose(n, k), the
// a and b of bit(a + b, 0)). `whole`: the expression as a whole is read so
void exprWholeNames(const Expr &e, std::vector<std::string> &out, bool whole = false);
// whether the expression reads `name` as the outside world's (a name a form binds is its own inside that form)
bool exprUses(const Expr &e, const std::string &name);

// A compiled expression: a flat stack program in the free variables x and y (named by ctx.xName, ctx.yName). Everything that doesn't
// depend on them (other marks, params, constants) is evaluated once, at compile time, through ctx.
// Fields evaluate f at thousands of points per frame; the tree walk does string lookups per node.
// ok is false when a part depending on x or y can't be compiled (an engine call such as f(x) on a
// path); then use eval() with ctx.x / ctx.y set.
struct Program {
  enum Code : unsigned char { K, X, Y, ADD, SUB, MUL, DIV, POW, NEG, FN1, FN2, FNN_MIN, FNN_MAX, CLAMP };
  struct Op {
    Code code;
    unsigned char fn = 0, n = 0; // which built-in, how many arguments
    double k = 0;
  };
  std::vector<Op> ops;
  bool ok = false;
  bool usesX = false, usesY = false;
  double run(double x, double y) const;
};
Program compile(const Expr &e, EvalCtx &ctx);

} // namespace mk
