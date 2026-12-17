#import <AVFoundation/AVFoundation.h>
#import <Cocoa/Cocoa.h>
#import <WebKit/WebKit.h>
#import <objc/runtime.h>
#include <fcntl.h>
#include <signal.h>
#include <spawn.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include <cmath>
#include <string>
#include <vector>
#include "shell.h"

extern char **environ;

static NSWindow *gWin;
static WKWebView *gWeb;
static NSView *gStage;
static double gOx, gOy;
static int gMoved;
static pid_t gServer = -1;
// A trial (TUTOR_APP_UNDER, `tutor trial`): the stage lies under the page and shows through it where the page's
// canvas element is, so the page can draw over the lesson (a card, a panel, a label). gOver: where it has.
static bool gUnder;
static std::vector<NSRect> gOver;

@interface TutorShell : NSObject <WKScriptMessageHandler, WKUIDelegate, WKNavigationDelegate, AVAudioRecorderDelegate>
@end
static TutorShell *gShell;

// ---- the microphone. A web view is not given one, so the window records for the page: one spoken question, 16 kHz
// mono (what speech-to-text wants), at most two minutes, handed to the page as it ends and kept nowhere. The page
// asks with {do: start | stop | cancel | dictate} and hears back through window.tutorMic({state: …}).
static AVAudioRecorder *gRec;
static bool gRecDropped;
static NSURL *micFile() { return [NSURL fileURLWithPath:[NSTemporaryDirectory() stringByAppendingPathComponent:@"tutor-question.wav"]]; }
static void micTell(NSString *state, NSString *more = @"") {
  [gWeb evaluateJavaScript:[NSString stringWithFormat:@"window.tutorMic && window.tutorMic({state: '%@'%@})", state, more] completionHandler:nil];
}
static void micRecord() {
  NSDictionary *as = @{AVFormatIDKey: @(kAudioFormatLinearPCM), AVSampleRateKey: @16000, AVNumberOfChannelsKey: @1,
                       AVLinearPCMBitDepthKey: @16, AVLinearPCMIsFloatKey: @NO, AVLinearPCMIsBigEndianKey: @NO};
  NSError *err = nil;
  gRec = [[AVAudioRecorder alloc] initWithURL:micFile() settings:as error:&err];
  gRec.delegate = gShell;
  gRecDropped = false;
  if (!gRec || ![gRec recordForDuration:120]) { gRec = nil; micTell(@"unavailable"); return; }
  micTell(@"listening");
}
static void micStart() {
  if (gRec) return;
  // macOS ends an app that reaches for the microphone without saying why in its Info.plist: an app installed
  // before this was built is told to install again instead. (Run from a terminal, the terminal answers for it.)
  NSBundle *b = NSBundle.mainBundle;
  if ([b.bundlePath hasSuffix:@".app"] && ![b objectForInfoDictionaryKey:@"NSMicrophoneUsageDescription"]) { micTell(@"unavailable", @", why: 'install'"); return; }
  switch ([AVCaptureDevice authorizationStatusForMediaType:AVMediaTypeAudio]) {
    case AVAuthorizationStatusAuthorized: micRecord(); break;
    case AVAuthorizationStatusNotDetermined: // macOS asks the learner, once
      [AVCaptureDevice requestAccessForMediaType:AVMediaTypeAudio completionHandler:^(BOOL granted) {
        dispatch_async(dispatch_get_main_queue(), ^{ if (granted) micRecord(); else micTell(@"denied"); });
      }];
      break;
    default: micTell(@"denied");
  }
}
static void micStop(bool drop) {
  if (!gRec) { if (drop) micTell(@"idle"); return; }
  gRecDropped = drop;
  [gRec stop]; // the delegate hands the recording over
}

static std::string gPump;

// With the page above the stage, the page would take every click. Over the stage it lets them through to it,
// except where it has put something of its own.
@interface TutorWeb : WKWebView
@end
@implementation TutorWeb
- (NSView *)hitTest:(NSPoint)p {
  if (gUnder && gStage && !gStage.hidden && NSPointInRect(p, gStage.frame)) {
    for (const NSRect &r : gOver) if (NSPointInRect(p, r)) return [super hitTest:p];
    return [gStage hitTest:p] ?: gStage;
  }
  return [super hitTest:p];
}
@end

