// Unit tests for what the stage works out by itself: the functions an expression may call (markup/calc.cpp), the
// forms that bind a name and the comparisons (markup/expr.cpp), and `each` (markup/script.cpp). No raylib.
//   make test
#include "doctest/doctest.h"
#include "../markup/calc.hpp"
#include "../markup/expr.hpp"
#include "../markup/script.hpp"
#include <algorithm>
#include <cmath>
#include <map>
#include <set>

using namespace mk;
using doctest::Approx;

namespace {

// a stage of plain numbers, and one curve: f(x) = x² - 2, read with x set as the engine reads a path
struct Stage : EvalCtx {
  std::map<std::string, double> vars;
  std::set<std::string> moving; // on their way from one whole number to another: read as the nearer where one is wanted
  bool var(const std::string &n, double &out) override {
    auto it = vars.find(n);
    if (it == vars.end()) return false;
    out = whole && moving.count(n) ? std::round(it->second) : it->second;
    return true;
  }
  bool member(const std::string &, const std::string &, double &) override { return false; }
  bool call(const std::string &name, const std::vector<ExprPtr> &args, double &out, int depth) override {
    if (name != "f" || args.size() != 1) return false;
    double at = eval(*args[0], *this, depth); // the argument is the caller's: its names are in scope
    Elsewhere own(*this);                     // the curve's own expression is not
    double k;
    out = at * at - 2 + (var("k", k) ? k : 0); // f leans on the stage's k, never on a k someone bound
    return true;
  }
};

double value(const std::string &src, Stage *stage = nullptr) {
  std::string err;
  ExprPtr e = parseExpr(src, err);
  REQUIRE_MESSAGE(err.empty(), src << ": " << err);
  Stage own;
  return eval(*e, stage ? *stage : own);
}
double fn(const std::string &name, std::vector<double> args) {
  double out = 0;
  REQUIRE_MESSAGE(calc::fn(name, args, out), name << " with " << args.size() << " numbers");
  return out;
}
std::vector<std::string> ids(const Script &s) {
  std::vector<std::string> out;
  for (auto &st : s.steps) out.push_back(st.main.id);
  return out;
}

} // namespace

TEST_CASE("whole numbers: mod and div go by the floor, gcd, lcm, fact, choose, isprime") {
  CHECK(fn("mod", {7, 3}) == 1);
  CHECK(fn("mod", {-7, 3}) == 2); // the remainder a clock shows, not C's
  CHECK(fn("div", {-7, 3}) == -3);
  CHECK(std::isnan(fn("mod", {7, 0})));
  CHECK(fn("gcd", {84, 36}) == 12);
  CHECK(fn("lcm", {4, 6}) == 12);
  CHECK(fn("fact", {0}) == 1);
  CHECK(fn("fact", {10}) == 3628800);
  CHECK(std::isnan(fn("fact", {2.5})));
  CHECK(std::isnan(fn("fact", {-1})));
  CHECK(fn("choose", {5, 2}) == 10);
  CHECK(fn("choose", {52, 5}) == 2598960); // poker hands, to the unit
  CHECK(fn("choose", {5, 7}) == 0);
  CHECK(fn("isprime", {97}) == 1);
  CHECK(fn("isprime", {91}) == 0);
  CHECK(fn("isprime", {1}) == 0);
}

TEST_CASE("bits: patterns of n bits, two's complement, and how a number is written in base 2 and 16") {
  CHECK(fn("band", {12, 10}) == 8);
  CHECK(fn("bor", {12, 10}) == 14);
  CHECK(fn("bxor", {12, 10}) == 6);
  CHECK(fn("shl", {3, 4}) == 48);
  CHECK(fn("shr", {48, 4}) == 3);
  CHECK(fn("bit", {5, 0}) == 1);
  CHECK(fn("bit", {5, 1}) == 0);
  CHECK(fn("ones", {255}) == 8);
  CHECK(fn("unsigned", {-1, 8}) == 255);
  CHECK(fn("unsigned", {200 + 100, 8}) == 44); // an 8-bit add that overflows
  CHECK(fn("signed", {200, 8}) == -56);
  CHECK(fn("signed", {127, 8}) == 127);
  CHECK(fn("signed", {127 + 1, 8}) == -128); // the largest plus one is the smallest
  CHECK(fn("bnot", {5, 4}) == 10);
  CHECK(std::isnan(fn("band", {1.5, 3})));
  CHECK(calc::inBase(13, 2, 8) == "00001101");
  CHECK(calc::inBase(255, 16, 1) == "ff");
  CHECK(calc::inBase(-3, 2, 8) == "11111101");
  CHECK(calc::inBase(0, 2, 1) == "0");
  CHECK(calc::inBase(-200, 2, 8) == "?"); // eight bits hold -128 at the least
  CHECK(calc::inBase(2.5, 2, 8) == "?");
}

