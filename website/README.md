# The website

[araham7.github.io/zerolag-ui](https://araham7.github.io/zerolag-ui/) is made from the Markdown files of this repository. Change a file in `docs/` or `tutorials/`, push, and the site follows.

```mermaid
flowchart LR
    M["README, docs/, tutorials/,<br/>lite/ (Markdown)"] --> B["website/build.py"]
    H["src/zl_ui.h, zl_lite.h"] -->|"all functions"| B
    L["website/live.c + src/"] -->|"zig cc"| W["live.wasm<br/>the demo you can touch"]
    B --> S["build/site"]
    W --> S
    S --> P["GitHub Pages<br/>.github/workflows/pages.yml"]
```

```sh
pip install markdown pygments ziglang
python3 website/check_code.py                      # compiles the C examples of the guides
python3 website/build.py                           # writes build/site
node website/check_demo.mjs build/site/live.wasm    # every screen of the live demo draws and reacts
python3 -m http.server -d build/site 8000          # then open http://localhost:8000
```

- **New page**: add the Markdown file and one line to `NAV` in `build.py`.
- **New demo screen**: add a function to `PAGES` in `live.c` and an option in `home.html`.
- The build stops on a broken link, a missing heading or a missing picture.
- Diagrams are drawn in the reader's browser by [mermaid](https://mermaid.js.org) (MIT), loaded from jsDelivr. Fonts: Barlow and JetBrains Mono (SIL Open Font License 1.1, in `fonts/`).
