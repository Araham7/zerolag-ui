/* Runs the live demo of the website in Node: every screen must draw, and a touch must change it. (c) 2026 Araham Abeddin
 *   node website/check_demo.mjs build/site/live.wasm */
import { readFileSync } from 'node:fs';
const mod = new WebAssembly.Module(readFileSync(process.argv[2])), env = {};
for (const i of WebAssembly.Module.imports(mod)) (env[i.module] ||= {})[i.name] = () => 0; /* as in site.js */
const x = new WebAssembly.Instance(mod, env).exports, W = x.live_w(), H = x.live_h();
x._initialize?.();
const shot = () => Buffer.from(new Uint8Array(x.memory.buffer, x.live_pixels(), W * H * 4));
const pages = readFileSync(new URL('home.html', import.meta.url), 'utf8').match(/id="live-page"[\s\S]*?<\/select>/)[0].match(/<option/g).length;
const SHOWS_ONLY = [4]; /* charts and gauges: nothing to touch */
const seen = new Set();
let t = 0, bad = 0;
for (let p = 0; p < pages; p++) {
	x.live_start(p, 4); x.live_tick(t += 16);
	const a = shot(), colors = new Set(new Uint32Array(a.buffer.slice(a.byteOffset, a.byteOffset + a.length))).size;
	let moved = false;
	for (let y = 20; y < H && !moved; y += 24) for (let px = 30; px < W && !moved; px += 60) { x.live_pointer(px, y, 1); x.live_tick(t += 16); moved = !shot().equals(a); x.live_pointer(px, y, 0); }
	const ok = colors > 20 && (moved || SHOWS_ONLY.includes(p)) && !seen.has(a.toString('latin1'));
	seen.add(a.toString('latin1')); if (!ok) bad++;
	console.log(`screen ${p}: ${colors} colors, touch ${moved ? 'works' : 'changes nothing'}${ok ? '' : '  <- FAILED'}`);
}
process.exit(bad ? 1 : 0);