TEST_CASE("chance: the binomial, Poisson, geometric, normal and exponential say what the textbook says") {
  CHECK(fn("binompmf", {2, 4, 0.5}) == Approx(0.375));
  CHECK(fn("binompmf", {0, 10, 0}) == 1);
  CHECK(fn("binompmf", {11, 10, 0.3}) == 0);
  CHECK(fn("binomcdf", {4, 4, 0.3}) == Approx(1));
  CHECK(fn("binomcdf", {1, 4, 0.5}) == Approx(0.3125));
  double all = 0;
  for (int k = 0; k <= 30; k++) all += fn("binompmf", {(double)k, 30, 0.37});
  CHECK(all == Approx(1)); // the chances of everything that can happen
  CHECK(fn("poissonpmf", {0, 2}) == Approx(std::exp(-2.0)));
  CHECK(fn("poissoncdf", {3, 2}) == Approx(0.857123).epsilon(1e-5));
  CHECK(fn("geompmf", {3, 0.5}) == Approx(0.125));
  CHECK(fn("normalcdf", {0}) == Approx(0.5));
  CHECK(fn("normalcdf", {1.96}) == Approx(0.975).epsilon(1e-4));
  CHECK(fn("normalcdf", {110, 100, 10}) == Approx(0.841345).epsilon(1e-5));
  CHECK(fn("normalpdf", {0}) == Approx(0.398942).epsilon(1e-5));
  CHECK(fn("expcdf", {1, 2}) == Approx(1 - std::exp(-2.0)));
  CHECK(std::isnan(fn("binompmf", {1, 4, 1.5})));
  CHECK(std::isnan(fn("normalcdf", {0, 0, -1})));
}

TEST_CASE("draws: the same draw is the same number, and many of them are spread as they should be") {
  CHECK(calc::uniform(7) == calc::uniform(7));
  CHECK(calc::uniform(7) != calc::uniform(8));
  CHECK(calc::uniform(7, 1) != calc::uniform(7, 2)); // another stream
  double both = 0, one = 0, other = 0; // two streams know nothing of each other: two dice, not one die twice
  for (int i = 0; i < 20000; i++) {
    double a = calc::uniform(i, 1), b = calc::uniform(i, 2);
    both += a * b; one += a; other += b;
  }
  CHECK(both / 20000 - (one / 20000) * (other / 20000) == Approx(0).scale(1).epsilon(0.003));
  // a system's own random numbers are never asked: these three are the same on every system, for ever (worked out
  // a second time by hand, in another language, from the two lines of arithmetic in calc.cpp)
  CHECK(calc::uniform(0) == Approx(0.6446801068258218).epsilon(1e-15));
  CHECK(calc::uniform(1) == Approx(0.6722935199683944).epsilon(1e-15));
  CHECK(calc::uniform(1, 1) == Approx(0.639378566311375).epsilon(1e-15));
  const int n = 20000;
  double sum = 0, normal = 0, normalSq = 0;
  int faces[7] = {0}, heads = 0, low = 0;
  for (int i = 0; i < n; i++) {
    double u = fn("rand", {(double)i});
    REQUIRE((u >= 0 && u < 1));
    sum += u;
    low += u < 0.1;
    faces[(int)fn("randint", {1, 6, (double)i})]++;
    heads += (int)fn("coin", {0.3, (double)i});
    double z = fn("randn", {(double)i});
    normal += z;
    normalSq += z * z;
  }
  CHECK(sum / n == Approx(0.5).epsilon(0.02));
  CHECK(low / (double)n == Approx(0.1).epsilon(0.08));
  for (int f = 1; f <= 6; f++) CHECK_MESSAGE(faces[f] / (double)n == Approx(1 / 6.0).epsilon(0.06), "face " << f);
  CHECK(faces[0] == 0);
  CHECK(heads / (double)n == Approx(0.3).epsilon(0.05));
  CHECK(normal / n == Approx(0).scale(1).epsilon(0.03));
  CHECK(normalSq / n == Approx(1).epsilon(0.04));
  // a coin turns over once as its chance grows: a slider moves a crowd one way, nobody flips back
  for (int i = 0; i < 200; i++) {
    int turns = 0;
    for (int p = 1; p <= 100; p++) turns += fn("coin", {p / 100.0, (double)i}) != fn("coin", {(p - 1) / 100.0, (double)i});
    CHECK_MESSAGE(turns <= 1, "draw " << i);
  }
  CHECK(std::isnan(fn("rand", {NAN})));
  CHECK(std::isnan(fn("randint", {6, 1, 0}))); // from 6 to 1 is no range
}

