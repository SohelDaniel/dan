// The downloads as a page to look at: `tutor release page`. One file that fetches nothing: what is kept in
// docs/downloads as a number for each system, a line for each system over the days, the releases and the days
// as tables. It shows the same numbers `tutor release status` prints and makes none of its own.
import { SYSTEMS, standing, cleared, others, lately, series, use } from './downloads.mjs';

// One colour a system, by day and by night. The two were checked apart for colour-blind eyes on both grounds;
// words stay in the page's ink, and each line carries its name at its end.
const INK = { mac: ['#257de0', '#338ced'], windows: ['#f47230', '#e76624'] };
const MONTHS = ['Jan', 'Feb', 'Mar', 'Apr', 'May', 'Jun', 'Jul', 'Aug', 'Sep', 'Oct', 'Nov', 'Dec'];

const esc = (v) => String(v).replace(/[&<>"']/g, (c) => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' })[c]);
const range = (a, b) => (a === b ? String(a) : `${a} to ${b}`);
const at = (day) => Date.parse(day + 'T00:00:00Z');
const short = (day) => { const d = new Date(at(day)); return `${MONTHS[d.getUTCMonth()]} ${d.getUTCDate()}`; };
const Name = (system) => SYSTEMS[system].name.replace(/^the /, '');
const cell = (v) => (v === null || v === undefined ? '' : esc(v));

// the step an axis counts in, so that it has at most five lines
function stepFor(most) {
  for (let p = 1; ; p *= 10) for (const m of [1, 2, 5]) if (most / (m * p) <= 5) return m * p;
}

// The line for each system: how many times its app was fetched, all releases together, as the days went.
// A count holds until the next reading changes it, so the line is steps. Returns the picture and where each
// day lies in it (the page's hover reads the latter).
export function chart(days) {
  const W = 760, H = 300, L = 44, R = 132, T = 18, B = 34, systems = Object.keys(SYSTEMS).filter((s) => days.some((d) => d[s] > 0));
  const most = Math.max(1, ...days.flatMap((d) => systems.map((s) => d[s]))), step = stepFor(most), top = Math.ceil(most / step) * step;
  const first = at(days[0].day), span = Math.max(1, at(days.at(-1).day) - first);
  const x = (day) => L + ((at(day) - first) / span) * (W - L - R), y = (n) => T + (1 - n / top) * (H - T - B);
  const px = (v) => Math.round(v * 10) / 10;
  const out = [`<svg viewBox="0 0 ${W} ${H}" role="img" aria-label="Downloads of the app, all releases together, for each system over the days">`];
  for (let n = 0; n <= top; n += step) out.push(`<line class="grid" x1="${L}" x2="${W - R}" y1="${px(y(n))}" y2="${px(y(n))}"/><text class="tick" x="${L - 8}" y="${px(y(n)) + 4}" text-anchor="end">${n}</text>`);
  const every = Math.ceil(days.length / 6);
  days.forEach((d, i) => { if (i % every === 0 || i === days.length - 1) out.push(`<text class="tick" x="${px(x(d.day))}" y="${H - B + 18}" text-anchor="middle">${esc(short(d.day))}</text>`); });
  // names at the lines' ends, kept a line of writing apart when the lines end close together
  const ends = systems.map((s) => ({ s, y: y(days.at(-1)[s]) })).sort((a, b) => a.y - b.y);
  for (let i = 1; i < ends.length; i++) if (ends[i].y - ends[i - 1].y < 18) ends[i].y = ends[i - 1].y + 18;
  for (const s of systems) {
    const path = days.map((d, i) => (i ? `H${px(x(d.day))}V${px(y(d[s]))}` : `M${px(x(d.day))},${px(y(d[s]))}`)).join('');
    const end = days.at(-1), label = ends.find((e) => e.s === s).y;
    out.push(`<path class="line ${s}" d="${path}"/><circle class="end ${s}" cx="${px(x(end.day))}" cy="${px(y(end[s]))}" r="5"/>`
      + `<text class="name" x="${px(x(end.day)) + 12}" y="${px(label) + 4}">${esc(Name(s))} ${end[s]}</text>`);
  }
  out.push(`<line id="cross" class="cross" x1="0" x2="0" y1="${T}" y2="${H - B}" visibility="hidden"/><rect id="over" x="${L}" y="${T}" width="${W - L - R}" height="${H - T - B}" fill="transparent"/></svg>`);
  return { svg: out.join(''), systems, at: days.map((d) => ({ day: d.day, x: px(x(d.day)), ...Object.fromEntries(systems.map((s) => [s, d[s]])) })), width: W };
}

const STYLE = `
:root { color-scheme: light dark; --ground: #ffffff; --ink: #191919; --quiet: #666666; --rule: #e7e7e7; --mac: ${INK.mac[0]}; --windows: ${INK.windows[0]}; }
@media (prefers-color-scheme: dark) { :root { --ground: #191919; --ink: #efefef; --quiet: #9c9c9c; --rule: #303030; --mac: ${INK.mac[1]}; --windows: ${INK.windows[1]}; } }
body { margin: 0; background: var(--ground); color: var(--ink); font: 15px/1.5 -apple-system, "Segoe UI", system-ui, sans-serif; }
main { max-width: 820px; margin: 0 auto; padding: 36px 24px 64px; }
h1 { font-size: 26px; margin: 0 0 4px; } h2 { font-size: 16px; margin: 36px 0 10px; }
p, .quiet, figcaption, summary, th { color: var(--quiet); } p { margin: 0 0 6px; max-width: 64ch; }
.tiles { display: grid; grid-template-columns: repeat(auto-fit, minmax(170px, 1fr)); gap: 12px; margin: 24px 0 8px; }
.tile { border: 1px solid var(--rule); border-radius: 10px; padding: 14px 16px; }
.tile b { display: block; font-size: 34px; line-height: 1.15; font-weight: 650; font-variant-numeric: tabular-nums; }
.tile span { display: block; color: var(--quiet); font-size: 13px; }
figure { margin: 0; position: relative; } svg { display: block; width: 100%; height: auto; }
#tip i { display: inline-block; width: 12px; border-top: 2px solid; vertical-align: middle; margin-right: 6px; }
.legend { display: flex; gap: 18px; font-size: 13px; margin: 0 0 6px; } .legend i { display: inline-block; width: 18px; height: 0; border-top: 2px solid; vertical-align: middle; margin-right: 6px; }
.legend .mac i, #tip i.mac { border-top-color: var(--mac); } .legend .windows i, #tip i.windows { border-top-color: var(--windows); }
.grid { stroke: var(--rule); stroke-width: 1; } .tick { fill: var(--quiet); font-size: 12px; } .name { fill: var(--ink); font-size: 13px; font-weight: 600; }
.line { fill: none; stroke-width: 2; stroke-linejoin: round; } .line.mac { stroke: var(--mac); } .line.windows { stroke: var(--windows); }
.end { stroke: var(--ground); stroke-width: 2; } .end.mac { fill: var(--mac); } .end.windows { fill: var(--windows); }
.cross { stroke: var(--quiet); stroke-width: 1; }
#tip { position: absolute; top: 8px; pointer-events: none; background: var(--ground); border: 1px solid var(--rule); border-radius: 8px; padding: 6px 10px; font-size: 13px; white-space: nowrap; visibility: hidden; }
table { border-collapse: collapse; font-variant-numeric: tabular-nums; } th, td { text-align: right; padding: 4px 14px 4px 0; border-bottom: 1px solid var(--rule); }
.quote { margin: 0 0 8px; padding-left: 20px; max-width: 64ch; } .quote li { margin: 0 0 6px; }
th { font-weight: 500; font-size: 13px; } th:first-child, td:first-child { text-align: left; } details { margin-top: 10px; } summary { cursor: pointer; font-size: 13px; }
`;

// The hover: the day under the pointer and each system's number on it. `AT` is the chart's days.
const HOVER = `
const fig = document.querySelector('figure'), svg = fig.querySelector('svg'), tip = document.getElementById('tip'), cross = document.getElementById('cross');
const show = (e) => {
  const box = svg.getBoundingClientRect(), k = WIDTH / box.width, x = (e.clientX - box.left) * k;
  const d = AT.reduce((a, b) => (Math.abs(b.x - x) < Math.abs(a.x - x) ? b : a));
  cross.setAttribute('x1', d.x); cross.setAttribute('x2', d.x); cross.setAttribute('visibility', 'visible');
  tip.replaceChildren(Object.assign(document.createElement('div'), { textContent: d.day }));
  for (const s of SYSTEMS) { const row = document.createElement('div'), mark = document.createElement('i'); mark.className = s[0]; row.append(mark, s[1] + ' ' + d[s[0]]); tip.append(row); }
  tip.style.visibility = 'visible';
  const left = d.x / k + 12; tip.style.left = (left + tip.offsetWidth > box.width ? d.x / k - tip.offsetWidth - 12 : left) + 'px';
};
const hide = () => { tip.style.visibility = 'hidden'; cross.setAttribute('visibility', 'hidden'); };
document.getElementById('over').addEventListener('pointermove', show);
document.getElementById('over').addEventListener('pointerleave', hide);
`;

// The page. `history`, `mine`, `traffic`: what is kept; `taken`: the last reading or null; `daily`: 'on' or
// 'off'; `today`: the day it is.
export function page({ history, mine, strays = [], traffic = [], taken, daily, today, repo = '' }) {
  const now = cleared(standing(history), strays), days = series(history, today), used = use(history, today, strays);
  const head = `<!doctype html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1"><title>Dan: downloads</title><style>${STYLE}</style></head><body><main>`;
  if (!now.length || !days.length) return `${head}<h1>Dan: downloads</h1><p>Nothing has been counted yet: <code>tutor release snapshot</code> takes a reading.</p></main></body></html>`;
  const out = [head, '<h1>Dan: downloads</h1>',
    `<p>As GitHub counts them: requests for the app's file, some minutes behind. They say how many, never who.${taken ? ` Last read ${esc(taken.day)}.` : ''}</p>`, '<div class="tiles">'];
  for (const system of Object.keys(SYSTEMS)) {
    const rows = now.filter((r) => r.system === system);
    if (!rows.length) continue;
    const [least, most] = others(rows, mine);
    out.push(`<div class="tile"><span>${esc(Name(system))}</span><b>${rows.reduce((n, r) => n + r.app, 0)}</b><span>${range(least, most)} by others than this Mac</span></div>`);
  }
  if (used) out.push(`<div class="tile"><span>Days of use</span><b>${Object.values(used.all).reduce((n, v) => n + v, 0)}</b><span>${used.week} in the last 7 days, ${used.month} in the last 30</span></div>`);
  if (taken?.page) out.push(`<div class="tile"><span>The repository's page</span><b>${esc(taken.page.views)}</b><span>views by ${esc(taken.page.visitors)} visitors in 14 days</span></div>`);
  out.push(`<div class="tile"><span>The daily count</span><b>${daily === 'on' ? 'on' : 'off'}</b><span>${daily === 'on' ? 'a reading each day by itself' : 'tutor release daily on'}</span></div>`, '</div>');

  const c = chart(days);
  out.push('<h2>The app, all releases together</h2>', `<div class="legend">${c.systems.map((s) => `<span class="${s}"><i></i>${esc(Name(s))}</span>`).join('')}</div>`,
    `<figure>${c.svg}<div id="tip"></div></figure>`,
    `<details><summary>The same as a table</summary><table><tr><th>Day</th>${c.systems.map((s) => `<th>${esc(Name(s))}</th>`).join('')}</tr>`
    + [...days].reverse().map((d) => `<tr><td>${esc(d.day)}</td>${c.systems.map((s) => `<td>${d[s]}</td>`).join('')}</tr>`).join('') + '</table></details>');

  const grew = lately(history, 1e9);
  if (grew.length) out.push('<h2>The days it grew</h2>', `<table><tr><th>Day</th>${c.systems.map((s) => `<th>${esc(Name(s))}</th>`).join('')}<th>Which</th></tr>`
    + grew.map((d) => `<tr><td>${esc(d.day)}</td>${c.systems.map((s) => { const n = d.more.filter((m) => m.system === s).reduce((a, m) => a + m.n, 0); return `<td>${n ? '+' + n : ''}</td>`; }).join('')}`
      + `<td>${esc([...new Set(d.more.map((m) => m.tag))].join(', '))}</td></tr>`).join('') + '</table>');

  if (used) out.push('<h2>Days of use</h2>', used.days.length
    ? `<table><tr><th>Day read</th>${Object.keys(SYSTEMS).map((s) => `<th>${esc(Name(s))}: installs in use</th>`).join('')}</tr>`
      + [...used.days].reverse().map((d) => `<tr><td>${esc(d.day)}</td>${Object.keys(SYSTEMS).map((s) => `<td>${d[s] || ''}</td>`).join('')}</tr>`).join('') + '</table>'
    : '<p>None counted yet.</p>',
    '<p class="quiet" style="margin-top:8px">An installed Dan asks GitHub for one small file once on a day the tutor answers in it, unless its learner turned that off in Settings. '
    + 'With a reading a day, what the number grew by is how many installs were in use that day. Your own Dan is among them, and so is anybody who opens the file from the release\'s page.</p>');

  const tags = [...new Set(now.map((r) => r.tag))], of = (tag, system) => now.find((r) => r.tag === tag && r.system === system);
  const apart = now.some((r) => r.first !== null && r.updates !== null); // some release's installer says which it was: two more columns
  const which = (r) => (apart ? `<td>${cell(r?.first)}</td><td>${cell(r?.updates)}</td>` : ''), lone = now.reduce((n, r) => n + r.lone, 0);
  out.push('<h2>By release</h2>', '<table><tr><th>Release</th>' + Object.keys(SYSTEMS).map((s) => `<th>${esc(Name(s))}: the app</th>${apart ? '<th>new</th><th>updates</th>' : ''}<th>its install line</th>`).join('') + '</tr>'
    + tags.map((tag) => `<tr><td>${esc(tag)}</td>${Object.keys(SYSTEMS).map((s) => `<td>${cell(of(tag, s)?.app)}</td>${which(of(tag, s))}<td>${cell(of(tag, s)?.line)}</td>`).join('')}</tr>`).join('') + '</table>',
    '<p class="quiet" style="margin-top:8px">The app is fetched once by each install or update; the install line each time it is pasted, whatever comes of it.'
    + (apart ? ' New and updates are what the installer said it had done: put Dan on a computer that had none, or replaced one. A release tried in a scratch folder is in neither, and a release from before has no such count.' : '')
    + (lone ? ` ${lone} lone fetch${lone === 1 ? '' : 'es'} of a counting file, which ${lone === 1 ? 'was' : 'were'} no install, ${lone === 1 ? 'is' : 'are'} left out.` : '') + '</p>');

  const seen = traffic.filter((r) => Number(r.views) > 0 || Number(r.clones) > 0).slice(-14).reverse();
  if (seen.length) out.push('<h2>The repository\'s page, by day</h2>', '<table><tr><th>Day</th><th>Views</th><th>Visitors</th><th>Clones</th><th>Cloners</th></tr>'
    + seen.map((r) => `<tr><td>${esc(r.day)}</td><td>${cell(r.views)}</td><td>${cell(r.visitors)}</td><td>${cell(r.clones)}</td><td>${cell(r.cloners)}</td></tr>`).join('') + '</table>',
    '<p class="quiet" style="margin-top:8px">Clones are mostly crawlers. GitHub forgets these days after two weeks, which is why they are kept here.</p>');

  // Sentences that can be said elsewhere as they stand: the careful end of each range, what was counted, by whom, when.
  const least = Object.keys(SYSTEMS).map((system) => [system, others(now.filter((r) => r.system === system), mine)[0]]).filter(([system]) => now.some((r) => r.system === system));
  const since = history.map((r) => r.day).filter(Boolean).sort()[0], read = taken?.day ?? today;
  out.push('<h2>To quote</h2>', '<ul class="quote">',
    `<li>Downloaded at least ${least.reduce((n, [, v]) => n + v, 0)} times by other people (${least.map(([system, v]) => `${esc(Name(system))} ${v}`).join(', ')}), over ${tags.length} release${tags.length === 1 ? '' : 's'} since ${esc(since)}.</li>`,
    used ? `<li>In use on ${used.month} install-days in the last 30 days (${used.week} in the last 7).</li>` : '',
    `<li>Source: GitHub's own count of each release file${repo ? `, public at <code>api.github.com/repos/${esc(repo)}/releases</code>` : ''}, read ${esc(read)}. The developer's own test downloads are taken out.</li>`,
    '</ul>', '<p class="quiet">These count requests, not people: say "downloads" and "install-days", never "users".</p>');

  out.push('<h2>What the number is</h2>',
    '<p>A request that reached GitHub\'s address for the file, whether or not the file then arrived. One address asking again within seconds is counted once, and two minutes later again. '
    + 'So it counts fetches, not people, and a friend who updates is counted once a version.</p>',
    '<p>"By others" takes away this Mac\'s own checks and updates, written down with <code>tutor release mine</code>: a range, because a sitting of several fetches was counted at least once and at most each time.</p>',
    `<script>const AT = ${JSON.stringify(c.at)}, WIDTH = ${c.width}, SYSTEMS = ${JSON.stringify(c.systems.map((s) => [s, Name(s)]))};${HOVER}</script>`, '</main></body></html>');
  return out.join('\n');
}
