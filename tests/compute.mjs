// Python blocks (chat/compute.mjs): the sandbox holds, data comes back as data, and scene lines get literal values.
//   node tests/compute.mjs        (make test runs it)
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { runPython, substitute, expandReply } from '../chat/compute.mjs';
import { pythonBlocks } from '../chat/system.mjs';
import { buildSystem } from '../chat/system-prompt.mjs';

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const cacheDir = fs.mkdtempSync(path.join(os.tmpdir(), 'compute-test-'));
let failed = 0;
const check = (name, ok, got) => { if (!ok) failed++; console.log(`${ok ? 'ok  ' : 'FAIL'} ${name}${ok ? '' : '  got ' + JSON.stringify(got)}`); };
const run = (code, seed = 0) => runPython(code, { seed, cacheDir });

// Blocks run in a sandbox. Where the system has none (Windows) a block is refused, in words the tutor can act on,
// and the tutor is not taught blocks at all.
const RUNS = pythonBlocks();
let r;
if (!RUNS) {
  r = await run('out(a=1)');
  check('with no sandbox on this system a block is refused, and nothing is run', /cannot run on this system/.test(r.error || '') && !r.data, r);
  console.log('skip the blocks themselves (python blocks cannot run on this system)');
} else {
  // data
  r = await run('steps = [0]\nfor _ in range(5): steps.append(steps[-1] + random.choice([-1, 1]))\nout(steps=steps, end=steps[-1])', 7);
  check('a seeded walk comes back as data', Array.isArray(r.data?.steps) && r.data.steps.length === 6, r);
  const again = await run('steps = [0]\nfor _ in range(5): steps.append(steps[-1] + random.choice([-1, 1]))\nout(steps=steps, end=steps[-1])', 7);
  check('the same code and seed give the same data', JSON.stringify(again) === JSON.stringify(r), again);
  r = await run('out(r=round(math.sqrt(2), 3), m=statistics.mean([1, 2, 3]))');
  check('math and statistics need no import', r.data?.r === 1.414 && r.data?.m === 2, r);
  r = await run('out(f=open)');
  check('only plain data can be handed back', !!r.error, r);

  // the sandbox
  r = await run('import socket\nsocket.create_connection(("1.1.1.1", 80), timeout=2)');
  check('no network', !!r.error, r);
  r = await run(`out(k=open(${JSON.stringify(path.join(ROOT, '.inworld_key'))}).read())`);
  check('no reading the home folder (keys, chats)', !!r.error && !r.data, r);
  r = await run(`open(${JSON.stringify(path.join(os.homedir(), 'tutor-sandbox-test.txt'))}, "w").write("x")`);
  check('no writing outside its folder', !!r.error && !fs.existsSync(path.join(os.homedir(), 'tutor-sandbox-test.txt')), r);
  r = await run('import subprocess\nout(r=subprocess.run(["ls", "/"], capture_output=True).returncode)');
  check('no running other programs', !!r.error, r);
  r = await run('while True: pass');
  check('a runaway block is stopped', /stopped/.test(r.error || ''), r);
}

