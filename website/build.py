#!/usr/bin/env python3
"""build.py: makes the documentation website of zerolag-ui from the Markdown files of this
repository (README, docs/, tutorials/, lite/) and the headers. Part of zerolag-ui.
(c) 2026 Araham Abeddin

  pip install markdown pygments ziglang      (ziglang: C compiler for the live demo)
  python3 website/build.py [OUT]             (default: build/site; open it with a web server)

The Markdown files stay the only source: write there, the site follows. A link to a file that
has no page on the site goes to GitHub. The build stops on a broken link or picture."""
import hashlib, html, json, pathlib, re, shutil, subprocess, sys

import markdown
from pygments import highlight
from pygments.formatters import HtmlFormatter
from pygments.lexers import CLexer

ROOT = pathlib.Path(__file__).resolve().parent.parent
HERE = ROOT / "website"
OUT = pathlib.Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "build/site"
REPO = "https://github.com/Araham7/zerolag-ui"
STUDIO = "https://araham7.github.io/zerolag-ui-studio/"
SITE = "https://araham7.github.io/zerolag-ui/"

# (group, [(source file, name in the menu)])
NAV = [
    ("Start", [("docs/getting-started.md", "Getting started"), ("docs/layout-and-events.md", "Layout and events"),
               ("docs/recipes.md", "Recipes"), ("docs/faq.md", "Questions and answers")]),
    ("Boards", [("tutorials/README.md", "Which guide?"), ("tutorials/00-pc-simulator.md", "PC simulator"),
                ("tutorials/02-esp32-esp-idf.md", "ESP32 with ESP-IDF"), ("tutorials/03-arduino.md", "Arduino, 32-bit"),
                ("tutorials/04-stm32-hal.md", "STM32 with HAL"), ("tutorials/05-raspberry-pi-linux.md", "Raspberry Pi, Linux"),
                ("tutorials/06-zerolag-os.md", "ZeroLag OS"), ("tutorials/08-uno-nano-mega-lite.md", "Uno, Nano, Mega"),
                ("tutorials/01-generic-mcu.md", "Any microcontroller"), ("tutorials/07-wiring.md", "Wiring"),
                ("tutorials/09-measure-on-your-board.md", "Measure your board")]),
    ("Widgets and looks", [("docs/widgets.md", "All widgets"), ("docs/gallery.md", "Gallery"), ("docs/themes.md", "Themes"),
                           ("docs/icons.md", "Icons"), ("docs/images.md", "Images"), ("docs/files.md", "Files on the board"), ("docs/react-icons.md", "React icons and SVG")]),
    ("Languages and fonts", [("docs/languages.md", "Hindi, Urdu, Bangla, 20+"), ("docs/google-fonts.md", "Google Fonts")]),
    ("Going deeper", [("docs/design.md", "How it works"), ("docs/porting.md", "Port to a new board"), ("docs/gpu.md", "GPU and 2D engines"),
                      ("docs/benchmark.md", "Benchmark"), ("sim-boards/README.md", "Simulated boards")]),
    ("Lite edition", [("docs/lite.md", "zerolag-ui-lite")]),
    ("Reference", [("src/zl_ui.h", "All functions"), ("lite/src/zl_lite.h", "Lite functions")]),
]
LINK_TO = {"README.md": "index.html", "lite/README.md": "lite.html", "docs": "getting-started.html", "tutorials": "boards.html", "lite": "lite.html"}


def page_name(src):
    p = pathlib.PurePosixPath(src)
    if src == "tutorials/README.md": return "boards.html"
    if src == "sim-boards/README.md": return "simulated-boards.html"
    if src == "src/zl_ui.h": return "api.html"
    if src == "lite/src/zl_lite.h": return "api-lite.html"
    return re.sub(r"^\d\d-", "", p.stem) + ".html"