@implementation TutorShell
- (void)audioRecorderDidFinishRecording:(AVAudioRecorder *)rec successfully:(BOOL)ok {
  dispatch_async(dispatch_get_main_queue(), ^{ // (the page is spoken to from the main thread only)
    NSData *wav = ok && !gRecDropped ? [NSData dataWithContentsOfURL:micFile()] : nil;
    [NSFileManager.defaultManager removeItemAtURL:micFile() error:nil];
    gRec = nil;
    if (gRecDropped) micTell(@"idle");
    else micTell(@"done", [NSString stringWithFormat:@", wav: '%@'", wav.length > 16000 ? [wav base64EncodedStringWithOptions:0] : @""]); // under half a second: nothing was said
  });
}
// the page says where its canvas element is ({x, y, w, h} in CSS pixels from the top-left; show: false = not on this page)
- (void)userContentController:(WKUserContentController *)c didReceiveScriptMessage:(WKScriptMessage *)m {
  if ([m.name isEqualToString:@"ping"]) { // the pump test: answer at once, or take its result
    if ([m.body isKindOfClass:[NSDictionary class]])
      gPump = [[NSString stringWithFormat:@"%.1f %.1f", [m.body[@"median"] doubleValue], [m.body[@"worst"] doubleValue]] UTF8String];
    else [gWeb evaluateJavaScript:@"window.__pong && window.__pong()" completionHandler:nil];
    return;
  }
  if (![m.body isKindOfClass:[NSDictionary class]]) return;
  NSDictionary *r = m.body;
  if ([m.name isEqualToString:@"mic"]) {
    NSString *what = [r[@"do"] isKindOfClass:[NSString class]] ? r[@"do"] : @"";
    if ([what isEqualToString:@"start"]) micStart();
    else if ([what isEqualToString:@"stop"]) micStop(false);
    else if ([what isEqualToString:@"cancel"]) micStop(true);
    else if ([what isEqualToString:@"dictate"]) { // with no key to hear with: the Mac's own dictation, into the page's box
      [gWin makeFirstResponder:gWeb];
      [NSApp sendAction:NSSelectorFromString(@"startDictation:") to:nil from:gShell];
    }
    return;
  }
  BOOL show = r[@"show"] ? [r[@"show"] boolValue] : YES;
  double w = [r[@"w"] doubleValue], h = [r[@"h"] doubleValue];
  if (!show || w < 8 || h < 8) { gStage.hidden = YES; return; }
  NSView *root = gWin.contentView;
  NSRect f = NSMakeRect([r[@"x"] doubleValue], root.bounds.size.height - [r[@"y"] doubleValue] - h, w, h);
  gStage.frame = NSIntegralRect(f);
  gStage.hidden = NO;
  if (gUnder) { // what the page has drawn over the stage, and the ground the window shows where the page draws nothing
    gOver.clear();
    for (NSDictionary *o in (NSArray *)(r[@"over"] ?: @[]))
      gOver.push_back(NSMakeRect([o[@"x"] doubleValue], root.bounds.size.height - [o[@"y"] doubleValue] - [o[@"h"] doubleValue],
                                 [o[@"w"] doubleValue], [o[@"h"] doubleValue]));
    NSArray *g = r[@"ground"];
    if (g.count == 3) gWin.backgroundColor = [NSColor colorWithSRGBRed:[g[0] doubleValue] / 255 green:[g[1] doubleValue] / 255 blue:[g[2] doubleValue] / 255 alpha:1];
  }
  // the window toolkit sizes its framebuffer when the window resizes: this is how it learns the view did
  id d = gWin.delegate;
  if ([d respondsToSelector:@selector(windowDidResize:)])
    [d windowDidResize:[NSNotification notificationWithName:NSWindowDidResizeNotification object:gWin]];
  gOx = gStage.frame.origin.x;
  gOy = gStage.frame.origin.y;
  gMoved = 1;
}