// data into the markup
const data = { walk: { steps: [0, 1, 41, 124], end: 124, rows: [{ x: 1, y: 2 }, { x: 3, y: 4 }], note: '1 to 5: 51 games', sum: '\\$3 \\div 12' } };
const same = (line, want) => { const got = substitute(line, data); check(`${line} -> ${want.join(' / ')}`, JSON.stringify(got.lines) === JSON.stringify(want), got); };
same('mark w array items={walk.steps}', ['mark w array items=[0, 1, 41, 124]']);
same('Say: "It ends at {walk.end}, after {walk.steps[-2]}."', ['Say: "It ends at 124, after 41."']);
same('mark f tex tex="x = \\val{walk.end} + \\val{k*2}"', ['mark f tex tex="x = 124 + \\val{k*2}"']);
same('mark f path fn={k*x^2}', ['mark f path fn={k*x^2}']); // the engine's own expressions are left alone
// computed text: quoted when it stands bare, written as it is inside quotes that are already there (it was quoted
// twice, label=""1 to 5: 51 games"", and the engine dropped the line)
same('mark lose label={walk.note}', ['mark lose label="1 to 5: 51 games"']);
same('mark lose label="{walk.note}"', ['mark lose label="1 to 5: 51 games"']);
same('@go mark tot tex tex="{walk.sum} = {walk.end} \\text{ per game}"', ['@go mark tot tex tex="\\$3 \\div 12 = 124 \\text{ per game}"']);
same('mark a label="{walk.note}" status={walk.note} note="n {walk.end}"', ['mark a label="1 to 5: 51 games" status="1 to 5: 51 games" note="n 124"']);
// made by one each-line: one category (the list's name unless given) and no names from their ids
same('each r in walk.rows: mark p{i} dot x={r.x} y={r.y}', ['mark p0 dot rows x=1 y=2 label=""', 'mark p1 dot rows x=3 y=4 label=""']);
same('@go each r in walk.rows: mark p{i} dot pt x={r.x}', ['@go mark p0 dot pt x=1 label=""', '@go mark p1 dot pt x=3 label=""']); // cued: all on that word
same('with each v in walk.rows: mark q{i} dot pt y={walk.steps[i]} label="q"', ['with mark q0 dot pt y=0 label="q"', 'with mark q1 dot pt y=1 label="q"']); // [i] indexes
same('each v in walk.steps: mark s{i} dot pt x={i+1} y={v*2}', ['mark s0 dot pt x=1 y=0 label=""', 'mark s1 dot pt x=2 y=2 label=""',
  'mark s2 dot pt x=3 y=82 label=""', 'mark s3 dot pt x=4 y=248 label=""']); // loop arithmetic becomes the number
same('each r in walk.rows: mark q{i+4} dot x={r.x} y={k*r.y} ratio', ['mark q4 dot x=1 y={k*2} ratio label=""',
  'mark q5 dot x=3 y={k*4} ratio label=""']); // a category given late counts; an id computed; the engine keeps {k*…}
// an each over a range of whole numbers is the engine's own line: it goes to the stage as written, with what a
// block computed filled in
same('each k in 1..40: mark r{k} dot roll total={randint(1,6,k)}', ['each k in 1..40: mark r{k} dot roll total={randint(1,6,k)}']);
same('@go each k in 0..3: mark b{k} box bit value={bit(n, k)} label="{walk.end}"', ['@go each k in 0..3: mark b{k} box bit value={bit(n, k)} label="124"']);
const missing = substitute('mark z array items={walk.nope}', data);
check('a missing value drops the line and says why', missing.lines.length === 0 && missing.problems.length === 1, missing);

// a whole reply, as the eval reads it
const slip = substitute('each v in walk.steps: mark s{i+} dot v={v}', data);
check('a slip in an each-line\'s arithmetic ({i+}) is left for the engine to report: it used to throw and end the server', Array.isArray(slip.lines), slip);

const reply = '```python id=sq\nout(v=[n * n for n in range(4)])\n```\n```scene\nmark a array items={sq.v}\n```';
const ex = await expandReply(reply);
if (RUNS) check('a reply\'s block runs and its scene gets the values', ex.scene.trim() === 'mark a array items=[0, 1, 4, 9]' && !ex.problems.length, ex);
else check('a reply\'s block that cannot run is a problem the tutor is told of', ex.problems.length === 1 && /cannot run/.test(ex.problems[0]), ex);

// the prompt teaches blocks only where they run
const taught = buildSystem({ python: true }), untaught = buildSystem({ python: false });
check('where blocks run the tutor is taught them, and the prompt is the one it always was', taught.includes('```python id=walk') && buildSystem() === (RUNS ? taught : untaught));
check('where they cannot, it is told so instead and shown none', !untaught.includes('```python') && untaught.includes('There are no python blocks here') && untaught.includes('## Decide first'), untaught.length);
check('either way it is taught what the stage works out by itself', [taught, untaught].every((p) => p.includes('## Numbers the stage works out') && p.includes('### Values the stage works out')));

fs.rmSync(cacheDir, { recursive: true, force: true });
process.exit(failed ? 1 : 0);
