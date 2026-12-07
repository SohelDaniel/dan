// rm/os.hpp for the Mac and Linux.
#include "os.hpp"
#include <climits>
#include <cstdlib>
#include <fcntl.h>
#include <spawn.h>
#include <unistd.h>
#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif

extern char **environ;

namespace rm::os {

void init() {}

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

std::string real(const std::string &p) {
  char out[PATH_MAX];
  return realpath(p.c_str(), out) ? std::string(out) : std::string();
}

void setEnv(const char *name, const std::string &value) { setenv(name, value.c_str(), 1); }

void byLine(FILE *f) { setvbuf(f, nullptr, _IOLBF, 0); }

bool helper(const std::vector<std::string> &argv, FILE *&to, FILE *&from) {
  int in[2], out[2];
  if (argv.empty() || pipe(in) != 0 || pipe(out) != 0) return false;
  posix_spawn_file_actions_t fa;
  posix_spawn_file_actions_init(&fa);
  posix_spawn_file_actions_adddup2(&fa, in[0], 0);
  posix_spawn_file_actions_adddup2(&fa, out[1], 1);
  posix_spawn_file_actions_addclose(&fa, in[1]);
  posix_spawn_file_actions_addclose(&fa, out[0]);
  std::vector<char *> args;
  for (const std::string &a : argv) args.push_back(const_cast<char *>(a.c_str()));
  args.push_back(nullptr);
  pid_t pid;
  int rc = posix_spawnp(&pid, args[0], &fa, nullptr, args.data(), environ);
  posix_spawn_file_actions_destroy(&fa);
  close(in[0]);
  close(out[1]);
  if (rc != 0) { close(in[1]); close(out[0]); return false; }
  to = fdopen(in[1], "w");
  from = fdopen(out[0], "r");
  return true;
}

FILE *feed(const char *command) {
  FILE *f = popen(command, "w");
  if (f) fcntl(fileno(f), F_SETFD, FD_CLOEXEC);
  return f;
}
int feedDone(FILE *f) { return pclose(f); }

std::string carried(const std::string &exe) {
  const size_t at = exe.rfind("/Contents/MacOS/");
  return at == std::string::npos ? "" : exe.substr(0, at) + "/Contents/Resources/home";
}

std::string userData() {
  const char *home = std::getenv("HOME");
  return std::string(home ? home : "") + "/Library/Application Support/Dan";
}

std::string installedPath(const std::string &carriedBin) {
  const char *home = std::getenv("HOME"), *was = std::getenv("PATH");
  return carriedBin + ":" + (home ? home : "") + "/.local/bin:/opt/homebrew/bin:/usr/local/bin:" +
         (was && *was ? was : "/usr/bin:/bin:/usr/sbin:/sbin");
}

const std::vector<std::string> &fonts() {
  static const std::vector<std::string> files = {
      "/System/Library/Fonts/Supplemental/Arial Unicode.ttf", "/System/Library/Fonts/Supplemental/Arial.ttf",
      "/System/Library/Fonts/Geneva.ttf", // Geneva: the one plain file with ⱼ
      "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"};
  return files;
}
const std::vector<std::string> &monoFonts() {
  static const std::vector<std::string> files = {"/System/Library/Fonts/Supplemental/Andale Mono.ttf",
                                                 "/System/Library/Fonts/Supplemental/Courier New.ttf",
                                                 "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf"};
  return files;
}

Capital capital(bool) { return {}; } // the first file is the measure: the stage was drawn with it

} // namespace rm::os