TEST_CASE("draws: a third number, for a simulation with two counters that needs a second draw of its own") {
  // left out is 0, so every draw of before is the number it was
  CHECK(calc::uniform(7, 2, 0) == calc::uniform(7, 2));
  CHECK(calc::uniform(7, 0, 0) == calc::uniform(7));
  CHECK(calc::uniform(7, 2, 1) != calc::uniform(7, 2));
  CHECK(calc::uniform(7, 2, 1) != calc::uniform(7, 1, 2)); // which number stands where is part of which draw
  CHECK(calc::uniform(7, 2, 1) != calc::uniform(7, 2, 2));
  // the same on every system, for ever: worked out a second time in another language, as the three above
  CHECK(calc::uniform(1, 1, 1) == Approx(0.869278492336206).epsilon(1e-15));
  CHECK(calc::uniform(3, 1, 2) == Approx(0.8903349473392955).epsilon(1e-15));
  CHECK(calc::uniform(3, 2, 1) == Approx(0.6868694223164441).epsilon(1e-15));
  for (double i : {0.0, 1.0, 5.0}) {
    CHECK(fn("rand", {i, 2, 0}) == fn("rand", {i, 2}));
    CHECK(fn("randint", {1, 6, i, 2, 0}) == fn("randint", {1, 6, i, 2}));
    CHECK(fn("coin", {0.4, i, 2, 0}) == fn("coin", {0.4, i, 2}));
    CHECK(fn("randn", {i, 2, 0}) == fn("randn", {i, 2}));
  }
  // flip i of game g: the coin and the die of one flip are one draw (heads at 1/2 is the die at 1 to 3) unless the
  // coin is given a number of its own, and then neither knows of the other
  const int games = 200, flips = 100, n = games * flips;
  int same = 0, own = 0, heads = 0, faces[7] = {0};
  double sum = 0, normal = 0, normalSq = 0;
  for (int g = 1; g <= games; g++) {
    for (int i = 1; i <= flips; i++) {
      const double die = fn("randint", {1, 6, (double)i, (double)g});
      same += fn("coin", {0.5, (double)i, (double)g}) == (die <= 3);
      const double coin = fn("coin", {0.5, (double)i, (double)g, 3});
      own += coin == (die <= 3);
      heads += (int)coin;
      faces[(int)fn("randint", {1, 6, (double)i, (double)g, 3})]++;
      const double u = fn("rand", {(double)i, (double)g, 3});
      REQUIRE((u >= 0 && u < 1));
      sum += u;
      const double z = fn("randn", {(double)i, (double)g, 3});
      normal += z;
      normalSq += z * z;
    }
  }
  CHECK(same == n);
  CHECK(own / (double)n == Approx(0.5).epsilon(0.03));
  CHECK(heads / (double)n == Approx(0.5).epsilon(0.03));
  for (int f = 1; f <= 6; f++) CHECK_MESSAGE(faces[f] / (double)n == Approx(1 / 6.0).epsilon(0.06), "face " << f);
  CHECK(sum / n == Approx(0.5).epsilon(0.02));
  CHECK(normal / n == Approx(0).scale(1).epsilon(0.03));
  CHECK(normalSq / n == Approx(1).epsilon(0.04));
  for (int i = 0; i < 50; i++) { // on a number of its own a coin still turns over once as its chance grows
    int turns = 0;
    for (int p = 1; p <= 100; p++) turns += fn("coin", {p / 100.0, (double)i, 4, 3}) != fn("coin", {(p - 1) / 100.0, (double)i, 4, 3});
    CHECK_MESSAGE(turns <= 1, "draw " << i);
  }
  CHECK(std::isnan(fn("coin", {0.5, 1, 1, NAN})));
  CHECK(std::isnan(fn("randint", {1, 6, 1, 1, NAN})));
  double out = 0; // and no more than three: a number too many is still said, not swallowed
  CHECK(!calc::fn("rand", {1, 2, 3, 4}, out));
  CHECK(!calc::fn("coin", {0.5, 1, 2, 3, 4}, out));
  CHECK(!calc::fn("randint", {1, 6, 1, 2, 3, 4}, out));
  CHECK(!calc::fn("randn", {1, 2, 3, 4}, out));
}

