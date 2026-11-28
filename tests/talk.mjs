// The talk count (tools/eval/talk.mjs): which sentences read algebra aloud, and how a lesson addresses its learner.
//   node tests/talk.mjs        (make test runs it)
import { talkStats, sentences } from '../tools/eval/talk.mjs';

let failed = 0;
const check = (name, ok, got) => { if (!ok) failed++; console.log(`${ok ? 'ok  ' : 'FAIL'} ${name}${ok ? '' : '  got ' + JSON.stringify(got)}`); };
const reads = (s) => talkStats([s]).algebraShare === 100;

check('an equation read aloud is algebra', reads('Each point is one equation: c plus d equals zero.'));
check('a power and a transpose are', reads('Two x squared comes first.') && reads('A transpose turns the columns into rows.'));
check('a letter beside an operation is', reads('So the score is three c times d.'));
check('plain arithmetic in words is not', !reads('Forty-five plus ninety-five makes a hundred and forty people.'));
check('everyday "times", "over" and "plus" are not', !reads('You step on the scale three times a day.') && !reads('Think it over the weekend.') && !reads('That is a miss, plus a few more.'));
check('a sentence with no numbers is not', !reads('Which line do you believe?'));

check('a Say line of two sentences counts as two', sentences(['It drops to two. Nothing else scores lower.']).length === 2);
check('cue marks and pointers are not words', sentences(['Slide it |down|down to the [g]middle.'])[0] === 'Slide it down to the middle.', sentences(['Slide it |down|down to the [g]middle.']));

const t = talkStats(["Here's the easy version.", 'You step on a scale three times.', 'What would you write down?', 'A line is y equals c plus d t.']);
check('the share, and where the first one is', t.algebraShare === 25 && t.firstAlgebra === 4, t);
check('you and we are counted per 100 words, at the start of a sentence too', t.person === 8 && t.contractions === 4, t);
check('and questions as a share of sentences', t.questions === 25, t);
check('nothing said is zero everywhere, not an error', talkStats([]).sentences === 0 && talkStats([]).firstAlgebra === null);

process.exit(failed ? 1 : 0);
