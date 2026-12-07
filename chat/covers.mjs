// A lesson's cover: the picture the engine draws of where the lesson stands (`tutor F --snapshot OUT --cover`),
// kept under a hash of what it is a picture of (the script and the look), so a lesson that has grown, or another
// look, draws another.
//
// Nobody waits for one. Drawing a cover is a new engine: a second for a short lesson, half a minute for a long
// one whose formulas are new. The page asks for every cover in view at once, and a request that waited its turn
// held one of the page's few connections to the server: with a long lesson at the head of the line a click on
// the Lessons page could not get through, and the page stood still (the user, 2026-12-05: "it's not
// responding"). So `ask` answers at once: the picture's file when it is drawn, else null, and it is drawn in the
// background, one at a time, and `drawn` is told when it is there.
import fs from 'node:fs';
import path from 'node:path';
import crypto from 'node:crypto';
import { spawn } from 'node:child_process';

// dir: where pictures are kept. tutor: the engine (a test's stand-in may be a program and the arguments it begins
// with). cwd: where it is run (it reads themes/ from there).
// drawn(tag): a picture asked for earlier is there now. limit: an engine that takes longer (ms) is given up.
export function covers({ dir, tutor, cwd, drawn = () => {}, limit = 90000 }) {
  const asked = new Map(); // a picture being drawn, or waiting to be -> who asked for it
  let line = Promise.resolve();
  const [program, ...first] = [].concat(tutor);

  function draw(key, text, spec) {
    return new Promise((done) => {
      fs.mkdirSync(dir, { recursive: true });
      const script = path.join(dir, key + '.dan');
      fs.writeFileSync(script, text);
      const engine = spawn(program, [...first, script, '--snapshot', path.join(dir, key), '--cover', '--mute', '--theme', spec], { cwd, stdio: 'ignore' });
      const late = setTimeout(() => engine.kill('SIGKILL'), limit);
      const end = () => { clearTimeout(late); fs.rmSync(script, { force: true }); done(); };
      engine.on('error', end).on('close', end);
    });
  }

  // The cover of a script in a look: its file, or null while it is not drawn (it is then being drawn, and
  // `drawn(tag)` is called when it is there). theme: the look's own text when the look is a file that can change.
  function ask({ text, spec, theme = '', tag }) {
    const key = crypto.createHash('sha1').update([spec, theme, text].join('\n')).digest('hex').slice(0, 16);
    const png = path.join(dir, key + '_end.png');
    if (fs.existsSync(png)) return png;
    if (asked.has(key)) { asked.get(key).push(tag); return null; }
    asked.set(key, [tag]);
    line = line.then(() => draw(key, text, spec)).then(() => {
      const tags = asked.get(key);
      asked.delete(key);
      if (fs.existsSync(png)) tags.forEach((t) => drawn(t));
    });
    return null;
  }

  return { ask };
}