TEST_CASE("small linear algebra: det, the eigenvalues of a 2 by 2, dot and norm") {
  CHECK(fn("det", {2, 1, 1, 3}) == 5);
  CHECK(fn("det", {2, 0, 0, 0, 3, 0, 0, 0, 4}) == 24);
  CHECK(fn("eig1", {2, 1, 1, 2}) == Approx(3));
  CHECK(fn("eig2", {2, 1, 1, 2}) == Approx(1));
  CHECK(std::isnan(fn("eig1", {0, -1, 1, 0}))); // a quarter turn keeps no direction
  CHECK(fn("dot", {1, 2, 3, 4}) == 11);
  CHECK(fn("dot", {1, 0, 0, 0, 1, 0}) == 0);
  CHECK(fn("norm", {3, 4}) == 5);
  double out;
  CHECK(!calc::fn("det", {1, 2, 3}, out)); // no such function of three numbers
  CHECK(!calc::fn("nosuch", {1}, out));
}

TEST_CASE("expressions call them, compare, and choose") {
  CHECK(value("choose(5, 2) + fact(3)") == 16);
  CHECK(value("3 < 5") == 1);
  CHECK(value("3 >= 5") == 0);
  CHECK(value("2 + 2 == 4") == 1);
  CHECK(value("2 + 2 != 4") == 0);
  CHECK(value("(1 < 2) + (2 <= 2) + (3 > 4)") == 2);
  CHECK(std::isnan(value("nothing < 1"))); // what is not a number is neither less nor more
  CHECK(value("if(3 > 2, 10, 20)") == 10);
  CHECK(value("if(0, 10, 20)") == 20);
  CHECK(value("if(1, 5, nothing)") == 5); // the branch not taken is not read
  CHECK(value("and(1 < 2, 2 < 3)") == 1);
  CHECK(value("or(1 > 2, not(1))") == 0);
  CHECK(value("signed(100 + 100, 8)") == -56);
}

TEST_CASE("the forms that bind a name: sum, prod, iter, root, argmin, argmax, integral, deriv") {
  CHECK(value("sum(k, 1, 100, k)") == 5050);
  CHECK(value("sum(k, 1, 0, k)") == 0); // an empty range
  CHECK(value("sum(k, 0, 4, choose(4, k))") == 16);
  CHECK(value("prod(k, 1, 5, k)") == 120);
  CHECK(value("sum(k, 1, 2000, 1/k^2)") == Approx(M_PI * M_PI / 6).epsilon(1e-3));
  CHECK(value("iter(x, 1, 6, (x + 2/x)/2)") == Approx(std::sqrt(2.0))); // Newton's steps for the root of 2
  CHECK(value("iter(x, 1, 0, x + 1)") == 1);
  CHECK(value("root(x, 0, 2, x^2 - 2)") == Approx(std::sqrt(2.0)).epsilon(1e-12));
  CHECK(value("root(x, 0, 10, cos(x))") == Approx(M_PI / 2)); // the first zero, not any zero
  CHECK(std::isnan(value("root(x, 0, 1, x^2 + 1)")));
  CHECK(value("argmin(x, -3, 5, (x - 1)^2 + 4)") == Approx(1).epsilon(1e-6));
  CHECK(value("argmax(x, 0, 3, sin(x))") == Approx(M_PI / 2).epsilon(1e-6));
  CHECK(value("argmin(x, 0, 4, x)") == Approx(0).scale(1).epsilon(1e-6)); // at the end of the range
  CHECK(value("integral(x, 0, 1, x^2)") == Approx(1 / 3.0));
  CHECK(value("deriv(x, 2, x^3)") == Approx(12).epsilon(1e-6));
  CHECK(value("sum(i, 1, 3, sum(j, 1, i, 1))") == 6); // one inside another
  CHECK(value("sum(k, 1, 4, if(mod(k, 2) == 0, k, 0))") == 6);
}

TEST_CASE("a bound name is the form's own: it hides a thing of that name inside, and nothing outside") {
  Stage s;
  s.vars = {{"k", 100}, {"n", 3}};
  CHECK(value("sum(k, 1, n, k)", &s) == 6); // k is 1, 2, 3 inside; n is the stage's
  CHECK(value("sum(k, 1, n, k) + k", &s) == 106); // and the stage's k again outside
  CHECK(value("sum(j, k, k + 2, 1)", &s) == 3); // the ends of a range are read outside the name's scope
  CHECK(value("sum(k, 1, 3, f(k))", &s) == (1 - 2 + 100) + (4 - 2 + 100) + (9 - 2 + 100)); // the curve's k is the stage's
  CHECK(s.locals.empty());
  std::string err;
  ExprPtr own = parseExpr("sum(x, 1, 3, x)", err), uses = parseExpr("sum(k, 1, 3, k * x)", err), ends = parseExpr("sum(x, 1, x, 2)", err);
  CHECK(!exprUses(*own, "x")); // its own x: nothing to sample over
  CHECK(exprUses(*uses, "x"));
  CHECK(exprUses(*ends, "x")); // the range's end is the outside x
  s.x = 2; s.hasX = true;
  CHECK(value("sum(k, 1, 3, k * x)", &s) == 12); // a partial sum as a curve: x is the curve's
  CHECK(value("root(x, 0, 2, x^2 - 2) * x", &s) == Approx(2 * std::sqrt(2.0))); // bound inside, the curve's outside
  Program fold = compile(*own, s), walk = compile(*uses, s);
  CHECK(fold.ok); // no free x: worked out once
  CHECK(fold.run(9, 9) == 6);
  CHECK(!walk.ok); // read by the tree walk, with x set
}