PAGES = {src: page_name(src) for _, items in NAV for src, _ in items}
assert len(set(PAGES.values())) == len(PAGES), "two pages have the same name"
problems, index, API = [], [], {}
fmt = HtmlFormatter(nowrap=False, cssclass="hl")


def slug(text, sep="-"):   # the same anchors as GitHub
    t = re.sub(r"<[^>]+>", "", html.unescape(text)).strip().lower()
    return re.sub(r"[^\w\- ]", "", t).replace(" ", sep)


def fix_link(src, url):
    """A link of a Markdown file -> the page of this site, or GitHub."""
    if re.match(r"(https?:|mailto:|#)", url):
        return STUDIO if url.rstrip("/") == REPO + "-studio" else url
    path, _, frag = url.partition("#")
    full = (ROOT / src).parent / path
    if not full.exists():
        problems.append(f"{src}: broken link {url}")
        return url
    rel = full.resolve().relative_to(ROOT).as_posix()
    tail = "#" + frag if frag else ""
    if rel in PAGES: return PAGES[rel] + tail
    if rel in LINK_TO: return LINK_TO[rel] + tail
    return f"{REPO}/{'tree' if full.is_dir() else 'blob'}/main/{rel}{tail}"


def fix_image(src, url):
    if url.startswith("http"): return url
    full = (ROOT / src).parent / url
    if not full.exists():
        problems.append(f"{src}: missing picture {url}")
        return url
    rel = full.resolve().relative_to(ROOT).as_posix()
    to = OUT / rel
    to.parent.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(full, to)
    return rel


def size_of(path):   # width and height of a PNG or GIF, so the page does not jump while loading
    b = (OUT / path).read_bytes()[:32]
    if b[:4] == b"\x89PNG": return int.from_bytes(b[16:20], "big"), int.from_bytes(b[20:24], "big")
    if b[:3] == b"GIF": return int.from_bytes(b[6:8], "little"), int.from_bytes(b[8:10], "little")
    return None


def to_html(src, text):
    # diagrams stay as text for mermaid
    diagrams = []
    def keep(m):
        diagrams.append(m.group(1)); return f"\n\nMERMAID{len(diagrams) - 1}X\n\n"
    text = re.sub(r"^```mermaid\n(.*?)^```", keep, text, flags=re.S | re.M)
    md = markdown.Markdown(extensions=["tables", "fenced_code", "codehilite", "toc", "sane_lists", "md_in_html"],
                           extension_configs={"codehilite": {"css_class": "hl", "guess_lang": False}, "toc": {"slugify": slug, "toc_depth": "2-3"}})
    body = md.convert(text)
    for i, d in enumerate(diagrams):
        body = body.replace(f"<p>MERMAID{i}X</p>", f'<pre class="mermaid">{html.escape(d)}</pre>')
    body = re.sub(r'(<a [^>]*?href=")([^"]+)(")', lambda m: m[1] + html.escape(fix_link(src, html.unescape(m[2])), quote=True) + m[3], body)
    # a link that shows a file name shows the page's name
    named = {PAGES[s]: n for _, items in NAV for s, n in items}
    body = re.sub(r'(<a [^>]*href="([^"#]+)[^"]*">)(?:<code>)?[\w/.-]+\.md(?:</code>)?</a>', lambda m: f"{m[1]}{named[m[2]]}</a>" if m[2] in named else m[0], body)
    def img(m):
        url = fix_image(src, re.search(r'src="([^"]+)"', m[0])[1])
        alt = re.search(r'alt="([^"]*)"', m[0])
        wh = size_of(url) if not url.startswith("http") else None
        keep = re.search(r'width="(\d+)"', m[0])
        s = f' width="{wh[0]}" height="{wh[1]}"' if wh and not keep else f' width="{keep[1]}"' if keep else ""
        return f'<img src="{url}" alt="{alt[1] if alt else ""}"{s} loading="lazy">'
    body = re.sub(r"<img [^>]*>", img, body)
    body = body.replace("<table>", '<div class="table"><table>').replace("</table>", "</table></div>")
    # an empty table head (used for pictures side by side) is not a head
    body = re.sub(r"<thead>\s*<tr>(\s*<th[^>]*></th>\s*)+</tr>\s*</thead>", "", body)
    # `zl_ui_...` in a text links to its place in the reference
    def fn(m):
        name = re.match(r"(zl_ui_\w+|zll_\w+)", m[1])
        return f'<a class="fn" href="{API[name[1]]}#{name[1]}">{m[0]}</a>' if name and name[1] in API else m[0]
    parts = re.split(r"(<a .*?</a>|<pre.*?</pre>)", body, flags=re.S)
    body = "".join(p if i % 2 else re.sub(r"<code>([^<]+)</code>", fn, p) for i, p in enumerate(parts))
    return body, md.toc_tokens