// <input type=file>: the system's open panel
- (void)webView:(WKWebView *)v runOpenPanelWithParameters:(WKOpenPanelParameters *)p initiatedByFrame:(WKFrameInfo *)f
    completionHandler:(void (^)(NSArray<NSURL *> *))done {
  NSOpenPanel *o = [NSOpenPanel openPanel];
  o.allowsMultipleSelection = p.allowsMultipleSelection;
  o.canChooseDirectories = NO;
  [o beginSheetModalForWindow:gWin completionHandler:^(NSModalResponse r) { done(r == NSModalResponseOK ? o.URLs : nil); }];
}
- (void)webView:(WKWebView *)v runJavaScriptAlertPanelWithMessage:(NSString *)msg initiatedByFrame:(WKFrameInfo *)f
    completionHandler:(void (^)(void))done {
  NSAlert *a = [NSAlert new];
  a.messageText = msg;
  [a beginSheetModalForWindow:gWin completionHandler:^(NSModalResponse r) { done(); }];
}
- (void)webView:(WKWebView *)v runJavaScriptConfirmPanelWithMessage:(NSString *)msg initiatedByFrame:(WKFrameInfo *)f
    completionHandler:(void (^)(BOOL))done {
  NSAlert *a = [NSAlert new];
  a.messageText = msg;
  [a addButtonWithTitle:@"OK"];
  [a addButtonWithTitle:@"Cancel"];
  [a beginSheetModalForWindow:gWin completionHandler:^(NSModalResponse r) { done(r == NSAlertFirstButtonReturn); }];
}
// a link out of the app opens in the browser; the app itself only ever shows its own server
- (void)webView:(WKWebView *)v decidePolicyForNavigationAction:(WKNavigationAction *)a decisionHandler:(void (^)(WKNavigationActionPolicy))decide {
  NSString *host = a.request.URL.host;
  BOOL own = !host || [host isEqualToString:@"127.0.0.1"] || [host isEqualToString:@"localhost"];
  if (!own && a.navigationType == WKNavigationTypeLinkActivated) {
    [[NSWorkspace sharedWorkspace] openURL:a.request.URL];
    decide(WKNavigationActionPolicyCancel);
    return;
  }
  decide(WKNavigationActionPolicyAllow);
}
// another page is on its way (a reload): the stage steps aside until that page places it
- (void)webView:(WKWebView *)v didStartProvisionalNavigation:(WKNavigation *)n { gStage.hidden = YES; }
- (void)reload:(id)sender { [gWeb reload]; }
@end

// Copy, paste and undo reach a web view only through menu items, and the window toolkit's own menu has none.
static void addEditMenu() {
  NSMenu *bar = NSApp.mainMenu;
  if (!bar || [bar itemWithTitle:@"Edit"]) return;
  NSMenu *edit = [[NSMenu alloc] initWithTitle:@"Edit"];
  [edit addItemWithTitle:@"Undo" action:@selector(undo:) keyEquivalent:@"z"];
  [edit addItemWithTitle:@"Redo" action:@selector(redo:) keyEquivalent:@"Z"];
  [edit addItem:[NSMenuItem separatorItem]];
  [edit addItemWithTitle:@"Cut" action:@selector(cut:) keyEquivalent:@"x"];
  [edit addItemWithTitle:@"Copy" action:@selector(copy:) keyEquivalent:@"c"];
  [edit addItemWithTitle:@"Paste" action:@selector(paste:) keyEquivalent:@"v"];
  [edit addItemWithTitle:@"Select All" action:@selector(selectAll:) keyEquivalent:@"a"];
  NSMenuItem *item = [[NSMenuItem alloc] initWithTitle:@"Edit" action:nil keyEquivalent:@""];
  item.submenu = edit;
  [bar addItem:item];
  NSMenu *view = [[NSMenu alloc] initWithTitle:@"View"];
  [[view addItemWithTitle:@"Reload" action:@selector(reload:) keyEquivalent:@"r"] setTarget:gShell];
  NSMenuItem *vi = [[NSMenuItem alloc] initWithTitle:@"View" action:nil keyEquivalent:@""];
  vi.submenu = view;
  [bar addItem:vi];
}