TEST_CASE("an expression that would hold the stage up, or take its stack, is not a number and not a crash") {
  CHECK(std::isnan(value("sum(k, 1, 1000000, k)")));
  CHECK(std::isnan(value("sum(i, 1, 1000, sum(j, 1, 1000, 1))"))); // a million runs between two forms
  CHECK(std::isnan(value("iter(x, 1, 1e9, x + 1)")));
  CHECK(value("sum(k, 1, 20000, 1)") == 20000); // what a lesson can ask for is there
  CHECK(std::isnan(value("sum(k, 1, 5, sum(k, 1, nothing, 1))")));
  std::string err;
  parseExpr(std::string(100000, '(') + "1" + std::string(100000, ')'), err);
  CHECK(err == "nested too deeply");
  parseExpr(std::string(100000, '-') + "1", err);
  CHECK(err == "nested too deeply");
  std::string deep;
  for (int i = 0; i < 5000; i++) deep += "sin(";
  parseExpr(deep + "1" + std::string(5000, ')'), err);
  CHECK(err == "nested too deeply");
  parseExpr(std::string(150, '(') + "1" + std::string(150, ')'), err);
  CHECK(err.empty()); // as deep as anyone writes
  CHECK(value("-(-(-(2)))") == -2);
}

TEST_CASE("what two readings of this code found: forms that never ended, numbers misread, values that were wrong") {
  CHECK(std::isfinite(value("sum(k, 2^53 - 2, 2^53 + 2, 1)"))); // past 2^53 a number plus one is itself: the loop ran for ever
  CHECK(std::isinf(fn("choose", {2e7, 1e7}))); // and is not worked out ten million steps past what a double holds
  std::string err, towers = "2", chain = "1", terms = "1";
  for (int i = 0; i < 100000; i++) { towers += "^2"; chain += "+1"; }
  parseExpr(towers, err);
  CHECK(err == "nested too deeply"); // a power is one level down each time: it took the stack
  parseExpr(chain, err);
  CHECK(err == "too long"); // and a sum of a hundred thousand terms is a tree that deep
  for (int i = 0; i < 60; i++) terms += " + 1";
  CHECK(value(terms) == 61); // what anyone writes out is read
  // an exponent has its sign and its digits, or it is no exponent
  CHECK(value("1e+5") == 100000);
  CHECK(value("1e-3") == Approx(0.001));
  CHECK(value("2E3") == 2000);
  Stage s;
  s.vars = {{"p", 3}};
  CHECK(value("2e-p", &s) == Approx(2 * M_E - 3)); // twice e, less p
  parseExpr("1.2.3", err);
  CHECK(err == "'1.2.3' is not a number");
  // eigenvalues that are equal are eigenvalues
  CHECK(fn("eig1", {0.3, 0, 0, 0.3}) == Approx(0.3));
  CHECK(fn("eig2", {0.3, 0, 0, 0.3}) == Approx(0.3));
  CHECK(fn("eig1", {2, 1, 0, 2}) == 2);
  CHECK(fn("eig1", {2, 0, 0, 3}) == 3);
  CHECK(std::isnan(fn("eig1", {0, -1, 1, 0}))); // a quarter turn has none
  // the chance of at most k: no count, no chance; no such distribution, none either
  CHECK(std::isnan(fn("binomcdf", {NAN, 10, 0.5})));
  CHECK(std::isnan(fn("binomcdf", {3, -5, 0.5})));
  CHECK(std::isnan(fn("poissoncdf", {INFINITY, -5})));
  CHECK(fn("binomcdf", {INFINITY, 10, 0.5}) == Approx(1));
  CHECK(fn("mod", {-1e-20, 3}) == 0); // a hair below nothing is not the divisor
  CHECK(std::isnan(fn("gcd", {500000000.4, 2}))); // a fraction is no whole number, however large the number
  // least and most: never where the expression has no value, and on level ground the first place
  CHECK(value("argmin(x, 0, 2, sqrt(1 - x))") == Approx(1).epsilon(1e-3));
  CHECK(value("argmin(x, 2, 5, 7)") == Approx(2).epsilon(1e-6));
  // a zero is where the expression comes to nothing: not a pole, not a jump, and the look goes on past both
  CHECK(std::isnan(value("root(x, 1, 2, 1/(x - 1.5))")));
  CHECK(value("root(x, 0, 3, if(x < 1, 1/(x - 0.5), x - 2))") == Approx(2));
  // an area under an area, and the root of one: forms inside forms keep to the runs they share
  CHECK(value("integral(x, 0, 1, integral(y, 0, 1, x*y))") == Approx(0.25));
  CHECK(value("root(c0, 0, 10, integral(x, 0, c0, 1) - 7)") == Approx(7));
  CHECK(value("deriv(x, 1000000, x^2)") == Approx(2000000).epsilon(1e-9)); // a step in proportion, far from zero
}