def index_page(url, title, body):
    parts = re.split(r'<h([1-3]) id="([^"]+)">(.*?)</h\1>', body, flags=re.S)
    head = title
    for i in range(1, len(parts), 4):
        h = html.unescape(re.sub(r"<[^>]+>", "", parts[i + 2]))
        t = html.unescape(re.sub(r"\s+", " ", re.sub(r"<[^>]+>", " ", re.sub(r"<pre class=\"mermaid\">.*?</pre>", " ", parts[i + 3], flags=re.S)))).strip()
        index.append([url + ("#" + parts[i + 1] if parts[i] != "1" else ""), head, h if parts[i] != "1" else "", t[:700]])


def frame(url, title, desc, main, toc="", cls=""):
    menu = "".join(f'<section><h2>{html.escape(g)}</h2><ul>' + "".join(
        f'<li><a href="{PAGES[s]}"{" aria-current=page" if PAGES[s] == url else ""}>{html.escape(n)}</a></li>' for s, n in items) + "</ul></section>" for g, items in NAV)
    return (HERE / "page.html").read_text(encoding="utf-8").replace("{{title}}", html.escape(title)).replace("{{desc}}", html.escape(desc, quote=True)) \
        .replace("{{url}}", SITE + ("" if url == "index.html" else url)).replace("{{menu}}", menu).replace("{{toc}}", toc).replace("{{class}}", cls) \
        .replace("{{studio}}", STUDIO).replace("{{repo}}", REPO).replace("{{main}}", main)


def header_page(src, title, intro, prefix):
    """A C header as a reference: one part for each '/* ---- name' line."""
    text = (ROOT / src).read_text(encoding="utf-8")
    text = text[text.index("extern \"C\" {"):] if 'extern "C" {' in text else text
    parts = re.split(r"^/\* -{10,}\s*(.+?)(?:\s*\*/)?\n", text, flags=re.M)
    url, out, toc, seen = PAGES[src], [f"<h1>{title}</h1>", intro], [], set()
    for name, code in zip(parts[1::2], parts[2::2]):
        name = name.strip().rstrip("*/ ")
        # a heading comment that goes on in the next lines becomes normal text
        note = ""
        first = code.split("\n", 1)[0]
        if first.startswith(" *"):
            c, _, code = code.partition("*/")
            note = "<p>" + html.escape(" ".join(l.strip(" *") for l in c.splitlines())).strip() + "</p>"
        if not code.strip(): continue
        sid = slug(name)
        name = name[0].upper() + name[1:]
        toc.append({"id": sid, "name": name, "children": []})
        h = highlight(re.sub(r"\n#if[^\n]*\n\}\n#endif.*", "\n", code, flags=re.S).strip("\n"), CLexer(), fmt)
        def anchor(m):
            n = m[2]
            if n in seen: return m[0]
            seen.add(n); API[n] = url
            line = next((l.strip() for l in code.splitlines() if re.search(rf"\b{n}\(", l)), n)
            index.append([f"{url}#{n}", title, n, line])
            return f'{m[1]}<a id="{n}" href="#{n}">{n}</a>{m[3]}'
        h = re.sub(rf'(<span class="nf?">)({prefix}\w+)(</span><span class="p">\()', anchor, h)
        out.append(f'<h2 id="{sid}">{html.escape(name)}</h2>{note}{h}')
    return url, "\n".join(out), toc, len(seen)


