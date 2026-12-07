// A stand-in for Dan.exe in the Windows installer's test (tests/install.ps1). Like the real one it is a Windows
// program with no console. Asked --version it says what says.txt beside it holds (a release that does not start
// says "nothing"); with --stay it opens a window, shown but off every screen, and stays until that is closed, as
// an open Dan does; with --stay hard it does not listen, and has to be ended; with --stay child it has started a
// program of its own from its folder (bin\node.exe --after PID, this same program), which goes on for two
// seconds after it, as the Node an open Dan started does.
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int hard;
static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
  if (m == WM_CLOSE && hard) return 0;
  if (m == WM_DESTROY) PostQuitMessage(0);
  return DefWindowProcA(w, m, wp, lp);
}

int main(int argc, char **argv) {
  if (argc > 1 && !strcmp(argv[1], "--version")) {
    char file[MAX_PATH + 16], says[64] = "nothing";
    GetModuleFileNameA(NULL, file, MAX_PATH);
    strcpy(strrchr(file, '\\'), "\\says.txt");
    FILE *f = fopen(file, "r");
    if (f) {
      if (fgets(says, sizeof says, f)) says[strcspn(says, "\r\n")] = 0;
      fclose(f);
    }
    puts(says);
    return 0;
  }
  if (argc > 2 && !strcmp(argv[1], "--after")) { // what an open Dan started: it ends a little after that Dan
    HANDLE dan = OpenProcess(SYNCHRONIZE, FALSE, (DWORD)atoi(argv[2]));
    if (dan) WaitForSingleObject(dan, INFINITE);
    Sleep(2000);
    return 0;
  }
  if (argc > 1 && !strcmp(argv[1], "--stay")) {
    hard = argc > 2 && !strcmp(argv[2], "hard");
    if (argc > 2 && !strcmp(argv[2], "child")) {
      char line[MAX_PATH + 64], dir[MAX_PATH];
      STARTUPINFOA si = {sizeof si};
      PROCESS_INFORMATION pi;
      GetModuleFileNameA(NULL, dir, MAX_PATH);
      *strrchr(dir, '\\') = 0;
      snprintf(line, sizeof line, "\"%s\\bin\\node.exe\" --after %lu", dir, (unsigned long)GetCurrentProcessId());
      if (CreateProcessA(NULL, line, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) { CloseHandle(pi.hThread); CloseHandle(pi.hProcess); }
    }
    WNDCLASSA wc = {0};
    wc.lpfnWndProc = proc;
    wc.hInstance = GetModuleHandleA(NULL);
    wc.lpszClassName = "DanStandIn";
    RegisterClassA(&wc);
    CreateWindowExA(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, "DanStandIn", "Dan", WS_POPUP | WS_VISIBLE, -32000, -32000, 1, 1, NULL, NULL, wc.hInstance, NULL);
    MSG m;
    while (GetMessageA(&m, NULL, 0, 0) > 0) DispatchMessageA(&m);
  }
  return 0;
}
