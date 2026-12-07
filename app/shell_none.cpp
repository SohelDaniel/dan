// app/shell.h where the app's window is not built yet: the stage and the interface are then two windows (the
// stage's own, and the page in a browser), and `tutor --app` says so. The Mac's window is app/shell.mm.
#include "shell.h"
#include <cstdio>
#include <cstdlib>
#include <chrono>
#include <thread>

void shellRoomAtLeast(int, int) {}
void shellRoomAsItIs(void) {}
void shellScreenRoom(int *x, int *y, int *w, int *h) { *x = *y = *w = *h = 0; }
void shellAttach(void *) {
  std::fprintf(stderr, "tutor: the app's one window is not built for this system yet. Start the server instead: node chat/server.mjs\n");
  std::exit(1);
}
void shellLoad(const char *) {}
void shellNotice(const char *, const char *) {}
int shellCanvas(double *, double *) { return 0; }
void shellSnapshot(const char *) {}
int shellSnapshotDone(void) { return 1; }
void shellPlace(char *out, int size) { if (size > 0) out[0] = 0; }
void shellEval(const char *) {}
const char *shellEvalResult(void) { return ""; }
void shellGestures(void *) {}
double shellPinch(void) { return 0; }
int shellZoomKey(void) { return 0; }
const char *shellKeyboard(void) { return "stage"; }
void shellStageClicked(void) {}
void shellPointerAt(void *, double, double) {}
void shellWait(double seconds) { std::this_thread::sleep_for(std::chrono::duration<double>(seconds)); }
void shellPumpTest(void) {}
const char *shellPumpResult(void) { return ""; }
int shellStartServer(int, const char *, int, const char *) { return -1; }
const char *shellServerError(void) { return "The app's one window is not built for this system yet."; }
int shellServerAlive(void) { return 0; }
void shellStopServer(void) {}
