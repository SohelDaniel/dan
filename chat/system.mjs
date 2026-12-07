// What the server asks of the system it runs on, in one place (the engine's is rm/os.hpp): where a user's things
// go, how a page or a folder is opened, who holds a port, whether python blocks can run. The Mac's answers are
// what they always were; Windows' are beside them.
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import * as child from 'node:child_process';

// Every program the tutor starts is started through these (tests/update.mjs holds that no other module reaches
// node:child_process). On Windows a server with no console at all (one started detached) has a console window
// opened for each program it starts, unless told not to: measured, a Windows Terminal window a program. The
// app's own server is given a console that has no window, which what it starts shares, so there the word
// changes nothing; on a Mac it means nothing.
const unseen = (options) => ({ windowsHide: true, ...options });
export const spawn = (program, args, options) => child.spawn(program, args, unseen(options));
export const spawnSync = (program, args, options) => child.spawnSync(program, args, unseen(options));
export const execFile = (program, args, options, done) => child.execFile(program, args, unseen(options), done);
export const execFileSync = (program, args, options) => child.execFileSync(program, args, unseen(options));
// The one program whose window is to be seen: the stage beside a browser. (Started unseen, its window would
// stay hidden: Windows hands a program the word it was started with, and the window's first showing follows it.)
export const spawnSeen = child.spawn;

export const WINDOWS = process.platform === 'win32';
// what the learner is told their computer and its command window are called
export const COMPUTER = WINDOWS ? 'PC' : 'Mac';
export const TERMINAL = WINDOWS ? 'PowerShell' : 'Terminal';

// The page (chat/index.html) is written in the Mac's words. Where it runs on Windows, the sentences that name
// what is the Mac's are said in Windows' words as the page is served: one page, and the Mac's is as it is
// written. Each of the Mac's sentences here stands in the page (tests/update.mjs holds the two together).
export const PAGE_WORDS = [
  ['As the Mac is', 'As Windows is'],
  ['Two lines in Terminal, once.', 'Two lines in PowerShell, once.'],
  ['Open Terminal (press ⌘ Space, type Terminal, press Return). Paste this line and press Return.',
    'Open PowerShell (press the Windows key, type PowerShell, press Enter). Paste this line and press Enter.'],
  ['Claude Code is on this Mac.', 'Claude Code is on this PC.'],
  ['Paste this line in Terminal too.', 'Paste this line in PowerShell too.'],
  ['(in your Movies folder)', '(in your Videos folder)'],
  ["Show the course's files in Finder", "Show the course's files in File Explorer"],
  ['show in Finder', 'show in File Explorer'],
  ['A key is saved on this Mac.', 'A key is saved on this PC.'],
  ['paste this line in Terminal.', 'paste this line in PowerShell.'],
  ['Pasting this line in Terminal installs', 'Pasting this line in PowerShell installs'],
  ['Select and ⌘C', 'Select and Ctrl+C'],
  ['brew install ffmpeg', 'winget install ffmpeg'],
];
export const pageFor = (html, windows = WINDOWS) => (windows ? PAGE_WORDS.reduce((page, [mac, win]) => page.replaceAll(mac, win), html) : html);

// where applications keep a user's things, and where that user's videos go
export const appSupport = () => WINDOWS ? (process.env.LOCALAPPDATA || path.join(os.homedir(), 'AppData', 'Local'))
  : path.join(os.homedir(), 'Library', 'Application Support');
export const videosHome = () => path.join(os.homedir(), WINDOWS ? 'Videos' : 'Movies');

// a program on the PATH: its file, or ''. On Windows a program's file ends in .exe (or .cmd, a script)
export function whereIs(name) {
  const names = WINDOWS ? [name + '.exe', name + '.cmd', name] : [name];
  for (const dir of (process.env.PATH || '').split(path.delimiter).filter(Boolean))
    for (const n of names) {
      const f = path.join(dir, n);
      try { fs.accessSync(f, fs.constants.X_OK); return f; } catch {}
    }
  return '';
}

// a page in the browser or a folder in the file manager; `reveal` shows a file selected in its folder
export function open(target) { spawnSeen(WINDOWS ? 'explorer.exe' : 'open', [target], { stdio: 'ignore' }).on('error', () => {}); }
export function reveal(file) { spawnSeen(WINDOWS ? 'explorer.exe' : 'open', WINDOWS ? ['/select,' + file] : ['-R', file], { stdio: 'ignore' }).on('error', () => {}); }

// the processes listening on a port of this machine: [{ pid, command }]
export function portHolders(port) {
  if (!WINDOWS)
    return execFileSync('lsof', ['-ti', `tcp:${port}`, '-sTCP:LISTEN']).toString().split('\n').filter(Boolean)
      .map((pid) => ({ pid: +pid, command: execFileSync('ps', ['-o', 'command=', '-p', pid]).toString().trim() }));
  const ps = `Get-NetTCPConnection -State Listen -LocalPort ${+port} -ErrorAction SilentlyContinue | Select-Object -Expand OwningProcess -Unique | ` +
    `ForEach-Object { "$_\`t" + (Get-CimInstance Win32_Process -Filter "ProcessId=$_").CommandLine }`;
  return execFileSync('powershell.exe', ['-NoProfile', '-Command', ps], { encoding: 'utf8', timeout: 8000 }).split(/\r?\n/).filter(Boolean)
    .map((line) => ({ pid: +line.split('\t')[0], command: (line.split('\t')[1] || '').replaceAll('\\', '/') }));
}

// Python blocks run inside macOS's sandbox (sandbox-exec). Windows has nothing like it, so there a block is
// answered with an error the tutor is told of, and nothing is run.
export const SANDBOX = '/usr/bin/sandbox-exec';
export const pythonBlocks = () => !WINDOWS && fs.existsSync(SANDBOX);
