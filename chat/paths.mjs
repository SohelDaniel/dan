// Where the tutor's own files are, and where the learner's are.
//
// Run from its repository the two are one place, as they always were: chats in chat/sessions, the voice key and
// the caches at the repository's top. An installed app (Dan.app) is replaced whole by every update, so nothing of
// the learner's may live inside it: the app names a folder of theirs ($TUTOR_DATA, ~/Library/Application
// Support/Dan) and everything they make is kept there. Nothing else in the server builds such a path by itself.
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { WINDOWS } from './system.mjs';

export const HOME = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..'); // the tutor's own files
const DATA = process.env.TUTOR_DATA || '';
export const INSTALLED = !!DATA; // an installed app, not a checkout of the repository
export const KEPT = DATA || path.join(HOME, 'chat'); // chats, courses, the learner's note, usage, library, settings.json
export const WORK = DATA || HOME; // where an engine is run: the voice key (.inworld_key) and the caches (.tutor_cache)
export const ENGINE = process.env.TUTOR_ENGINE || path.join(HOME, WINDOWS ? 'tutor.exe' : 'tutor');
export const kept = (...parts) => path.join(KEPT, ...parts);
export const work = (...parts) => path.join(WORK, ...parts);

// The version a release wrote into the app (VERSION, one line: 1.4.0). From the repository there is none: ''.
export const versionIn = (home) => { try { return fs.readFileSync(path.join(home, 'VERSION'), 'utf8').trim().split('\n')[0]; } catch { return ''; } };
export const VERSION = versionIn(HOME);
