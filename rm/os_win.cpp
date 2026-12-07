// rm/os.hpp for Windows. windows.h stays in this file (and the others that are Windows' alone): it and raylib
// give the same names to different things.
//
// Names are UTF-8 throughout. The program's manifest (app/dan.manifest) asks Windows for UTF-8 as its code page
// (Windows 10 1903 and later), so the C library's narrow calls take a folder with Hebrew in its name as the
// Mac's do; the calls made here are the wide ones, converted by hand, and need nothing of the manifest.
#include "os.hpp"
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <shlobj.h>
#include <cstdlib>
#include <fcntl.h>
#include <io.h>

namespace rm::os {

static std::wstring wide(const std::string &s) {
  if (s.empty()) return L"";
  int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
  std::wstring w(n, L'\0');
  MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), w.data(), n);
  return w;
}
static std::string narrow(const wchar_t *w, int len = -1) {
  if (!w || !*w) return "";
  int n = WideCharToMultiByte(CP_UTF8, 0, w, len, nullptr, 0, nullptr, nullptr);
  std::string s(n, '\0');
  WideCharToMultiByte(CP_UTF8, 0, w, len, s.data(), n, nullptr, nullptr);
  if (len < 0 && !s.empty()) s.pop_back(); // the count took the terminating zero in
  return s;
}
static std::string slashed(std::string p) {
  for (char &c : p) if (c == '\\') c = '/';
  return p;
}

void init() {
  _set_fmode(_O_BINARY);
  // A program with no console (the app as it is opened from the Start menu) has no standard streams at all, and
  // a write to one fails. Each is given nowhere to go: a printf is then harmless, and the app's window can make
  // them its talk with the server (app/shell_win.cpp), as on the Mac.
  if (_fileno(stdin) < 0) (void)std::freopen("NUL", "rb", stdin);
  if (_fileno(stdout) < 0) (void)std::freopen("NUL", "wb", stdout);
  if (_fileno(stderr) < 0 && std::freopen("NUL", "wb", stderr)) setvbuf(stderr, nullptr, _IONBF, 0); // (as stderr always is)
  for (FILE *f : {stdin, stdout, stderr})
    if (_fileno(f) >= 0) _setmode(_fileno(f), _O_BINARY);
  // a fault in a run nobody watches (a cover, a check) ends the run instead of waiting behind a panel
  SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
}

std::string exePath() {
  wchar_t buf[32768];
  DWORD n = GetModuleFileNameW(nullptr, buf, (DWORD)(sizeof buf / sizeof *buf));
  if (n == 0 || n >= sizeof buf / sizeof *buf) return "";
  const std::string given = narrow(buf), whole = real(given);
  return whole.empty() ? slashed(given) : whole;
}

