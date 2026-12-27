// What the stage works out by itself: the functions of numbers an {expression} may call beyond the calculator's
// own (sin, sqrt, min …: expr.cpp). Whole numbers and bits, chance, random draws, small linear algebra, a fit.
//   {choose(5, 2)}   {binompmf(k, 10, 0.5)}   {randint(1, 6, i)}   {signed(a + b, 8)}   {eig1(2, 1, 1, 2)}
// Every one is a pure function of its arguments: no state, no clock, no system's own random numbers, so a script
// says the same thing each time it is played and on every system. A draw is random in which one is asked for
// (`rand(7)` is the seventh draw, always the same number), which is also what lets a slider move a simulation:
// `coin(p, i)` turns from 0 to 1 at one p for each i.
// No raylib: tests/test_calc.cpp.
#pragma once
#include <string>
#include <vector>

namespace mk::calc {

// false: no function of that name takes that many numbers
bool fn(const std::string &name, const std::vector<double> &args, double &out);

// The i-th draw of stream j: a number in [0, 1) that depends on nothing else. k is one more number to tell draws
// apart by, for a simulation whose two counters are i and j; left at 0 it is the draw of i and j alone
double uniform(double i, double j = 0, double k = 0);

// Which arguments of a function are whole numbers by what the function is (bit i: argument i): the n of fact(n),
// both of choose(n, k), the number and the width of unsigned(x, 8), the numbers that say which draw. 0: none
unsigned wholeArgs(const std::string &name);

// The least-squares line through the points (x[i], y[i]): of all lines the one whose misses, squared and added up,
// are least. `corr` says how closely the points keep to a line (-1 to 1; not a number when every y is the same).
// False when no line is the best: fewer than two points, or every point at one x.
struct Line {
  double slope = 0, intercept = 0, corr = 0;
};
bool fitLine(const std::vector<double> &x, const std::vector<double> &y, Line &out);

// A whole number written in base 2, 8 or 16 with at least `digits` digits ("00001101", "0d"); a negative one as
// its two's complement pattern of that many digits. "?" for what is not a whole number or does not fit
std::string inBase(double v, int base, int digits);

} // namespace mk::calc
