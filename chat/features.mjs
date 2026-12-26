// A change to the engine that is still being proven has a name and is off until it has met its bar (Features,
// markup/engine.hpp). Whoever is trying one says so in settings.json, "developer": { "features": ["names"] },
// and the server hands it on: every engine it starts finds the names in its environment, and a stage that was
// running before the server (the app's) is told line by line.
//
// A name the engine does not have is the engine's to say and to leave out (a switch is taken out again one
// release after it is on for everybody, and a settings file outlives it): nothing here knows which names exist.

const NAME = /^[a-z][a-z0-9-]*$/;

// The names asked for, each once, in the order written. Anything that is not a list of plain names is nothing.
export function featuresOf(saved) {
  const asked = saved?.developer?.features;
  return Array.isArray(asked) ? [...new Set(asked.filter((f) => typeof f === 'string' && NAME.test(f)))] : [];
}

// What an engine reads as it starts. Names already in the environment (TUTOR_FEATURES=names tutor) stay.
export const VARIABLE = 'TUTOR_FEATURES';
export function inEnvironment(env, features) {
  const there = String(env[VARIABLE] || '').split(',').filter((f) => NAME.test(f));
  return [...new Set([...there, ...features])].join(',');
}

// What a running stage is told, a line a feature.
export const stageLines = (features) => features.map((f) => `#!feature ${f} on`);
