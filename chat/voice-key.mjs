// The voice key. Inworld's key lives in .inworld_key on this Mac (ignored by git), or in $INWORLD_API_KEY.
// Settings can save one: it is checked with Inworld, written for this user only, and never sent back to the page.
import fs from 'node:fs';

export const VOICES_URL = 'https://api.inworld.ai/tts/v1/voices?filter=language=en';
export const readVoiceKey = (file) => { try { return (process.env.INWORLD_API_KEY || fs.readFileSync(file, 'utf8')).trim(); } catch { return ''; } };
// Does Inworld take this key? true, false, or null when it cannot be asked (offline).
export const asksInworld = async (key) => { try { return (await fetch(VOICES_URL, { headers: { Authorization: 'Basic ' + key } })).ok; } catch { return null; } };

// -> { ok, checked } or { error }. A key Inworld refuses is not kept; one that cannot be checked is, and says so.
export async function saveVoiceKey(file, given, accepts = asksInworld) {
  const key = String(given ?? '').trim().replace(/^Basic\s+/i, '');
  if (!key || /\s/.test(key) || key.length > 600) return { error: 'That does not look like a key. Paste the long Basic key from the Inworld portal, with no spaces in it.' };
  const accepted = await accepts(key);
  if (accepted === false) return { error: 'Inworld did not accept that key. Copy the whole Basic key from the portal and try again.' };
  fs.writeFileSync(file, key + '\n', { mode: 0o600 });
  fs.chmodSync(file, 0o600); // an older file keeps its mode through a rewrite: only this user reads a key
  return { ok: true, checked: accepted === true };
}
