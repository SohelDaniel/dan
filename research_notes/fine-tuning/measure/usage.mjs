// Token usage of the tutor's own chats, read from the records Claude Code keeps of each `claude -p` conversation
// (under the home folder, for as long as Claude Code keeps them): numbers and model names only, nothing a chat said.
// Run:  node research_notes/fine-tuning/measure/usage.mjs
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
const P = path.join(os.homedir(), '.claude', 'projects');
const med = (a) => (a.length ? [...a].sort((x, y) => x - y)[Math.floor(a.length / 2)] : null);
const dirs = fs.readdirSync(P).filter((d) => /tutor-chat-sessions-\d{8}-\d{6}$/.test(d)).sort();
const rows = []; let handoff = 0, files = 0;
for (const d of dirs) {
  for (const f of fs.readdirSync(path.join(P, d)).filter((x) => x.endsWith('.jsonl'))) {
    files++;
    const raw = fs.readFileSync(path.join(P, d, f), 'utf8');
    if (raw.includes('Handoff: a map of the visual tutor')) handoff++;
    const byId = new Map(); let turn = 0; let lastUser = false;
    for (const line of raw.split('\n').filter(Boolean)) {
      let l; try { l = JSON.parse(line); } catch { continue; }
      if (l.type === 'user' && !l.isMeta) lastUser = true;
      if (l.type !== 'assistant' || !l.message?.usage) continue;
      const id = l.message.id;
      if (!byId.has(id)) { if (lastUser) { turn++; lastUser = false; } byId.set(id, { turn }); }
      const u = l.message.usage, r = byId.get(id);
      Object.assign(r, { chat: d.slice(-15), model: l.message.model, in: u.input_tokens || 0, cw: u.cache_creation_input_tokens || 0, cr: u.cache_read_input_tokens || 0,
        out: Math.max(r.out || 0, u.output_tokens || 0), h1: u.cache_creation?.ephemeral_1h_input_tokens || 0, m5: u.cache_creation?.ephemeral_5m_input_tokens || 0 });
    }
    rows.push(...byId.values());
  }
}
console.log({ chatFolders: dirs.length, transcripts: files, transcriptsHoldingTheHandoffText: handoff, answers: rows.length, from: dirs[0]?.slice(-15), to: dirs.at(-1)?.slice(-15) });
const models = {}; for (const r of rows) models[r.model] = (models[r.model] || 0) + 1; console.log('by model', models);
const first = rows.filter((r) => r.turn === 1), later = rows.filter((r) => r.turn > 1);
const show = (name, a) => console.log(name, { n: a.length, promptTokens: med(a.map((r) => r.in + r.cw + r.cr)), freshInput: med(a.map((r) => r.in)), cacheWrite: med(a.map((r) => r.cw)), cacheRead: med(a.map((r) => r.cr)),
  output: med(a.map((r) => r.out)), outputMin: Math.min(...a.map((r) => r.out)), outputMax: Math.max(...a.map((r) => r.out)), firstTurnsWithAnyCacheRead: a.filter((r) => r.cr > 0).length, wrote1h: a.filter((r) => r.h1 > 0).length, wrote5m: a.filter((r) => r.m5 > 0).length });
show('first answer of a chat', first); show('later answers', later);
for (const m of Object.keys(models)) show('model ' + m, rows.filter((r) => r.model === m));
console.log('first answers, prompt tokens each:', first.map((r) => r.in + r.cw + r.cr).join(' '));
console.log('first answers, cache read each:', first.map((r) => r.cr).join(' '));
