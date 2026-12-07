// The stand-in for Claude Code (tests/fake-claude.mjs), put where the tutor will find it.
//
// On a Mac it lies first on the PATH under the name `claude`, as a real Claude Code would. Windows runs no script
// by a bare name, so there the tutor is told the program (TUTOR_CLAUDE, chat/claude.mjs). Either way the answer is
// what to add to the environment of whoever is to find it; chat/claude.mjs reads the environment as it loads, so
// a test that imports it does this first.
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const SCRIPT = path.join(path.dirname(fileURLToPath(import.meta.url)), 'fake-claude.mjs');

export function claudeStandIn(dir) {
  if (process.platform === 'win32') return { TUTOR_CLAUDE: `${process.execPath}\n${SCRIPT}` };
  fs.mkdirSync(dir, { recursive: true });
  fs.copyFileSync(SCRIPT, path.join(dir, 'claude'));
  fs.chmodSync(path.join(dir, 'claude'), 0o755);
  return { PATH: dir + path.delimiter + process.env.PATH };
}