static double gPinch;
void shellGestures(void *nsWindow) {
  NSWindow *w = (__bridge NSWindow *)nsWindow;
  [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskMagnify handler:^NSEvent *(NSEvent *e) {
    if (e.window == w) gPinch += e.magnification;
    return e;
  }];
}
double shellPinch(void) {
  double p = gPinch;
  gPinch = 0;
  return p;
}
int shellZoomKey(void) { return (NSEvent.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagControl)) != 0; }

// ---- a window on a screen with less room than it needs (shell.h says why). What a screen says its room is, is
// one method of NSScreen; while a window is being opened, it answers through this one.
static NSSize gRoom;
static NSRect (*gRealRoom)(id, SEL);
static NSRect roomWhileOpening(id screen, SEL cmd) {
  NSRect r = gRealRoom(screen, cmd);
  if (r.size.width < gRoom.width) r.size.width = gRoom.width;
  if (r.size.height < gRoom.height) { // its top edge stays where it is: a screen is measured from its bottom
    r.origin.y -= gRoom.height - r.size.height;
    r.size.height = gRoom.height;
  }
  return r;
}
void shellRoomAtLeast(int w, int h) {
  if (gRealRoom) return;
  gRoom = NSMakeSize(w, h);
  gRealRoom = (NSRect (*)(id, SEL))method_setImplementation(class_getInstanceMethod(NSScreen.class, @selector(visibleFrame)), (IMP)roomWhileOpening);
}
void shellRoomAsItIs(void) {
  if (!gRealRoom) return;
  method_setImplementation(class_getInstanceMethod(NSScreen.class, @selector(visibleFrame)), (IMP)gRealRoom);
  gRealRoom = nullptr;
}
void shellScreenRoom(int *x, int *y, int *w, int *h) {
  *x = *y = *w = *h = 0;
  NSScreen *screen = NSScreen.screens.firstObject;
  if (!screen) return;
  const NSRect all = screen.frame, room = screen.visibleFrame;
  *x = (int)(room.origin.x - all.origin.x);
  *y = (int)(NSMaxY(all) - NSMaxY(room));
  *w = (int)room.size.width;
  *h = (int)room.size.height;
}

int shellOwnWindow(void) { return 0; }      // the stage's window is the app's window: the page is put into it
int shellAlreadyOpen(int) { return 0; }     // macOS brings an app that is opened twice forward by itself

// ---- a press that is nowhere. A window manager brings a window forward by posting its app a press and a release
// that no hand made, and rift leaves their place sixteen 0xff bytes, which is no number. GLFW ends the program
// when it is told the pointer is at such a place. That is an assertion, which raylib's own release build keeps
// and Homebrew's does not: so Dan quit whenever rift brought it forward (2026-12-17), and nothing built here ever
// did; there the stage only lost the pointer's place. A press with no place tells the stage nothing: it stays the
// window's own, which becomes key by it. TUTOR_APP_NOWHERE=SECONDS sends the window such a press, for a test.
static bool hasPlace(NSEvent *e) {
  NSPoint at = e.locationInWindow;
  return std::isfinite(at.x) && std::isfinite(at.y);
}
static void pressNowhere(void) {
  for (NSEventType type : {NSEventTypeLeftMouseDown, NSEventTypeLeftMouseUp})
    [NSApp postEvent:[NSEvent mouseEventWithType:type location:NSMakePoint(NAN, NAN) modifierFlags:0
                                       timestamp:NSProcessInfo.processInfo.systemUptime windowNumber:gWin.windowNumber
                                         context:nil eventNumber:0 clickCount:1 pressure:type == NSEventTypeLeftMouseDown]
             atStart:NO];
}

