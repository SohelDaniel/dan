// A second part asked of a first answer's own conversation, with long thinking, as the app asks for the part it
// makes ahead: "Continue." with the stage as it stands. For the question: does a lesson that STARTS with a
// quick-thinking part end up as good as one that starts with a long-thinking part?
//   node tools/eval/twostage.mjs --from DIR/variant --out DIR2/name --only a,b,c [--jobs 2]
// DIR2/name/<id>/ gets scene.txt (both parts), part2.txt, check.txt, meta.json.
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { spawn, spawnSync } from 'node:child_process';
import { claudeResult } from './claude-result.mjs';
import { ROOT, TUTOR, ENV } from './lesson.mjs';
import { buildSystem } from '../../chat/system-prompt.mjs';
import { expandReply } from '../../chat/compute.mjs';
const argv = process.argv.slice(2);
const flag = (n, d) => { const i = argv.indexOf(n); return i >= 0 ? argv[i + 1] : d; };
const FROM = path.resolve(flag('--from')), OUT = path.resolve(flag('--out')), only = flag('--only', '').split(',').filter(Boolean), jobs = Number(flag('--jobs', 2));
const SYSTEM = buildSystem();
const sessionOf = (dir) => { // the conversation the first answer was written in: the one that begins with a stage
  const proj = path.join(os.homedir(), '.claude', 'projects', fs.realpathSync(dir).replace(/[^A-Za-z0-9]/g, '-'));
  for (const f of fs.readdirSync(proj).filter((f) => f.endsWith('.jsonl'))) {
    const text = fs.readFileSync(path.join(proj, f), 'utf8');
    const first = text.split('\n').filter(Boolean).map((l) => { try { return JSON.parse(l); } catch { return null; } }).find((j) => j?.type === 'user');
    const said = first?.message?.content;
    const t = typeof said === 'string' ? said : (said || []).map((c) => c.text || '').join('');
    if (t.includes('<stage>') && t.includes('Learner:') && text.includes('```scene')) return f.replace('.jsonl', '');
  }
  return null;
};
function second(id) {
  return new Promise((resolve) => {
    const from = path.join(FROM, id), dir = path.join(OUT, id);
    fs.mkdirSync(dir, { recursive: true });
    const sid = sessionOf(from), part1 = fs.readFileSync(path.join(from, 'scene.txt'), 'utf8');
    if (!sid) { console.log(`${id}: no conversation found`); return resolve(); }
    const back = spawnSync(TUTOR, [path.join(from, 'played.txt'), '--readback'], { cwd: ROOT, encoding: 'utf8' }).stdout.split('\n').filter((l) => !l.startsWith('#')).join('\n').trim();
    const t0 = Date.now();
    const c = spawn('claude', ['-p', `<stage>\n${back}\n</stage>\n\nLearner: Continue.`, '--output-format', 'json', '--tools', '', '--strict-mcp-config',
      '--model', 'opus', '--effort', 'high', '--append-system-prompt', SYSTEM, '--resume', sid, '--fork-session'], { cwd: from, env: ENV });
    let out = '';
    c.stdout.on('data', (d) => (out += d));
    c.on('close', async () => {
      const reply = claudeResult(out, `second part ${id}`);
      const { scene } = await expandReply(reply);
      fs.writeFileSync(path.join(dir, 'reply2.txt'), reply);
      fs.writeFileSync(path.join(dir, 'part2.txt'), scene);
      fs.writeFileSync(path.join(dir, 'scene.txt'), part1.trimEnd() + '\n' + scene);
      fs.writeFileSync(path.join(dir, 'played.txt'), part1.trimEnd() + '\n' + scene);
      const chk = spawnSync(TUTOR, [path.join(dir, 'played.txt'), '--check'], { cwd: ROOT, encoding: 'utf8' });
      fs.writeFileSync(path.join(dir, 'check.txt'), (chk.stdout || '') + (chk.stderr || ''));
      const says = scene.split('\n').filter((l) => /^\s*say\b/i.test(l));
      const meta = { id, q: JSON.parse(fs.readFileSync(path.join(from, 'meta.json'), 'utf8')).q, secs: (Date.now() - t0) / 1000, ok: chk.status === 0, says: says.length, first: says[0] || '', empty: !scene.trim() };
      fs.writeFileSync(path.join(dir, 'meta.json'), JSON.stringify(meta, null, 1));
      console.log(`${path.basename(OUT)}/${id}: ${meta.secs.toFixed(0)}s, both parts check ${meta.ok ? 'ok' : 'FAIL'}, ${meta.says} Say | ${meta.first.slice(0, 150)}`);
      resolve();
    });
  });
}
const queue = [...only];
await Promise.all(Array.from({ length: jobs }, async () => { while (queue.length) await second(queue.shift()); }));
