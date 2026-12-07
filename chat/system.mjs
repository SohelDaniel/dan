// What the server asks of the system it runs on, in one place (the engine's is rm/os.hpp): where a user's things
// go, how a page or a folder is opened, who holds a port, whether python blocks can run. The Mac's answers are
// what they always were; Windows' are beside them.
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { execFileSync, spawn } from 'node:child_process';

export const WINDOWS = process.platform === 'win32';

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
export function open(target) { spawn(WINDOWS ? 'explorer.exe' : 'open', [target], { stdio: 'ignore' }).on('error', () => {}); }
export function reveal(file) { spawn(WINDOWS ? 'explorer.exe' : 'open', WINDOWS ? ['/select,' + file] : ['-R', file], { stdio: 'ignore' }).on('error', () => {}); }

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