void shellAttach(void *nsWindow) {
  gWin = (__bridge NSWindow *)nsWindow;
  gShell = [TutorShell new];
  gStage = gWin.contentView;
  // the interface runs to the top edge, under a clear title bar that keeps the window's three buttons
  gWin.styleMask |= NSWindowStyleMaskFullSizeContentView;
  gWin.titlebarAppearsTransparent = YES;
  gWin.titleVisibility = NSWindowTitleHidden;
  gWin.minSize = NSMakeSize(720, 480);

  NSView *root = [[NSView alloc] initWithFrame:gStage.frame];
  WKWebViewConfiguration *cfg = [WKWebViewConfiguration new];
  [cfg.userContentController addScriptMessageHandler:gShell name:@"canvas"];
  [cfg.userContentController addScriptMessageHandler:gShell name:@"ping"];
  [cfg.userContentController addScriptMessageHandler:gShell name:@"mic"];
  gUnder = getenv("TUTOR_APP_UNDER") != nullptr;
  // the page can tell it is inside the app (and so has a canvas to place), and whether the stage is under it
  [cfg.userContentController addUserScript:[[WKUserScript alloc] initWithSource:gUnder ? @"window.tutorApp = true; window.tutorUnder = true;" : @"window.tutorApp = true;"
                                                                   injectionTime:WKUserScriptInjectionTimeAtDocumentStart
                                                                forMainFrameOnly:YES]];
  gWeb = [[TutorWeb alloc] initWithFrame:root.bounds configuration:cfg];
  gWeb.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
  gWeb.UIDelegate = gShell;
  gWeb.navigationDelegate = gShell;
  [gWeb setValue:@NO forKey:@"drawsBackground"]; // no white flash before the page paints
  gStage.autoresizingMask = NSViewNotSizable;
  gStage.hidden = YES;
  gWin.contentView = root;
  gWin.backgroundColor = [NSColor colorWithSRGBRed:0.07 green:0.08 blue:0.11 alpha:1];
  if (gUnder) { [root addSubview:gStage]; [root addSubview:gWeb]; } // the trial: the page above, clear where the stage is
  else { [root addSubview:gWeb]; [root addSubview:gStage]; }        // the stage above the page
  addEditMenu();
  [gWin makeFirstResponder:gWeb];
  // The keyboard is the page's, and a window tells only the view that has the keyboard that the pointer moved.
  // The stage would never learn where the pointer is: nothing is hovered, and a press, which says no place of
  // its own, is read where the pointer last was. So the stage is told of every move in the window, and of a
  // press's place before the press arrives (the click that brings the window forward had no move before it).
  [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskMouseMoved | NSEventMaskLeftMouseDown
                                        handler:^NSEvent *(NSEvent *e) {
    if (e.window == gWin && hasPlace(e) && (e.type != NSEventTypeMouseMoved || gWin.firstResponder != gStage)) [gStage mouseMoved:e];
    return e;
  }];
  if (const char *after = getenv("TUTOR_APP_NOWHERE")) // a test: the window manager's press, that long after the window is up
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(atof(after) * NSEC_PER_SEC)), dispatch_get_main_queue(), ^{
      pressNowhere();
    });
}

void shellNotice(const char *title, const char *detail) {
  auto esc = [](const char *t) {
    NSString *s = [NSString stringWithUTF8String:t] ?: @"";
    for (NSArray *r in @[@[@"&", @"&amp;"], @[@"<", @"&lt;"], @[@">", @"&gt;"]]) s = [s stringByReplacingOccurrencesOfString:r[0] withString:r[1]];
    return s;
  };
  gStage.hidden = YES;
  [gWeb loadHTMLString:[NSString stringWithFormat:
      @"<body style='margin:0;height:100vh;display:flex;flex-direction:column;align-items:center;justify-content:center;"
       "background:#12141a;color:#b4b8c4;font:14px -apple-system'><div style='font-size:16px;color:#e8e9ee'>%@</div>"
       "<pre style='max-width:80vw;white-space:pre-wrap;color:#7d8394;font-size:12px;margin-top:14px'>%@</pre></body>",
      esc(title), esc(detail)] baseURL:nil];
}

void shellLoad(const char *url) {
  [gWeb loadRequest:[NSURLRequest requestWithURL:[NSURL URLWithString:[NSString stringWithUTF8String:url]]]];
}

int shellCanvas(double *ox, double *oy) {
  *ox = gOx;
  *oy = gOy;
  int m = gMoved;
  gMoved = 0;
  return m;
}