// ---- each
TEST_CASE("a number is read as a whole number only where a function takes one: its own arguments, through sums and what hands numbers on") {
  Stage s;
  s.vars = {{"b", 2.37}, {"t", 0.45}, {"p", 0.3}};
  s.moving = {"b", "t", "p"};
  CHECK(value("bit(b, 0)", &s) == 0);            // 2, which is even
  CHECK(value("unsigned(5 + b, 4)", &s) == 7);
  CHECK(value("b + 0", &s) == 2.37);             // any number will do here
  CHECK(value("bit(floor(t * 8), 0)", &s) == 1); // floor takes any number: 3.6 is 3; a t read as 0 would say 0
  CHECK(value("binompmf(1, 2, p)", &s) == doctest::Approx(0.42)); // the count and the trials are whole numbers, the chance is not
  CHECK(value("choose(4, min(b, 9))", &s) == 6); // the smaller of two hands its numbers on
  CHECK(value("sin(min(b, 9))", &s) == doctest::Approx(std::sin(2.37)));
  CHECK(value("sum(i, 1, 2 * b, i)", &s) == 10); // a sum runs between whole numbers: to 4, never to the 5 that 4.74 rounds to
  CHECK(value("sum(i, 1, 2, b)", &s) == doctest::Approx(4.74)); // what it adds up is any number
  CHECK(value("iter(x, 0, b, x + 1)", &s) == 2);
  CHECK(value("bit(if(b > 2.2, b, 9), 0)", &s) == 0); // the test reads 2.37, the branch taken is the whole number asked for
  CHECK(value("randint(1, 6, b)", &s) == value("randint(1, 6, 2)")); // which draw is a whole number
  CHECK(value("coin(p, b)", &s) == value("coin(0.3, 2)"));
  CHECK(value("coin(p, 1, 1, b)", &s) == value("coin(0.3, 1, 1, 2)")); // and so is each number after it
  CHECK(value("rand(1, 1, b)", &s) == value("rand(1, 1, 2)"));
  CHECK(value("randn(1, 1, b)", &s) == value("randn(1, 1, 2)"));
  CHECK(value("randint(1, 6, 1, 1, b)", &s) == value("randint(1, 6, 1, 1, 2)"));
  CHECK(s.whole == false); // and afterwards the stage is read as before

  std::string err;
  std::vector<std::string> names;
  exprWholeNames(*parseExpr("choose(n, 2) + sin(x) + bit(a + b, 3 - k) + binompmf(j, m, p) + floor(t) + sum(i, 1, top, q)", err), names);
  std::sort(names.begin(), names.end());
  CHECK(names == std::vector<std::string>{"a", "b", "j", "k", "m", "n", "top"});
  CHECK(calc::wholeArgs("coin") == 14); // coin(p, i, stream, one more): not the chance
  CHECK(calc::wholeArgs("randint") == 31);
  CHECK(calc::wholeArgs("rand") == 7);
  CHECK(calc::wholeArgs("randn") == 7);
  CHECK(calc::wholeArgs("sqrt") == 0);
}

TEST_CASE("each: one line for every whole number of the range, the name written in") {
  Script s;
  REQUIRE(s.parse("each k in 1..4: mark d{k} dot roll x={k} y={k^2 + 2k} z={k/10} w={k^2 + a} label=\"n = {k}, 2^{5 - k}\"\n"));
  REQUIRE(s.steps.size() == 4);
  CHECK(ids(s) == std::vector<std::string>{"d1", "d2", "d3", "d4"});
  const Line &third = s.steps[2].main;
  CHECK(third.category == "roll");
  CHECK(third.lineNo == 1); // all on the line that made them
  CHECK(findProp(third.props, "x")->type == Value::NUM); // {k} alone is a plain number
  CHECK(findProp(third.props, "x")->num == 3);
  CHECK(findProp(third.props, "y")->type == Value::NUM); // plain arithmetic is worked out: data the stage can scan
  CHECK(findProp(third.props, "y")->num == 15); // 3² + 2·3
  CHECK(findProp(third.props, "z")->num == doctest::Approx(0.3));
  CHECK(findProp(third.props, "w")->type == Value::EXPR); // what names a thing stays an expression, live
  CHECK(findProp(third.props, "w")->str == "3^2 + a");
  CHECK(findProp(third.props, "label")->str == "n = 3, 2^2");
  std::set<int> uids;
  for (auto &st : s.steps) uids.insert(st.main.uid);
  CHECK(uids.size() == 4); // each its own line to whoever counts them
}

