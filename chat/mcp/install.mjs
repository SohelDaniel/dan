// Registers the tutor's MCP server where Claude runs on this Mac, so its tools need no network: with Claude Code
// at user scope (every session; Claude Code loads tool definitions when they are searched for, so an idle session
// pays almost nothing), with the Claude desktop app (claude_desktop_config.json; the app reads it at launch), and
// in chat/mcp/mcp.json for `claude --mcp-config <that file>`. `tutor mcp install [-y]`.
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import readline from 'node:readline/promises';
import { spawnSync } from 'node:child_process';
import { fileURLToPath } from 'node:url';

const HERE = path.dirname(fileURLToPath(import.meta.url));
const SERVER = path.join(HERE, 'server.mjs');
const DESKTOP = path.join(os.homedir(), 'Library', 'Application Support', 'Claude', 'claude_desktop_config.json');
const yes = process.argv.includes('-y');
// Homebrew's node sits under a versioned Cellar folder that is gone after the next `brew upgrade node`; the
// bin symlink beside it stays. Registering the symlink keeps the tools working across upgrades.
const stableNode = () => {
  const m = process.execPath.match(/^(.*)\/Cellar\/node(?:@\d+)?\/[^/]+\/bin\/node$/);
  const link = m && path.join(m[1], 'bin', 'node');
  return link && fs.existsSync(link) ? link : process.execPath;
};
const entry = { command: stableNode(), args: [SERVER] };

if (!fs.existsSync(path.join(HERE, 'node_modules'))) {
  console.log('installing the MCP SDK (once)...');
  spawnSync('npm', ['install', '--silent'], { cwd: HERE, stdio: 'inherit' });
}

// Claude Code: a user-scope entry (the tools are there in every session, over stdio), and the same entry in a
// file for sessions started with --strict-mcp-config. Removed first so a moved repo or node is picked up.
const MCP_JSON = path.join(HERE, 'mcp.json');
fs.writeFileSync(MCP_JSON, JSON.stringify({ mcpServers: { tutor: entry } }, null, 2) + '\n');
spawnSync('claude', ['mcp', 'remove', '--scope', 'user', 'tutor'], { encoding: 'utf8' });
const added = spawnSync('claude', ['mcp', 'add', '--scope', 'user', 'tutor', '--', entry.command, ...entry.args], { encoding: 'utf8' });
console.log(added.status === 0 ? 'Claude Code: the tutor\'s tools are in every session now (claude mcp get tutor)'
  : `Claude Code: could not register (is \`claude\` on the PATH?); meanwhile: claude --mcp-config ${MCP_JSON}`);

// Claude desktop app: merge into its config, keeping everything else
if (fs.existsSync(path.dirname(DESKTOP))) {
  let cfg = {};
  try { cfg = JSON.parse(fs.readFileSync(DESKTOP, 'utf8')); } catch {}
  const same = JSON.stringify(cfg.mcpServers?.tutor) === JSON.stringify(entry);
  if (same) console.log('Claude desktop app: already set');
  else {
    let ok = yes;
    if (!ok) {
      const rl = readline.createInterface({ input: process.stdin, output: process.stdout });
      ok = /^y/i.test(await rl.question(`Claude desktop app: add the tutor to ${DESKTOP}? [y/N] `));
      rl.close();
    }
    if (ok) {
      cfg.mcpServers = { ...(cfg.mcpServers || {}), tutor: entry };
      fs.copyFileSync(DESKTOP, DESKTOP + '.bak');
      fs.writeFileSync(DESKTOP, JSON.stringify(cfg, null, 2) + '\n');
      console.log('Claude desktop app: added (quit and reopen the app; the tools show under the tools icon). Backup: ' + DESKTOP + '.bak');
    } else console.log('Claude desktop app: skipped');
  }
} else console.log('Claude desktop app: not installed (no config folder)');
console.log('claude.ai in the browser cannot reach this machine by itself: that path is `tutor mcp web on` (Tailscale Funnel).');