def toc_html(tokens):
    if len(tokens) < 2: return ""
    li = lambda t: f'<li><a href="#{t["id"]}">{t["name"]}</a>' + ("<ul>" + "".join(li(c) for c in t["children"]) + "</ul>" if t["children"] else "") + "</li>"
    return '<nav class="toc" aria-label="On this page"><h2>On this page</h2><ul>' + "".join(li(t) for t in tokens) + "</ul></nav>"


def live_demo():
    src = [str(p) for d in ("src", "src/fonts") for p in sorted((ROOT / d).glob("*.c")) if "zl_ui_world" not in p.name and "thai" not in p.name and p.name not in ("zl_ui_pic.c", "zl_ui_ttf.c")]   # the demo opens no files
    subprocess.run([sys.executable, "-m", "ziglang", "cc", "-target", "wasm32-wasi", "-mexec-model=reactor", "-O2", "-std=c99", "-w",
                    f"-I{ROOT / 'src'}", *src, str(HERE / "live.c"), "-o", str(OUT / "live.wasm"),
                    "-Wl,--gc-sections", "-Wl,--export-dynamic", "-Wl,-z,stack-size=131072", "-s"], check=True)


def stamp():
    """GitHub Pages lets browsers keep a file for 10 minutes. A name with its content's hash makes a new page load the new files at once."""
    tag = lambda n: f"{n}?v={hashlib.sha256((OUT / n).read_bytes()).hexdigest()[:8]}"
    js = OUT / "site.js"
    js.write_text(js.read_text(encoding="utf-8").replace("'live.wasm'", f"'{tag('live.wasm')}'").replace("'search.json'", f"'{tag('search.json')}'"), encoding="utf-8")
    for f in OUT.glob("*.html"):
        t = f.read_text(encoding="utf-8")
        for a, n in (("href", "style.css"), ("href", "code.css"), ("src", "site.js")): t = t.replace(f'{a}="{n}"', f'{a}="{tag(n)}"')
        f.write_text(t, encoding="utf-8")