TEST_CASE("each: down a range, below zero, only whole names, a formula's brackets, things of one kind") {
  Script down;
  REQUIRE(down.parse("each i in 2..-1: mark p{i} dot x={i} y={i^2 + a.i + i(2) + in}\n"));
  REQUIRE(down.steps.size() == 4);
  CHECK(down.steps[0].main.id == "p2");
  CHECK(findProp(down.steps[3].main.props, "x")->num == -1);
  CHECK(findProp(down.steps[3].main.props, "y")->str == "(-1)^2 + a.i + i(2) + in"); // not a property, a call, or part of a word
  CHECK(down.steps[3].main.id == "p-1");
  Script tex;
  REQUIRE(tex.parse("each k in 11..12: mark t{k} tex tex=\"x_{k} = \\frac{k}{2}\" size=30\n"));
  CHECK(findProp(tex.steps[1].main.props, "tex")->str == "x_{12} = \\frac{12}{2}"); // a formula keeps its own brackets
  Script plain, changed; // with no command in it, too; and one a morph brings
  REQUIRE(plain.parse("each k in 11..12: mark u{k} tex tex=\"x_{k}\"\n"));
  CHECK(findProp(plain.steps[1].main.props, "tex")->str == "x_{12}");
  REQUIRE(changed.parse("mark f tex tex=\"a\"\neach k in 11..12: morph f.tex -> \"a_{k}\" 1s\n"));
  CHECK(changed.steps[2].main.to.str == "a_{12}");
  Script made; // a name made from the number, asked inside an expression: h3's height, and the one before it
  REQUIRE(made.parse("each k in 2..12: mark o{k} label off={h{k}.height - h{k-1}.height} note=\"{h{k}.height}\"\n"));
  CHECK(findProp(made.steps[10].main.props, "off")->str == "h12.height - h11.height");
  CHECK(findProp(made.steps[10].main.props, "note")->str == "{h12.height}");
  Script nest; // and inside a formula's brackets the brackets stay, however deep
  REQUIRE(nest.parse("each k in 11..12: mark n{k} tex tex=\"\\frac{x_{k}}{y_{k + 1}} + \\val{h{k}.height}\"\n"));
  CHECK(findProp(nest.steps[1].main.props, "tex")->str == "\\frac{x_{12}}{y_{13}} + \\val{h12.height}");
  Script kind; // no category of its own: the id's stem, so they share a colour; no label: none, not d1 d2 d3
  REQUIRE(kind.parse("each k in 1..3: mark d{k} dot x={k} y=1\n"));
  CHECK(kind.steps[0].main.category == "d");
  REQUIRE(findProp(kind.steps[0].main.props, "label"));
  CHECK(findProp(kind.steps[0].main.props, "label")->str.empty());
  Script cued;
  REQUIRE(cued.parse("Say: \"Here they |come|come.\"\n@come each k in 1..3: mark d{k} dot x={k} y=1\n"));
  REQUIRE(cued.steps.size() == 4);
  for (size_t i = 1; i < 4; i++) CHECK(cued.steps[i].hook == "come");
}

TEST_CASE("each: rows of columns, a limit said aloud, and what is not a range is read as it was") {
  Script grid;
  REQUIRE(grid.parse("each r in 1..3: each c in 1..2: mark g{r}_{c} dot x={c} y={r}\n"));
  CHECK(ids(grid) == std::vector<std::string>{"g1_1", "g1_2", "g2_1", "g2_2", "g3_1", "g3_2"});
  Script many;
  REQUIRE(many.parse("each k in 1..500: mark d{k} dot x={k} y=1\n"));
  CHECK(many.steps.size() == 200);
  REQUIRE(many.steps[0].main.notes.size() == 1);
  CHECK(many.steps[0].main.notes[0] == "each: 1..500 is 500 lines, only the first 200 are made");
  CHECK(many.steps[1].main.notes.empty());
  Script said;
  CHECK(!said.parse("each k in 1..3: Say: \"Number {k}.\"\n")); // a sentence is said once
  CHECK(said.steps.empty());
  Script list; // a python block's list is the server's to write out; a line of it that reaches the parser is an error, as before
  CHECK(!list.parse("each v in dice.rolls: mark r{i} dot score={v}\n"));
  Script whole, parts; // in pieces or whole, the same lines with the same numbers
  std::string text = "mark a dot x=0 y=0\neach k in 1..3: mark d{k} dot x={k} y=1\nmark b dot x=9 y=9\n";
  whole.parse(text);
  parts.parse(text.substr(0, text.find("each")));
  parts.append(text.substr(text.find("each")));
  REQUIRE(whole.steps.size() == parts.steps.size());
  for (size_t i = 0; i < whole.steps.size(); i++) {
    CHECK(whole.steps[i].main.id == parts.steps[i].main.id);
    CHECK(whole.steps[i].main.uid == parts.steps[i].main.uid);
  }
}

