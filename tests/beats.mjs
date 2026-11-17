// Beats (chat/beats.mjs): what the chat sends to the stage, and when, as a scene is written line by line.
//   node tests/beats.mjs        (make test runs it)
import { beats } from '../chat/beats.mjs';

let failed = 0;
const check = (name, ok, got) => { if (!ok) failed++; console.log(`${ok ? 'ok  ' : 'FAIL'} ${name}${ok ? '' : '  got ' + JSON.stringify(got)}`); };
const same = (a, b) => JSON.stringify(a) === JSON.stringify(b);

// what reaches the stage, in order: ['voice', line] for an announced sentence, ['beat', lines] for a beat
const stage = () => {
  const log = [];
  const scene = beats({ announce: (say) => log.push(['voice', say]), send: (lines) => { if (lines.length) log.push(['beat', lines]); } });
  return { log, scene };
};

let { log, scene } = stage();
scene.line('schema graph');
scene.line('mark a box label="a"');
check('an opening picture is not shown ahead of the voice', log.length === 0, log);
scene.line('Say: "Here is a."');
check('a sentence is announced the moment it is written, its beat not yet sent', same(log, [['voice', 'Say: "Here is a."']]), log);
scene.line('mark b box label="b"');
scene.line('  Say: "And b."');
check('the opening picture goes with its first sentence, when the next one is written',
  same(log.slice(1), [['voice', 'Say: "And b."'], ['beat', ['schema graph', 'mark a box label="a"', 'Say: "Here is a."', 'mark b box label="b"']]]), log);
scene.end();
check('the end of the scene sends what is left', same(log[3], ['beat', ['  Say: "And b."']]), log);

scene.line('mark c box label="c"'); // a second scene block in the same answer
check('the next scene opens the same way', log.length === 4, log);
scene.line('Say: "Then c."');
scene.end();
check('and its picture comes with its sentence', same(log.slice(4), [['voice', 'Say: "Then c."'], ['beat', ['mark c box label="c"', 'Say: "Then c."']]]), log);

({ log, scene } = stage());
scene.line('mark a box label="a"');
scene.end();
check('a scene nobody speaks in is shown when it ends', same(log, [['beat', ['mark a box label="a"']]]), log);

process.exit(failed ? 1 : 0);