def main():
    if OUT.exists(): shutil.rmtree(OUT)
    OUT.mkdir(parents=True)
    for f in ("style.css", "site.js", "favicon.svg"): shutil.copyfile(HERE / f, OUT / f)
    shutil.copytree(HERE / "fonts", OUT / "fonts")
    css = lambda style, sel: HtmlFormatter(style=style, cssclass="hl").get_style_defs(sel)
    keep = lambda t: "\n".join(l for l in t.splitlines() if ".hl ." in l)
    (OUT / "code.css").write_text(keep(css("xcode", ".hl")) + "\n" + keep(css("github-dark", ':root[data-theme="dark"] .hl')) + "\n")

    order = [s for _, items in NAV for s, _ in items]
    names = {s: n for _, items in NAV for s, n in items}
    refs = [("src/zl_ui.h", "All functions of zerolag-ui", "<p>Everything in <code>src/zl_ui.h</code>, the only header you include. Names start with <code>zl_ui_</code>. Search (press <kbd>/</kbd>) finds each function by name.</p>", "zl_ui_"),
            ("lite/src/zl_lite.h", "All functions of zerolag-ui-lite", "<p>Everything in <code>lite/src/zl_lite.h</code>, for Arduino Uno, Nano and Mega. Names start with <code>zll_</code>.</p>", "zll_")]
    for src, title, intro, prefix in refs:
        url, body, toc, n = header_page(src, title, intro, prefix)
        (OUT / url).write_text(frame(url, title, title + ": the C header as a reference.", f'<article>{body}</article>', toc_html(toc)), encoding="utf-8")
        print(f"{url}: {n} functions")
    for i, src in enumerate(order):
        if not src.endswith(".md"): continue
        text = (ROOT / src).read_text(encoding="utf-8")
        body, tokens = to_html(src, text)
        title = re.search(r"^# (.+)$", text, re.M)[1]
        first = re.search(r"<p>(?!<img)(.*?)</p>", body, re.S)
        desc = html.unescape(re.sub(r"<[^>]+>", "", first[1])).replace("\n", " ")[:200] if first else title
        url = PAGES[src]
        index_page(url, title, body)
        near = "".join(f'<a class="{c}" href="{PAGES[order[j]]}"><small>{t}</small>{html.escape(names[order[j]])}</a>'
                       for j, c, t in ((i - 1, "prev", "Before"), (i + 1, "next", "Next")) if 0 <= j < len(order))
        toc = toc_html(tokens[0]["children"] if len(tokens) == 1 and tokens[0]["level"] == 1 else tokens)
        (OUT / url).write_text(frame(url, title, desc, f'<article>{body}<footer class="near">{near}</footer><p class="edit"><a href="{REPO}/edit/main/{src}">Edit this page on GitHub</a></p></article>', toc), encoding="utf-8")
    home = (HERE / "home.html").read_text(encoding="utf-8").replace("{{studio}}", STUDIO).replace("{{repo}}", REPO)
    home = re.sub(r"<!--c\n(.*?)-->", lambda m: highlight(m[1], CLexer(), fmt), home, flags=re.S)
    home = re.sub(r'src="(screenshots/[^"]+)"', lambda m: f'src="{fix_image("README.md", m[1])}"', home)
    (OUT / "index.html").write_text(frame("index.html", "zerolag-ui: a fast, small UI toolkit in plain C", "UI toolkit in plain C99 for ESP32, STM32, Raspberry Pi, Arduino and phones: 80 widgets, 20 themes, Hindi, Urdu, Bangla and 20+ languages, no malloc.", home, cls="home"), encoding="utf-8")
    (OUT / "404.html").write_text(frame("404.html", "Page not found", "Page not found", '<article><h1>Page not found</h1><p>Search with <kbd>/</kbd>, or start at <a href="getting-started.html">Getting started</a>.</p></article>').replace("<head>", '<head><base href="/zerolag-ui/">'), encoding="utf-8")
    (OUT / "search.json").write_text(json.dumps(index, ensure_ascii=False, separators=(",", ":")), encoding="utf-8")
    (OUT / "sitemap.xml").write_text('<?xml version="1.0" encoding="UTF-8"?><urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9">' + "".join(f"<url><loc>{SITE}{u}</loc></url>" for u in ["", *PAGES.values()]) + "</urlset>")
    (OUT / ".nojekyll").write_text("")
    # every link inside the site must reach a page and a heading
    ids = {f.name: set(re.findall(r'\bid="([^"]+)"', f.read_text(encoding="utf-8"))) for f in OUT.glob("*.html")}
    for f in OUT.glob("*.html"):
        for u in set(re.findall(r'href="([^"]+)"', f.read_text(encoding="utf-8"))):
            if re.match(r"(https?:|mailto:|/)", u): continue
            p, _, frag = html.unescape(u).partition("#")
            p = p or f.name
            if not (OUT / p).exists(): problems.append(f"{f.name}: no page {u}")
            elif frag and p in ids and frag not in ids[p]: problems.append(f"{f.name}: no heading {u}")
    live_demo()
    stamp()
    for p in sorted(set(problems)): print("PROBLEM", p)
    print(f"{len(list(OUT.glob('*.html')))} pages, {len(index)} search entries, {len(problems)} problems -> {OUT}")
    sys.exit(bool(problems))


main()
