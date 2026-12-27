/* site.js: menu, search, copy buttons, diagrams and the live demo. (c) 2026 Araham Abeddin */
const $ = (id) => document.getElementById(id), root = document.documentElement;

$('theme-btn').onclick = () => {
	root.dataset.theme = root.dataset.theme === 'dark' ? 'light' : 'dark';
	try { localStorage.setItem('zlui.theme', root.dataset.theme); } catch { /* private window */ }
	diagrams();
};
const menu = $('menu'), menuBtn = $('menu-btn');
const openMenu = (on) => { menu.classList.toggle('open', on); menuBtn.setAttribute('aria-expanded', on); };
menuBtn.onclick = () => openMenu(!menu.classList.contains('open'));
$('shade').onclick = () => openMenu(false);
addEventListener('keydown', (e) => { if (e.key === 'Escape') openMenu(false); });
const cur = menu.querySelector('[aria-current]');
if (cur) menu.scrollTop = Math.max(0, cur.offsetTop - innerHeight / 2);

/* the place in the text, in the list on the right */
const toc = [...document.querySelectorAll('.toc a')];
if (toc.length) {
	const heads = toc.map((a) => document.getElementById(decodeURIComponent(a.hash.slice(1))));
	const mark = () => { let k = 0; heads.forEach((h, i) => { if (h && h.getBoundingClientRect().top < 120) k = i; }); toc.forEach((a, i) => a.classList.toggle('here', i === k)); };
	addEventListener('scroll', () => requestAnimationFrame(mark), { passive: true });
	mark();
}

for (const h of document.querySelectorAll('.hl')) {
	const b = document.createElement('button');
	b.className = 'copy'; b.type = 'button'; b.textContent = 'Copy';
	b.onclick = async () => { try { await navigator.clipboard.writeText(h.querySelector('pre').textContent); b.textContent = 'Copied'; } catch { b.textContent = 'Press Ctrl+C'; } setTimeout(() => { b.textContent = 'Copy'; }, 1500); };
	h.append(b);
}

/* a tap on a picture shows it big */
for (const im of document.querySelectorAll('article img')) if (!im.closest('a')) im.onclick = () => {
	const d = document.createElement('dialog');
	d.className = 'zoom'; d.append(Object.assign(new Image(), { src: im.src, alt: im.alt }));
	document.body.append(d);
	d.onclick = () => d.close(); d.onclose = () => d.remove();
	d.showModal();
};

