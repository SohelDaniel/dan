// What the app's stage plays with is handed on by the server (chat/features.mjs): what is released when a
// settings file says nothing, the list it gives when it gives one; what every engine started from the server
// finds in its environment, what a running stage is told; an engine handed a name it does not have says so and
// plays on.
//   node tests/features.mjs
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { spawnSync } from 'node:child_process';
import { featuresOf, inEnvironment, stageLines, RELEASED, VARIABLE } from '../chat/features.mjs';

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
let failed = 0;
const check = (name, ok, got) => { if (!ok) failed++; console.log(`${ok ? 'ok  ' : 'FAIL'} ${name}${ok ? '' : '  got ' + JSON.stringify(got)}`); };
const same = (a, b) => JSON.stringify(a) === JSON.stringify(b);

// ---- what a settings file asks for
const silent = [featuresOf(undefined), featuresOf({}), featuresOf({ developer: {} }), featuresOf({ developer: { features: 'names' } })];
check('no settings, no developer, no list: the app plays with what is released', RELEASED.length > 0 && same(silent, [RELEASED, RELEASED, RELEASED, RELEASED]), silent);
check('an empty list is the app with none of them', same(featuresOf({ developer: { features: [] } }), []), featuresOf({ developer: { features: [] } }));
featuresOf({}).push('junk');
check('what is released cannot be changed by whoever was handed it', same(featuresOf({}), RELEASED) && !RELEASED.includes('junk'), RELEASED);
check('the names asked for, each once, in the order written',
  same(featuresOf({ developer: { features: ['names', 'ahead', 'names'] } }), ['names', 'ahead']), featuresOf({ developer: { features: ['names', 'ahead', 'names'] } }));
const junk = ['names', 7, null, 'Two Words', 'a,b', '--theme', '', 'ok-2'];
check('what is not a plain name is left out: it would be read as two names, or as a flag', same(featuresOf({ developer: { features: junk } }), ['names', 'ok-2']), featuresOf({ developer: { features: junk } }));

// ---- what is handed on
check('an engine started from the server finds the names in its environment', inEnvironment({}, ['names', 'ahead']) === 'names,ahead', inEnvironment({}, ['names', 'ahead']));
check('names already there stay, and none is there twice', inEnvironment({ [VARIABLE]: 'ahead,names' }, ['names', 'law']) === 'ahead,names,law', inEnvironment({ [VARIABLE]: 'ahead,names' }, ['names', 'law']));
check('a stage that was running before the server is told a line a feature', same(stageLines(['names', 'ahead']), ['#!feature names on', '#!feature ahead on']), stageLines(['names', 'ahead']));

// ---- the server and the release have it
const server = fs.readFileSync(path.join(ROOT, 'chat', 'server.mjs'), 'utf8');
const set = server.indexOf('process.env[FEATURE_VARIABLE] = inEnvironment(process.env, FEATURES)'), firstStart = server.search(/\bspawn(Seen|Sync)?\(/);
check('the server puts the names into its environment before it starts anything', set > 0 && firstStart > set, [set, firstStart]);
check('and tells the app\'s stage, which was running before it', /function attachStage\(\)[\s\S]*?for \(const line of stageLines\(FEATURES\)\) stageSend\(line\);[\s\S]*?\n}/.test(server));
check('a settings file keeps what the developer wrote into it when a choice is saved', /saved\.developer \? \{ developer: saved\.developer \}/.test(server));

// ---- the engine's side of it
const tutor = path.join(ROOT, process.platform === 'win32' ? 'tutor.exe' : 'tutor');
const play = (env, ...args) => spawnSync(tutor, [path.join(ROOT, 'scripts', 'derivative.dan'), '--layout-report', '-', ...args], { cwd: ROOT, encoding: 'utf8', env: { ...process.env, ...env } });
const report = (run) => { try { return JSON.parse(run.stdout.trim().split('\n').pop()); } catch { return {}; } };
if (!fs.existsSync(tutor)) { check('there is an engine here (make)', false, tutor); process.exit(1); }
const handed = play({ [VARIABLE]: 'names' });
check('an engine handed a name plays with it on, and says so where its starter reads', handed.status === 0 && report(handed).features === 'names' && /^features: names$/m.test(handed.stderr), [handed.status, report(handed).features, handed.stderr.slice(0, 200)]);
const stale = play({ [VARIABLE]: 'gone,names' });
check('a name it does not have (a switch since taken out, still in a settings file) is said and left out: the engine plays on',
  stale.status === 0 && report(stale).features === 'names' && /no feature is called "gone" here .*left out/.test(stale.stderr), [stale.status, report(stale).features, stale.stderr.slice(0, 200)]);
const typed = play({}, '--feature', 'gone');
check('the same name typed as a flag for one run is refused', typed.status === 2, typed.status);
const released = play({ [VARIABLE]: inEnvironment({}, RELEASED) });
check('every name that is released is one this engine has, and it plays with all of them',
  released.status === 0 && report(released).features === RELEASED.join(',') && !/no feature is called/.test(released.stderr), [released.status, report(released).features, released.stderr.slice(0, 200)]);
const none = play({ [VARIABLE]: '' });
check('with nothing asked for nothing is said and nothing is on', none.status === 0 && report(none).features === '' && !/features:/.test(none.stderr), [report(none).features, none.stderr.slice(0, 120)]);

console.log(failed ? `\n${failed} failed` : '\nall ok');
process.exit(failed ? 1 : 0);
