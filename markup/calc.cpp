#include "calc.hpp"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <map>

namespace mk::calc {

namespace {

const double NaN = std::numeric_limits<double>::quiet_NaN();
const double kWhole = 9007199254740992.0; // 2^53: up to here every whole number is a double

// a whole number given as a double (3, 3.0000000001: what arithmetic on whole numbers leaves behind)
bool whole(double v, int64_t &out) {
  if (!std::isfinite(v) || std::fabs(v) > kWhole) return false;
  double r = std::round(v);
  if (std::fabs(v - r) > std::fmin(1e-3, 1e-9 * std::fmax(1.0, std::fabs(r)))) return false; // never so loose that a fraction passes
  out = (int64_t)r;
  return true;
}

uint64_t mix(uint64_t z) { // SplitMix64's finalizer: every bit of the input reaches every bit of the output
  z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
  z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
  return z ^ (z >> 31);
}
uint64_t keyOf(double v) { // draws are asked for by whole numbers; any other number is its own bit pattern
  int64_t w;
  if (whole(v, w)) return (uint64_t)w;
  uint64_t bits;
  static_assert(sizeof bits == sizeof v, "a double is 64 bits");
  std::memcpy(&bits, &v, sizeof bits);
  return bits ^ 0xD6E8FEB86659FD93ULL;
}
// A draw is asked for by up to three numbers: which draw, of which stream, and one more for a simulation that has
// spent both on its counters (flip i of game g: the coin beside the die of that flip needs a draw of its own). The
// third is part of the draw only when it is not 0, so a draw asked for by two numbers is the number it always was.
double draw(double i, double j, double k, uint64_t salt) {
  if (!std::isfinite(i) || !std::isfinite(j) || !std::isfinite(k)) return NaN;
  uint64_t h = mix(keyOf(i) + 0x9E3779B97F4A7C15ULL) ^ mix(keyOf(j) + salt);
  if (const uint64_t further = keyOf(k)) h ^= mix(further + 0xC2B2AE3D27D4EB4FULL);
  return (double)(mix(h) >> 11) * (1.0 / 9007199254740992.0); // the top 53 bits: [0, 1)
}

double factorial(double n) {
  int64_t k;
  if (!whole(n, k) || k < 0) return NaN;
  if (k > 170) return std::numeric_limits<double>::infinity();
  double f = 1;
  for (int64_t i = 2; i <= k; i++) f *= (double)i;
  return f;
}
double choose(double n, double k) {
  int64_t N, K;
  if (!whole(n, N) || !whole(k, K) || N < 0) return NaN;
  if (K < 0 || K > N) return 0;
  K = K < N - K ? K : N - K;
  double c = 1;
  // whole at every step; each step at least doubles it, so past what a double holds there is nothing more to work out
  for (int64_t i = 1; i <= K && std::isfinite(c); i++) c = std::round(c * (double)(N - K + i) / (double)i);
  return c;
}
// ln of n choose k, for the chances of many trials (the number itself would not fit)
double lnChoose(double n, double k) { return std::lgamma(n + 1) - std::lgamma(k + 1) - std::lgamma(n - k + 1); }

double binomPmf(double k, double n, double p) {
  int64_t K, N;
  if (!whole(k, K) || !whole(n, N) || N < 0 || !(p >= 0 && p <= 1)) return NaN;
  if (K < 0 || K > N) return 0;
  if (p == 0) return K == 0;
  if (p == 1) return K == N;
  return std::exp(lnChoose((double)N, (double)K) + (double)K * std::log(p) + (double)(N - K) * std::log1p(-p));
}
double poissonPmf(double k, double mean) {
  int64_t K;
  if (!whole(k, K) || !(mean >= 0)) return NaN;
  if (K < 0) return 0;
  if (mean == 0) return K == 0;
  return std::exp((double)K * std::log(mean) - mean - std::lgamma((double)K + 1));
}
// the chance of at most k: the terms added up (a lesson's n is small; past 100000 terms it is not a picture)
template <typename Pmf> double upTo(double k, Pmf pmf) {
  if (std::isnan(k) || std::isnan(pmf(0))) return NaN; // no such count, or no such distribution (trials below none)
  if (!std::isfinite(k)) return k > 0 ? 1 : 0;
  double top = std::floor(k), s = 0;
  if (top < 0) return 0;
  if (top > 100000) return NaN;
  for (double i = 0; i <= top; i++) {
    double t = pmf(i);
    if (std::isnan(t)) return NaN;
    s += t;
  }
  return s < 1 ? s : 1;
}

int64_t gcd(int64_t a, int64_t b) {
  a = a < 0 ? -a : a;
  b = b < 0 ? -b : b;
  while (b) { int64_t t = a % b; a = b; b = t; }
  return a;
}
bool prime(int64_t n) {
  if (n < 2) return false;
  if (n < 4) return true;
  if (n % 2 == 0 || n % 3 == 0) return false;
  for (int64_t d = 5; d * d <= n; d += 6)
    if (n % d == 0 || n % (d + 2) == 0) return false;
  return true;
}

// an n-bit pattern: what is left of a whole number in n bits (a negative one as its two's complement)
bool pattern(double v, double bits, uint64_t &out, int &n) {
  int64_t w, b;
  if (!whole(v, w) || !whole(bits, b) || b < 1 || b > 52) return false;
  n = (int)b;
  out = (uint64_t)w & ((1ULL << n) - 1);
  return true;
}

} // namespace

double uniform(double i, double j, double k) { return draw(i, j, k, 0xA24BAED4963EE407ULL); }

std::string inBase(double v, int base, int digits) {
  int64_t w;
  if (!whole(v, w) || (base != 2 && base != 8 && base != 16)) return "?";
  if (digits < 1) digits = 1;
  if (digits > 64) digits = 64;
  int per = base == 2 ? 1 : base == 8 ? 3 : 4; // bits a digit holds
  uint64_t u = (uint64_t)w;
  if (w < 0) { // two's complement in the digits asked for; with too few to hold it, there is no such pattern
    int bits = digits * per;
    if (bits < 64 && w < -(int64_t)(1ULL << (bits - 1))) return "?";
    if (bits < 64) u &= (1ULL << bits) - 1;
  }
  std::string s;
  for (; u; u /= (uint64_t)base) s.insert(s.begin(), "0123456789abcdef"[u % (uint64_t)base]);
  if ((int)s.size() < digits) s.insert(0, (size_t)digits - s.size(), '0');
  return s;
}

bool fitLine(const std::vector<double> &x, const std::vector<double> &y, Line &out) {
  const size_t n = std::min(x.size(), y.size());
  double mx = 0, my = 0;
  for (size_t i = 0; i < n; i++) { mx += x[i]; my += y[i]; }
  mx /= (double)n;
  my /= (double)n;
  // about the means, never from the raw sums: far from zero (years, heights in millimetres) those lose the line
  double sxx = 0, sxy = 0, syy = 0;
  for (size_t i = 0; i < n; i++) {
    sxx += (x[i] - mx) * (x[i] - mx);
    sxy += (x[i] - mx) * (y[i] - my);
    syy += (y[i] - my) * (y[i] - my);
  }
  if (!(sxx > 1e-24 * (double)n * (1 + mx * mx))) return false; // one x for all: one point, none, or a number that is none
  out.slope = sxy / sxx;
  out.intercept = my - out.slope * mx;
  out.corr = syy > 0 ? sxy / std::sqrt(sxx * syy) : NaN;
  return std::isfinite(out.slope) && std::isfinite(out.intercept);
}

namespace {

// n equations in n unknowns, each row with its right side last: the unknowns, by elimination with the largest
// pivot first. False when the rows do not pin one answer down (a pivot that is nothing beside the row it leads)
bool solved(std::vector<double> m, size_t n, std::vector<double> &x) {
  auto at = [&](size_t r, size_t c) -> double & { return m[r * (n + 1) + c]; };
  double scale = 0;
  for (size_t r = 0; r < n; r++) for (size_t c = 0; c < n; c++) scale = std::fmax(scale, std::fabs(at(r, c)));
  if (!(scale > 0) || !std::isfinite(scale)) return false;
  for (size_t k = 0; k < n; k++) {
    size_t best = k;
    for (size_t r = k + 1; r < n; r++) if (std::fabs(at(r, k)) > std::fabs(at(best, k))) best = r;
    if (!(std::fabs(at(best, k)) > 1e-12 * scale)) return false;
    for (size_t c = 0; c <= n; c++) std::swap(at(k, c), at(best, c));
    for (size_t r = k + 1; r < n; r++) {
      double f = at(r, k) / at(k, k);
      for (size_t c = k; c <= n; c++) at(r, c) -= f * at(k, c);
    }
  }
  x.assign(n, 0);
  for (size_t k = n; k-- > 0;) {
    double s = at(k, n);
    for (size_t c = k + 1; c < n; c++) s -= at(k, c) * x[c];
    x[k] = s / at(k, k);
  }
  return true;
}

// A direction with one sign: to the right, or straight up. An eigenvector is a line through the origin; drawn as an
// arrow it needs one of its two ends, the same one every time
void oneEnd(double &x, double &y) {
  double len = std::hypot(x, y);
  x /= len;
  y /= len;
  if (x < -1e-12 || (std::fabs(x) <= 1e-12 && y < 0)) { x = -x; y = -y; }
  if (std::fabs(x) <= 1e-12) x = 0;
  if (std::fabs(y) <= 1e-12) y = 0;
}

// The eigenvalues of (a b; c d), larger first, and a unit eigenvector of each. False when they are not real (a turn
// keeps no direction). A matrix that only scales keeps every direction: the two axes are given.
bool eigen2(double a, double b, double c, double d, double value[2], double vx[2], double vy[2]) {
  // from half the diagonal's difference, never trace² - 4 det: for a repeated eigenvalue that is 0 only on paper
  double half = (a - d) / 2, cross = b * c, disc = half * half + cross;
  if (disc < 0 && disc > -1e-12 * (half * half + std::fabs(cross))) disc = 0;
  if (!(disc >= 0)) return false;
  for (int k = 0; k < 2; k++) {
    value[k] = (a + d) / 2 + (k == 0 ? 1 : -1) * std::sqrt(disc);
    // (A - value) v = 0: each row is at right angles to v. The longer row says it better
    double x1 = b, y1 = value[k] - a, x2 = value[k] - d, y2 = c;
    bool first = std::hypot(x1, y1) >= std::hypot(x2, y2);
    vx[k] = first ? x1 : x2;
    vy[k] = first ? y1 : y2;
    if (!(std::hypot(vx[k], vy[k]) > 1e-12 * (std::fabs(a) + std::fabs(b) + std::fabs(c) + std::fabs(d)))) { vx[k] = k == 0; vy[k] = k == 1; }
    oneEnd(vx[k], vy[k]);
  }
  return true;
}

} // namespace

unsigned wholeArgs(const std::string &n) {
  static const std::map<std::string, unsigned> args = {
    {"gcd", 3}, {"lcm", 3}, {"fact", 1}, {"choose", 3}, {"isprime", 1}, {"band", 3}, {"bor", 3}, {"bxor", 3},
    {"shl", 3}, {"shr", 3}, {"bit", 3}, {"ones", 1}, {"unsigned", 3}, {"signed", 3}, {"bnot", 3},
    {"bin", 3}, {"oct", 3}, {"hex", 3}, {"binompmf", 3}, {"binomcdf", 3}, {"poissonpmf", 1}, {"poissoncdf", 1},
    {"geompmf", 1}, {"rand", 7}, {"randn", 7}, {"randint", 31}, {"coin", 14}};
  auto it = args.find(n);
  return it == args.end() ? 0 : it->second;
}

bool fn(const std::string &n, const std::vector<double> &a, double &out) {
  const size_t c = a.size();
  int64_t p, q;
  // ---- whole numbers
  if (n == "mod" && c == 2) { // the remainder has the divisor's sign and is nearer zero than it (a hair below 0 is 0, not the divisor)
    out = a[1] == 0 ? NaN : a[0] - a[1] * std::floor(a[0] / a[1]);
    if (std::fabs(out) >= std::fabs(a[1])) out = 0;
    return true;
  }
  if (n == "div" && c == 2) { out = a[1] == 0 ? NaN : std::floor(a[0] / a[1]); return true; }
  if (n == "gcd" && c == 2) { out = whole(a[0], p) && whole(a[1], q) ? (double)gcd(p, q) : NaN; return true; }
  if (n == "lcm" && c == 2) {
    out = NaN;
    if (whole(a[0], p) && whole(a[1], q)) out = p == 0 || q == 0 ? 0 : std::fabs((double)p / (double)gcd(p, q) * (double)q);
    return true;
  }
  if (n == "fact" && c == 1) { out = factorial(a[0]); return true; }
  if (n == "choose" && c == 2) { out = choose(a[0], a[1]); return true; }
  if (n == "isprime" && c == 1) { out = whole(a[0], p) && std::fabs(a[0]) <= 1e12 ? (double)prime(p) : NaN; return true; }
  // ---- truth: 1 or 0 (a comparison gives these; anything but 0 counts as true, and what is not a number as false)
  auto truth = [](double v) { return v != 0 && !std::isnan(v); };
  if (n == "not" && c == 1) { out = !truth(a[0]); return true; }
  if ((n == "and" || n == "or") && c >= 2) {
    bool all = true, any = false;
    for (double v : a) { all = all && truth(v); any = any || truth(v); }
    out = n == "and" ? all : any;
    return true;
  }
  // ---- bits
  if ((n == "band" || n == "bor" || n == "bxor") && c == 2) {
    out = NaN;
    if (whole(a[0], p) && whole(a[1], q)) out = (double)(n == "band" ? p & q : n == "bor" ? p | q : p ^ q);
    return true;
  }
  if (n == "shl" && c == 2) {
    out = whole(a[0], p) && whole(a[1], q) && q >= 0 && q < 53 ? std::ldexp((double)p, (int)q) : NaN;
    if (std::fabs(out) > kWhole) out = NaN;
    return true;
  }
  if (n == "shr" && c == 2) { out = whole(a[0], p) && whole(a[1], q) && q >= 0 && q < 64 ? std::floor(std::ldexp((double)p, -(int)q)) : NaN; return true; }
  if (n == "bit" && c == 2) { out = whole(a[0], p) && whole(a[1], q) && q >= 0 && q < 63 ? (double)(((uint64_t)p >> q) & 1) : NaN; return true; }
  if (n == "ones" && c == 1) { out = whole(a[0], p) && p >= 0 ? (double)std::popcount((uint64_t)p) : NaN; return true; }
  if ((n == "unsigned" || n == "signed" || n == "bnot") && c == 2) {
    uint64_t u;
    int bits;
    out = NaN;
    if (pattern(a[0], a[1], u, bits)) {
      if (n == "bnot") u = ~u & ((1ULL << bits) - 1);
      out = n == "signed" && (u >> (bits - 1)) ? (double)u - std::ldexp(1.0, bits) : (double)u;
    }
    return true;
  }
  // ---- chance
  if (n == "binompmf" && c == 3) { out = binomPmf(a[0], a[1], a[2]); return true; }
  if (n == "binomcdf" && c == 3) { // fmin would take the trials for a count that is no number
    out = std::isnan(a[0]) ? NaN : upTo(std::fmin(a[0], a[1]), [&](double k) { return binomPmf(k, a[1], a[2]); });
    return true;
  }
  if (n == "poissonpmf" && c == 2) { out = poissonPmf(a[0], a[1]); return true; }
  if (n == "poissoncdf" && c == 2) { out = upTo(a[0], [&](double k) { return poissonPmf(k, a[1]); }); return true; }
  if (n == "geompmf" && c == 2) { // the first success comes on trial k (1, 2, …)
    out = whole(a[0], p) && a[1] >= 0 && a[1] <= 1 ? (p < 1 ? 0 : std::pow(1 - a[1], (double)(p - 1)) * a[1]) : NaN;
    return true;
  }
  if ((n == "normalpdf" || n == "normalcdf") && (c == 1 || c == 3)) {
    double mean = c == 3 ? a[1] : 0, sd = c == 3 ? a[2] : 1;
    if (!(sd > 0)) { out = NaN; return true; }
    double z = (a[0] - mean) / sd;
    out = n == "normalpdf" ? std::exp(-z * z / 2) / (sd * std::sqrt(2 * M_PI)) : 0.5 * std::erfc(-z / std::sqrt(2.0));
    return true;
  }
  if ((n == "exppdf" || n == "expcdf") && c == 2) {
    if (!(a[1] > 0)) { out = NaN; return true; }
    out = a[0] < 0 ? 0 : n == "exppdf" ? a[1] * std::exp(-a[1] * a[0]) : -std::expm1(-a[1] * a[0]);
    return true;
  }
  if (n == "erf" && c == 1) { out = std::erf(a[0]); return true; }
  if (n == "gamma" && c == 1) { out = std::tgamma(a[0]); return true; }
  // ---- draws: the last numbers say which draw: one, or with it a stream, or with both one more (draw, above)
  const auto at = [&](size_t i) { return i < c ? a[i] : 0.0; }; // a number left out is 0
  if (n == "rand" && c >= 1 && c <= 3) { out = uniform(a[0], at(1), at(2)); return true; }
  if (n == "randint" && c >= 3 && c <= 5) { // a whole number from a to b, both possible
    double u = uniform(a[2], at(3), at(4));
    out = whole(a[0], p) && whole(a[1], q) && q >= p ? (double)p + std::floor(u * (double)(q - p + 1)) : NaN;
    return true;
  }
  if (n == "coin" && c >= 2 && c <= 4) { // 1 with chance p: the same draw for every p, so it turns over once as p grows
    double u = uniform(a[1], at(2), at(3));
    out = std::isnan(u) || std::isnan(a[0]) ? NaN : (double)(u < a[0]);
    return true;
  }
  if (n == "randn" && c >= 1 && c <= 3) { // a standard normal draw (Box and Muller)
    double u = draw(a[0], at(1), at(2), 0x3C6EF372FE94F82BULL), v = draw(a[0], at(1), at(2), 0x1F83D9ABFB41BD6BULL);
    out = std::sqrt(-2 * std::log(1 - u)) * std::cos(2 * M_PI * v);
    return true;
  }
  // ---- small linear algebra: numbers in, a number out
  if (n == "det" && c == 4) { out = a[0] * a[3] - a[1] * a[2]; return true; } // rows (a b), (c d)
  if (n == "det" && c == 9) {
    out = a[0] * (a[4] * a[8] - a[5] * a[7]) - a[1] * (a[3] * a[8] - a[5] * a[6]) + a[2] * (a[3] * a[7] - a[4] * a[6]);
    return true;
  }
  if ((n == "eig1" || n == "eig2") && c == 4) { // the larger and the smaller eigenvalue of (a b; c d); not a number when they are not real
    // from half the diagonal's difference, never trace² - 4 det: for a repeated eigenvalue that is 0 only on paper
    double half = (a[0] - a[3]) / 2, cross = a[1] * a[2], disc = half * half + cross;
    if (disc < 0 && disc > -1e-12 * (half * half + std::fabs(cross))) disc = 0;
    out = disc < 0 ? NaN : (a[0] + a[3]) / 2 + (n == "eig1" ? 1 : -1) * std::sqrt(disc);
    return true;
  }
  if (n == "dot" && (c == 4 || c == 6)) {
    out = 0;
    for (size_t i = 0; i < c / 2; i++) out += a[i] * a[i + c / 2];
    return true;
  }
  if (n == "norm" && (c == 2 || c == 3)) { out = c == 2 ? std::hypot(a[0], a[1]) : std::hypot(a[0], a[1], a[2]); return true; }
  // the unit eigenvector of the larger (eig1x, eig1y) and of the smaller (eig2x, eig2y) eigenvalue of (a b; c d)
  if ((n == "eig1x" || n == "eig1y" || n == "eig2x" || n == "eig2y") && c == 4) {
    double value[2], vx[2], vy[2];
    const int k = n[3] == '1' ? 0 : 1;
    out = eigen2(a[0], a[1], a[2], a[3], value, vx, vy) ? (n[4] == 'x' ? vx[k] : vy[k]) : NaN;
    return true;
  }
  // What a matrix makes of the unit circle is an ellipse: sv1 and sv2 are its half-axes, the longer first (the
  // singular values), and (sv1x, sv1y), (sv2x, sv2y) the unit directions they lie along. Those are the eigenvalues'
  // roots and the eigenvectors of the matrix times its own transpose, which is symmetric: always real
  if (n.size() >= 3 && n.compare(0, 2, "sv") == 0 && (n[2] == '1' || n[2] == '2') && (n.size() == 3 || (n.size() == 4 && (n[3] == 'x' || n[3] == 'y'))) && c == 4) {
    double value[2], vx[2], vy[2];
    out = NaN;
    if (eigen2(a[0] * a[0] + a[1] * a[1], a[0] * a[2] + a[1] * a[3], a[0] * a[2] + a[1] * a[3], a[2] * a[2] + a[3] * a[3], value, vx, vy)) {
      const int k = n[2] == '1' ? 0 : 1;
      out = n.size() == 3 ? std::sqrt(std::fmax(value[k], 0.0)) : n[3] == 'x' ? vx[k] : vy[k];
    }
    return true;
  }
  // a system solved: solvex(a, b, e,  c, d, f) is the x of ax + by = e, cx + dy = f (solvey its y); with twelve
  // numbers, three equations in x, y and z. Not a number when the rows do not pin one answer down
  if ((n == "solvex" || n == "solvey" || n == "solvez") && (c == 6 || c == 12) && !(n == "solvez" && c == 6)) {
    std::vector<double> x;
    out = solved(a, c == 6 ? 2 : 3, x) ? x[(size_t)(n[5] - 'x')] : NaN;
    return true;
  }
  return false;
}

} // namespace mk::calc