/* ------------------------------------------------------------- search */
const dlg = $('search'), q = $('q'), hits = $('hits');
let data = null, sel = 0;
const esc = (s) => s.replace(/[&<>"]/g, (c) => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' })[c]);
async function openSearch() {
	if (dlg.open) return;
	dlg.showModal(); q.select();
	if (!data) try { data = (await (await fetch('search.json')).json()).map((x) => ({ x, a: (x[1] + ' ' + x[2]).toLowerCase(), t: x[3].toLowerCase() })); find(); } catch { hits.innerHTML = '<p>The search list did not load. Reload the page to try again.</p>'; }
}
function find() {
	const words = q.value.toLowerCase().trim().split(/\s+/).filter(Boolean);
	if (!data || !words.length) { hits.innerHTML = '<p>Try "slider", "hindi", "esp32" or a function name.</p>'; return; }
	const got = [];
	for (const d of data) {
		let s = 0;
		for (const w of words) { const h = d.x[2].toLowerCase(); const k = h === w ? 40 : h.startsWith(w) ? 14 : d.a.includes(w) ? 8 : d.t.includes(w) ? 2 : 0; if (!k) { s = 0; break; } s += k; }
		if (s) got.push([s, d.x]);
	}
	got.sort((a, b) => b[0] - a[0]);
	sel = 0;
	hits.innerHTML = got.slice(0, 30).map(([, x], i) => `<a href="${esc(x[0])}"${i ? '' : ' class="on"'}><b>${esc(x[2] || x[1])}</b><small>${esc(x[2] ? x[1] + ': ' : '')}${esc(x[3].slice(0, 130))}</small></a>`).join('') || '<p>Nothing found. Try one shorter word.</p>';
}
$('find-btn').onclick = openSearch;
q.oninput = find;
dlg.onclick = (e) => { if (e.target === dlg || e.target.closest('a')) dlg.close(); };
q.onkeydown = (e) => {
	const l = [...hits.querySelectorAll('a')];
	if (e.key === 'Enter' && l[sel]) { l[sel].click(); return; }
	if (e.key !== 'ArrowDown' && e.key !== 'ArrowUp' || !l.length) return;
	e.preventDefault();
	l[sel].classList.remove('on');
	sel = (sel + (e.key === 'ArrowDown' ? 1 : l.length - 1)) % l.length;
	l[sel].classList.add('on'); l[sel].scrollIntoView({ block: 'nearest' });
};
addEventListener('keydown', (e) => {
	if ((e.key === '/' && !e.target.closest('input, textarea, select, canvas')) || (e.key === 'k' && (e.ctrlKey || e.metaKey))) { e.preventDefault(); openSearch(); }
});

/* ----------------------------------------------------------- diagrams */
let mm = null;
async function diagrams() {
	const all = document.querySelectorAll('.mermaid');
	if (!all.length) return;
	try { mm ||= (await import('https://cdn.jsdelivr.net/npm/mermaid@11.4.1/dist/mermaid.esm.min.mjs')).default; } catch { return; /* the text of the diagram stays */ }
	const dark = root.dataset.theme === 'dark', v = (n) => getComputedStyle(root).getPropertyValue(n).trim();
	mm.initialize({ startOnLoad: false, theme: 'base', fontFamily: 'Barlow, sans-serif', themeVariables: { darkMode: dark, background: v('--sheet'), primaryColor: v('--tint'), primaryTextColor: v('--ink'), primaryBorderColor: v('--link'), lineColor: v('--soft'), secondaryColor: v('--link-tint'), tertiaryColor: v('--sheet'), clusterBkg: v('--sheet'), clusterBorder: v('--rule'), edgeLabelBackground: v('--sheet'), fontSize: '15px' } });
	await document.fonts.load('16px Barlow');
	for (const d of all) { d.dataset.src ||= d.textContent; d.textContent = d.dataset.src; delete d.dataset.processed; }
	await mm.run({ nodes: all, suppressErrors: true });
}
diagrams();

/* ---------------------------------------------------------- live demo */
const cv = $('live');
if (cv) live().catch(() => { cv.replaceWith(Object.assign(new Image(), { src: 'screenshots/phone-16-machine-dark.png', alt: 'A machine panel made with zerolag-ui', width: 320 })); $('knobs').hidden = true; });
async function live() {
	const res = await fetch('live.wasm');
	const mod = await WebAssembly.compile(await res.arrayBuffer()), env = {};
	for (const i of WebAssembly.Module.imports(mod)) (env[i.module] ||= {})[i.name] = () => 0; /* some compiler versions ask for random_get at start; the demo needs nothing from outside */
	const x = (await WebAssembly.instantiate(mod, env)).exports;
	x._initialize?.();
	const W = x.live_w(), H = x.live_h(), g = cv.getContext('2d'), page = $('live-page'), theme = $('live-theme');
	x.live_start(0, 4);
	const mem = new Uint8Array(x.memory.buffer), p = x.live_theme_names();
	const names = new TextDecoder().decode(mem.slice(p, mem.indexOf(0, p))).split('\n');
	theme.innerHTML = names.map((n, i) => `<option value="${i}"${i === 4 ? ' selected' : ''}>${n}</option>`).join('');
	page.onchange = () => x.live_start(Number(page.value), Number(theme.value));
	theme.onchange = () => x.live_theme(Number(theme.value));
	const at = (e, down) => { const r = cv.getBoundingClientRect(); x.live_pointer(Math.floor((e.clientX - r.left) * W / r.width), Math.floor((e.clientY - r.top) * H / r.height), down); };
	let held = false;
	cv.onpointerdown = (e) => { held = true; cv.setPointerCapture(e.pointerId); at(e, 1); };
	cv.onpointermove = (e) => { if (held) at(e, 1); };
	cv.onpointerup = cv.onpointercancel = (e) => { if (held) at(e, 0); held = false; };
	const KEYS = { ArrowUp: 0x11, ArrowDown: 0x12, ArrowRight: 0x13, ArrowLeft: 0x14, Enter: 0x0A, Backspace: 0x08, Delete: 0x7F, Escape: 0x1B };
	cv.onkeydown = (e) => { const k = KEYS[e.key] || (e.key.length === 1 && !e.ctrlKey && !e.metaKey ? e.key.codePointAt(0) : 0); if (k) { e.preventDefault(); x.live_key(k); } };
	let seen = true;
	new IntersectionObserver(([e]) => { const was = seen; seen = e.isIntersecting; if (seen && !was) requestAnimationFrame(step); }).observe(cv);
	const step = (t) => {
		if (x.live_tick(t >>> 0)) g.putImageData(new ImageData(new Uint8ClampedArray(x.memory.buffer, x.live_pixels(), W * H * 4), W, H), 0, 0);
		if (seen) requestAnimationFrame(step);
	};
	requestAnimationFrame(step);
}
