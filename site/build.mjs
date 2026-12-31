// node site/build.mjs            -> docs/ (GitHub Pages)
// node site/build.mjs preview X  -> X/*.html, each one complete in itself
import { build } from 'esbuild';
import fs from 'node:fs'; import { createHash } from 'node:crypto'; import path from 'node:path'; import { fileURLToPath } from 'node:url';
import { S, THEMES } from './strings.mjs'; import { P } from './privacy.mjs';
const here = path.dirname(fileURLToPath(import.meta.url)), preview = process.argv[2] === 'preview', out = preview ? path.resolve(process.argv[3]) : path.join(here, '../docs');
const st = f => path.join(here, 'static', f), langs = Object.keys(S);
const js = (await build({ entryPoints: [st('app.js')], bundle: true, minify: true, write: false, format: 'iife', target: 'es2022' })).outputFiles[0].text;
const css = fs.readFileSync(st('site.css'), 'utf8'), pcss = fs.readFileSync(st('policy.css'), 'utf8');
const mime = { webp: 'image/webp', woff2: 'font/woff2', svg: 'image/svg+xml' };
const data = f => `data:${mime[f.split('.').pop()]};base64,${fs.readFileSync(st(f)).toString('base64')}`;
const esc = s => s.replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/"/g, '&quot;');
const home = l => preview ? `nilo-${l}.html` : l === 'fr' ? '' : `${l}/`, priv = l => preview ? `nilo-confidentialite-${l}.html` : l === 'fr' ? 'privacy/' : `privacy/${l}/`;
const names = fs.readdirSync(st('app')).map(f => f.replace('.webp', ''));
const inline = h => preview ? h.replace(/<link rel="stylesheet" href="[^"]*?([a-z]+)\.css">/g, (_, n) => `<style>${(n === 'site' ? css : pcss).replace(/url\((fonts\/[^)]+)\)/g, (_, f) => `url(${data(f)})`)}</style>`)
  .replace(/<script src="[^"]*app\.min\.js" defer><\/script>/, () => `<script>${js}</script>`).replace(/href="[^"]*icon\.svg"/, () => `href="${data('icon.svg')}"`) : h;
// each file's address changes with its content, so a browser never mixes a new page with an old style sheet
const tag = f => createHash('sha256').update(f === 'app.min.js' ? js : fs.readFileSync(st(f))).digest('hex').slice(0, 8);
const fresh = h => preview ? h : h.replace(/static\/([\w\/.-]+\.(?:css|js|webp|svg))(?=")/g, (m, f) => `${m}?v=${tag(f)}`);
const write = (f, h) => { fs.mkdirSync(path.dirname(path.join(out, f)), { recursive: true }); fs.writeFileSync(path.join(out, f), inline(fresh(h))); };
const alternates = (url, l) => preview ? '' : langs.map(k => `<link rel="alternate" hreflang="${k}" href="https://mobenlamine.github.io/Nilo/${url(k)}">`).join('') + `<link rel="canonical" href="https://mobenlamine.github.io/Nilo/${url(l)}">`;
const file = u => u === '' || u.endsWith('/') ? u + 'index.html' : u;
const rel = (from, to) => preview ? to : '../'.repeat(from.split('/').length - 1) + to || './';
const links = (l, url) => langs.map(k => `<a href="${rel(url(l), url(k))}" lang="${k}"${k === l ? ' aria-current="page"' : ''}>${S[k].label}</a>`).join('');

const T = fs.readFileSync(path.join(here, 'template.html'), 'utf8'), times = [...T.matchAll(/id="(s\d)" data-time="([\d:]+)"/g)], heads = ['h1', 'h2', 'h3', 'h4', 'h5', 'h6', 'h7', 'h8', 'h9'];
for (const l of langs) {
  const s = S[l], root = rel(home(l), ''), base = root === './' ? '' : root, img = n => preview ? data(`app/${n}.webp`) : `${base}static/app/${n}.webp`;
  const v = { ...s, lang: l, root: base, alternates: alternates(home, l), langlinks: links(l, home), privacy: rel(home(l), priv(l)),
    themebuttons: Object.entries(THEMES[l]).map(([k, n]) => `<button data-v="${k}" aria-pressed="${k === 'zellige'}">${n}</button>`).join(''),
    daylinks: times.map(([, id, t], i) => `<a href="#${id}" aria-label="${t}, ${esc(s[heads[i]])}"><span dir="ltr">${t}</span></a>`).join(''),
    json: JSON.stringify({ speech: s.speech, listen: s.listen, allowed: s.allowed, denied: s.denied, phoneDone: s.phoneDone, clothes: s.clothes, img: Object.fromEntries(names.filter(n => /^(page|theme)/.test(n)).map(n => [n, img(n)])) }) };
  write(file(home(l)), T.replace(/\{\{img:([a-z-]+)\}\}/g, (_, n) => img(n)).replace(/\{\{(\w+)\}\}/g, (_, k) => { if (v[k] === undefined) throw Error(`${l}: ${k}`); return v[k]; }));

  const q = P[l], b = rel(priv(l), '');
  write(file(priv(l)), `<!DOCTYPE html>
<html lang="${l}" dir="${s.dir}">
<head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>${q.title} · Nilo</title><meta name="description" content="${esc(q.desc)}">${alternates(priv, l)}
<link rel="icon" href="${b}static/icon.svg" type="image/svg+xml">
<link rel="stylesheet" href="${b}static/policy.css">
</head>
<body>
<header><a class="name" href="${rel(priv(l), home(l))}">Nilo</a><nav class="langs" aria-label="${s.langs}">${links(l, priv)}</nav></header>
<main>
<h1>${q.title}</h1><p class="date">${q.date}</p>
${q.body}
</main>
<footer>${s.indep}</footer>
</body>
</html>
`);
}
if (!preview) {
  const d = path.join(out, 'static'); fs.rmSync(d, { recursive: true, force: true });
  fs.cpSync(path.join(here, 'static'), d, { recursive: true, filter: f => !/\.js$/.test(f) });
  fs.writeFileSync(path.join(d, 'app.min.js'), js); fs.writeFileSync(path.join(out, '.nojekyll'), '');
}
console.log('built', out);