TEST_CASE("each: a comment after it, values written with spaces, rows of one kind, writing left alone, and what it cannot make is said") {
  Script note; // a comment after the line is no part of the lines made: they keep their one kind and their empty name
  REQUIRE(note.parse("each k in 1..2: mark b{k} dot x={k} y=2   # two dots\n"));
  REQUIRE(note.steps.size() == 2);
  CHECK(note.steps[1].main.category == "b");
  REQUIRE(findProp(note.steps[1].main.props, "label"));
  CHECK(findProp(note.steps[1].main.props, "label")->str.empty());
  Script spaced; // an expression written with spaces is one value, not words that look like a category
  REQUIRE(spaced.parse("each k in 1..3: mark v{k} box value={k + 1}\neach k in 1..3: mark w{k} dot x={k} y={min(k, 4) + nothing}\n"));
  CHECK(spaced.steps[0].main.category == "v");
  CHECK(spaced.steps[3].main.category == "w");
  Script rows; // rows of columns are one kind whatever the row, and a row may be as long as its number
  REQUIRE(rows.parse("each r in 1..12: each c in 1..3: mark g{r}_{c} dot x={c} y={r}\neach r in 1..3: each c in 1..{r}: mark t{r}_{c} dot x={c} y={r}\n"));
  REQUIRE(rows.steps.size() == 36 + 6);
  CHECK(rows.steps[0].main.category == "g");
  CHECK(rows.steps[35].main.category == "g");
  CHECK(rows.steps[41].main.category == "t");
  Script full; // more than the stage holds: cut, and said, never the inner line handed on as it was written
  REQUIRE(full.parse("each r in 1..20: each c in 1..30: mark g{r}_{c} dot cell x={c} y={r}\n"));
  CHECK(full.steps.size() == 400);
  REQUIRE(full.steps[0].main.notes.size() == 1);
  CHECK(full.steps[0].main.notes[0] == "each: only the first 400 lines are made");
  Script deep, ends; // four deep, and ends that are no whole numbers: said in words, not "unknown verb"
  deep.parse("each a in 1..2: each b in 1..2: each c in 1..2: each d in 1..2: mark m{a}{b}{c}{d} dot x={a} y={b}\n");
  REQUIRE(deep.errors.size() == 1);
  CHECK(deep.errors[0].find("three deep at most") != std::string::npos);
  ends.parse("each k in 1..n: mark d{k} dot x={k} y=1\n");
  REQUIRE(ends.errors.size() == 1);
  CHECK(ends.errors[0].find("both ends whole numbers") != std::string::npos);
  Script writing; // formulas and sliders made many times over are not a kind to colour alike, and a slider keeps its name
  REQUIRE(writing.parse("each k in 1..2: mark t{k} tex tex=\"x_{k}\"\neach k in 1..2: mark w{k} param value={k} set=learner\n"));
  CHECK(writing.steps[0].main.category.empty());
  CHECK(!findProp(writing.steps[0].main.props, "label"));
  CHECK(!findProp(writing.steps[2].main.props, "label"));
  Script named; // an id that begins with a kind's name does not make that name a category
  REQUIRE(named.parse("each k in 1..2: mark dot{k} dot x={k} y=1\n"));
  CHECK(named.steps[0].main.category == "item");
  CHECK(named.steps[0].main.notes.empty());
  Script cue; // the cue written inside the line, and either way round with `with`
  REQUIRE(cue.parse("Say: \"They |come|come.\"\neach k in 1..2: @come mark p{k} dot x={k} y=1\n"));
  CHECK(cue.steps[1].main.category == "p");
  Script braces; // thirty thousand brackets inside each other are refused, not followed down (it took the stack)
  CHECK(!braces.parse("each k in 1..1: mark a{k} dot x=" + std::string(30000, '{') + "k" + std::string(30000, '}') + " y=1\n"));
}