static std::string gEval;
void shellEval(const char *js) {
  gEval.clear();
  [gWeb evaluateJavaScript:[NSString stringWithUTF8String:js] completionHandler:^(id value, NSError *err) {
    gEval = err ? std::string("error: ") + err.localizedDescription.UTF8String : value ? [[value description] UTF8String] : "(nothing)";
  }];
}
const char *shellEvalResult(void) { return gEval.c_str(); }

const char *shellKeyboard(void) { return gWin && gStage && gWin.firstResponder == gStage ? "stage" : "page"; }
void shellStageClicked(void) { if (gWin && gStage) [gWin makeFirstResponder:gStage]; }

void shellPointerAt(void *nsWindow, double x, double y) {
  NSWindow *w = (__bridge NSWindow *)nsWindow;
  NSView *v = gStage ?: w.contentView;
  NSPoint at = [v convertPoint:NSMakePoint(x, v.bounds.size.height - y) toView:nil];
  [NSApp postEvent:[NSEvent mouseEventWithType:NSEventTypeMouseMoved location:at modifierFlags:0
                                     timestamp:NSProcessInfo.processInfo.systemUptime windowNumber:w.windowNumber
                                       context:nil eventNumber:0 clickCount:0 pressure:0]
           atStart:NO];
}

void shellWait(double seconds) {
  if (gWeb && gWin.firstResponder == gStage) [gWin makeFirstResponder:gWeb]; // the keyboard is the page's
  NSDate *until = [NSDate dateWithTimeIntervalSinceNow:seconds];
  for (;;) {
    @autoreleasepool {
      NSEvent *e = [NSApp nextEventMatchingMask:NSEventMaskAny untilDate:until inMode:NSDefaultRunLoopMode dequeue:YES];
      if (!e) return; // the time is up
      [NSApp sendEvent:e];
    }
  }
}

void shellPumpTest(void) {
  gPump.clear();
  [gWeb evaluateJavaScript:@"(async () => { const ts = [];"
    "for (let i = 0; i < 20; i++) { const t = performance.now();"
    "  await new Promise((r) => { window.__pong = r; window.webkit.messageHandlers.ping.postMessage(0); });"
    "  ts.push(performance.now() - t); await new Promise((r) => setTimeout(r, 37)); }" // 37 ms: out of step with the frames
    "ts.sort((a, b) => a - b); window.webkit.messageHandlers.ping.postMessage({ median: ts[10], worst: ts[19] }); })()"
          completionHandler:nil];
}
const char *shellPumpResult(void) { return gPump.c_str(); }

static int gSnapDone;
void shellSnapshot(const char *pngPath) {
  NSString *path = [NSString stringWithUTF8String:pngPath];
  gSnapDone = 0;
  [gWeb takeSnapshotWithConfiguration:nil completionHandler:^(NSImage *img, NSError *err) {
    if (img) {
      NSBitmapImageRep *rep = [[NSBitmapImageRep alloc] initWithData:[img TIFFRepresentation]];
      [[rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}] writeToFile:path atomically:YES];
    }
    gSnapDone = 1;
  }];
}
int shellSnapshotDone(void) { return gSnapDone; }
void shellPlace(char *out, int size) {
  NSRect f = gStage.frame, r = gWin.contentView.bounds;
  snprintf(out, (size_t)size, "%.0f %.0f %.0f %.0f %.0f %.0f%s", f.origin.x, r.size.height - f.origin.y - f.size.height,
           f.size.width, f.size.height, r.size.width, r.size.height, gStage.hidden ? " hidden" : "");
}

// ---------------------------------------------------------------- the chat server, as a child
static std::string gServerError;
const char *shellServerError(void) { return gServerError.c_str(); }

