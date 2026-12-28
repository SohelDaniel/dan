// A change to how the stage lays out and moves has a name (Features, markup/engine.hpp), and the engine by
// itself plays without it: its tests and baselines are of the engine underneath. The app plays with the ones
// that have been released switched on (RELEASED), and the server hands them on: every engine it starts finds
// the names in its environment, and a stage that was running before the server (the app's) is told line by
// line. Whoever wants another set says so in settings.json: "developer": { "features": ["names"] }, and
// "features": [] for the app with none of them.
//
// A name the engine does not have is the engine's to say and to leave out (a switch is taken out again one
// release after it is on for everybody, and a settings file outlives it): nothing here knows which names exist.

const NAME = /^[a-z][a-z0-9-]*$/;

// What the app plays with when its settings say nothing (from release 1.6.0): names stand clear of what is on
// the stage, the stage looks ahead, a formula that changes moves term by term.
export const RELEASED = ['names', 'ahead', 'terms'];

// The names a settings file asks for, each once, in the order written; a file that gives no list gets what is
// released. What is not a plain name is left out.
export function featuresOf(saved) {
  const asked = saved?.developer?.features;
  return Array.isArray(asked) ? [...new Set(asked.filter((f) => typeof f === 'string' && NAME.test(f)))] : [...RELEASED];
}

// What an engine reads as it starts. Names already in the environment (TUTOR_FEATURES=names tutor) stay.
export const VARIABLE = 'TUTOR_FEATURES';
export function inEnvironment(env, features) {
  const there = String(env[VARIABLE] || '').split(',').filter((f) => NAME.test(f));
  return [...new Set([...there, ...features])].join(',');
}

// What a running stage is told, a line a feature.
export const stageLines = (features) => features.map((f) => `#!feature ${f} on`);