std::string real(const std::string &p) {
  HANDLE h = CreateFileW(wide(p).c_str(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                         FILE_FLAG_BACKUP_SEMANTICS, nullptr); // BACKUP_SEMANTICS: a folder opens too
  if (h == INVALID_HANDLE_VALUE) return "";
  wchar_t buf[32768];
  DWORD n = GetFinalPathNameByHandleW(h, buf, (DWORD)(sizeof buf / sizeof *buf), FILE_NAME_NORMALIZED | VOLUME_NAME_DOS);
  CloseHandle(h);
  if (n == 0 || n >= sizeof buf / sizeof *buf) return "";
  std::string out = narrow(buf);
  if (out.rfind("\\\\?\\UNC\\", 0) == 0) out = "\\\\" + out.substr(8); // \\?\UNC\server\share -> \\server\share
  else if (out.rfind("\\\\?\\", 0) == 0) out = out.substr(4);          // \\?\C:\… -> C:\…
  return slashed(out);
}

void setEnv(const char *name, const std::string &value) {
  _wputenv_s(wide(name).c_str(), wide(value).c_str()); // the C library's copy and the process's own, both
}

// Windows' C library has no line buffering (it reads _IOLBF as "whole buffers"): each write goes out as it is made
void byLine(FILE *f) { setvbuf(f, nullptr, _IONBF, 0); }

// One argument as CreateProcess's command line wants it (the rules of CommandLineToArgvW: backslashes count
// only before a quote)
static std::wstring quoted(const std::wstring &a) {
  if (!a.empty() && a.find_first_of(L" \t\n\v\"") == std::wstring::npos) return a;
  std::wstring q = L"\"";
  for (size_t i = 0;; i++) {
    size_t slashes = 0;
    while (i < a.size() && a[i] == L'\\') { i++; slashes++; }
    if (i == a.size()) { q.append(slashes * 2, L'\\'); break; }
    if (a[i] == L'"') q.append(slashes * 2 + 1, L'\\');
    else q.append(slashes, L'\\');
    q.push_back(a[i]);
  }
  return q + L"\"";
}

bool helper(const std::vector<std::string> &argv, FILE *&to, FILE *&from) {
  if (argv.empty()) return false;
  SECURITY_ATTRIBUTES inherit = {sizeof inherit, nullptr, TRUE};
  HANDLE inRead = nullptr, inWrite = nullptr, outRead = nullptr, outWrite = nullptr;
  if (!CreatePipe(&inRead, &inWrite, &inherit, 0)) return false;
  if (!CreatePipe(&outRead, &outWrite, &inherit, 0)) { CloseHandle(inRead); CloseHandle(inWrite); return false; }
  SetHandleInformation(inWrite, HANDLE_FLAG_INHERIT, 0); // our ends stay ours
  SetHandleInformation(outRead, HANDLE_FLAG_INHERIT, 0);
  HANDLE errors = GetStdHandle(STD_ERROR_HANDLE);

  // the helper inherits exactly these handles, whatever else of ours is inheritable at this moment
  HANDLE given[3] = {inRead, outWrite, errors};
  const DWORD count = errors && errors != INVALID_HANDLE_VALUE && SetHandleInformation(errors, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT) ? 3 : 2;
  SIZE_T size = 0;
  InitializeProcThreadAttributeList(nullptr, 1, 0, &size);
  std::vector<char> room(size);
  auto *list = (LPPROC_THREAD_ATTRIBUTE_LIST)room.data();
  STARTUPINFOEXW si = {};
  si.StartupInfo.cb = sizeof si;
  si.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
  si.StartupInfo.hStdInput = inRead;
  si.StartupInfo.hStdOutput = outWrite;
  si.StartupInfo.hStdError = count == 3 ? errors : nullptr;
  bool ok = InitializeProcThreadAttributeList(list, 1, 0, &size) &&
            UpdateProcThreadAttribute(list, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, given, count * sizeof(HANDLE), nullptr, nullptr);
  si.lpAttributeList = list;

  std::wstring line;
  for (const std::string &a : argv) line += (line.empty() ? L"" : L" ") + quoted(wide(a));
  PROCESS_INFORMATION pi = {};
  ok = ok && CreateProcessW(nullptr, line.data(), nullptr, nullptr, TRUE, EXTENDED_STARTUPINFO_PRESENT | CREATE_NO_WINDOW,
                            nullptr, nullptr, &si.StartupInfo, &pi);
  DeleteProcThreadAttributeList(list);
  CloseHandle(inRead);
  CloseHandle(outWrite);
  if (!ok) { CloseHandle(inWrite); CloseHandle(outRead); return false; }
  CloseHandle(pi.hThread);
  CloseHandle(pi.hProcess);
  to = _fdopen(_open_osfhandle((intptr_t)inWrite, _O_BINARY), "wb");
  from = _fdopen(_open_osfhandle((intptr_t)outRead, _O_BINARY | _O_RDONLY), "rb");
  return to && from;
}

FILE *feed(const char *command) {
  FILE *f = _wpopen(wide(command).c_str(), L"wb");
  if (f) SetHandleInformation((HANDLE)_get_osfhandle(_fileno(f)), HANDLE_FLAG_INHERIT, 0);
  return f;
}
int feedDone(FILE *f) { return _pclose(f); }

std::string carried(const std::string &exe) {
  const size_t at = exe.rfind('/');
  return at == std::string::npos ? "" : exe.substr(0, at) + "/home";
}

static std::string known(REFKNOWNFOLDERID id) {
  PWSTR p = nullptr;
  std::string out = SUCCEEDED(SHGetKnownFolderPath(id, 0, nullptr, &p)) ? slashed(narrow(p)) : "";
  CoTaskMemFree(p);
  return out;
}

std::string userData() {
  const std::string local = known(FOLDERID_LocalAppData); // C:/Users/<name>/AppData/Local
  return local.empty() ? "" : local + "/Dan";
}

std::string installedPath(const std::string &carriedBin) {
  const char *was = std::getenv("PATH");
  const std::string profile = known(FOLDERID_Profile);
  std::string bin = carriedBin, claude = profile + "/.local/bin"; // where Claude Code's installer puts claude.exe
  for (std::string *p : {&bin, &claude}) for (char &c : *p) if (c == '/') c = '\\'; // PATH is read by programs that want '\'
  return bin + ";" + claude + ";" + (was ? was : "");
}

static std::string fontsDir() {
  const std::string dir = known(FOLDERID_Fonts);
  return dir.empty() ? "C:/Windows/Fonts" : dir;
}
// Arial first: the Mac's first file is Arial Unicode, which keeps Arial's Latin widths, so a line of Latin
// measures the same on both. Segoe UI and Segoe UI Symbol have what Arial lacks (arrows, set signs, small letters).
const std::vector<std::string> &fonts() {
  static const std::vector<std::string> files = {fontsDir() + "/arial.ttf", fontsDir() + "/segoeui.ttf", fontsDir() + "/seguisym.ttf"};
  return files;
}
// Lucida Console is as wide a letter as the Mac's Andale Mono to within half a percent; Consolas is narrower
const std::vector<std::string> &monoFonts() {
  // Consolas first: brought to the stage's capital it is as wide as the Mac's Andale Mono, to the pixel
  static const std::vector<std::string> files = {fontsDir() + "/consola.ttf", fontsDir() + "/lucon.ttf", fontsDir() + "/cour.ttf"};
  return files;
}

Capital capital(bool mono) { return mono ? kStageMonoCapital : kStageCapital; }

} // namespace rm::os