int shellStartServer(int port, const char *logPath, int mute, const char *script) {
  gServerError.clear();
  int toStage[2], fromStage[2], stageErr[2];
  if (pipe(toStage) || pipe(fromStage) || pipe(stageErr)) { gServerError = std::string("no pipes: ") + strerror(errno); return -1; }
  // out of the low numbers first, so no dup2 below can land on a descriptor that is still to be copied
  auto high = [](int &fd) { int h = fcntl(fd, F_DUPFD_CLOEXEC, 20); close(fd); fd = h; };
  for (int *fd : {&toStage[0], &toStage[1], &fromStage[0], &fromStage[1], &stageErr[0], &stageErr[1]}) high(*fd);
  // the log is added to, so what happened before a restart can still be read; started afresh once it is large
  struct stat st;
  bool large = stat(logPath, &st) == 0 && st.st_size > 512 * 1024;
  int log = open(logPath, O_WRONLY | O_CREAT | O_APPEND | (large ? O_TRUNC : 0), 0644);
  int null = open("/dev/null", O_RDONLY);
  if (log < 0 || null < 0) {
    gServerError = std::string("cannot write ") + logPath + ": " + strerror(errno);
    for (int fd : {toStage[0], toStage[1], fromStage[0], fromStage[1], stageErr[0], stageErr[1], log, null}) if (fd >= 0) close(fd);
    return -1;
  }
  high(log);
  high(null);
  time_t now = time(nullptr);
  char when[32];
  strftime(when, sizeof when, "%Y-%m-%d %H:%M:%S", localtime(&now));
  dprintf(log, "---- %s  the app starts its server\n", when);
  posix_spawn_file_actions_t fa;
  posix_spawn_file_actions_init(&fa);
  posix_spawn_file_actions_adddup2(&fa, null, 0);
  posix_spawn_file_actions_adddup2(&fa, log, 1);
  posix_spawn_file_actions_adddup2(&fa, log, 2);
  posix_spawn_file_actions_adddup2(&fa, toStage[1], 3);   // it writes lines for the stage here
  posix_spawn_file_actions_adddup2(&fa, fromStage[0], 4); // and reads the stage's events here
  posix_spawn_file_actions_adddup2(&fa, stageErr[0], 5);  // and what the stage reports (lints, voice failures)
  for (int fd = 0; fd <= 5; fd++) posix_spawn_file_actions_addinherit_np(&fa, fd);
  posix_spawnattr_t at;
  posix_spawnattr_init(&at);
  posix_spawnattr_setflags(&at, POSIX_SPAWN_CLOEXEC_DEFAULT); // nothing else of ours leaks into it
  std::string p = std::to_string(port);
  const char *argv[] = {"node", script, "--app", "--no-open", "--port", p.c_str(), mute ? "--mute" : nullptr, nullptr};
  pid_t pid = -1;
  int rc = posix_spawnp(&pid, "node", &fa, &at, (char *const *)argv, environ);
  posix_spawn_file_actions_destroy(&fa);
  posix_spawnattr_destroy(&at);
  if (rc != 0) { // most often: node is not on the PATH this app was given
    gServerError = std::string("node could not be started: ") + strerror(rc) + "\nPATH=" + (getenv("PATH") ?: "");
    dprintf(log, "%s\n", gServerError.c_str());
  }
  close(log);
  close(null);
  close(toStage[1]);
  close(fromStage[0]);
  close(stageErr[0]);
  if (rc != 0) {
    close(toStage[0]); close(fromStage[1]); close(stageErr[1]);
    return -1;
  }
  // the stage's side: its ordinary stdin, stdout and stderr, so the live protocol needs no other change
  dup2(toStage[0], STDIN_FILENO);
  dup2(fromStage[1], STDOUT_FILENO);
  dup2(stageErr[1], STDERR_FILENO);
  close(toStage[0]); close(fromStage[1]); close(stageErr[1]);
  gServer = pid;
  return pid;
}

int shellServerAlive(void) {
  if (gServer <= 0) return 0;
  int st;
  if (waitpid(gServer, &st, WNOHANG) == gServer) { gServer = -1; return 0; }
  return 1;
}

void shellStopServer(void) {
  if (gServer <= 0) return;
  kill(gServer, SIGTERM);
  for (int i = 0; i < 30; i++) { // it stops Claude and saves the chat on the way out
    int st;
    if (waitpid(gServer, &st, WNOHANG) == gServer) { gServer = -1; return; }
    usleep(100 * 1000);
  }
  kill(gServer, SIGKILL);
  gServer = -1;
}
