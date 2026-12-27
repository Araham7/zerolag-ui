#!/usr/bin/env python3
"""check_code.py: compiles every C example of the guides, so the website never shows code
that does not build. Part of zerolag-ui. (c) 2026 Araham Abeddin
Use: website/check_code.py   (needs cc)"""
import pathlib, re, subprocess, sys, tempfile

ROOT = pathlib.Path(__file__).resolve().parent.parent
n = bad = 0
sources = [(ROOT / "website/home.html", r"^\s*<div><!--c\n(.*?)^-->")] + [(ROOT / "docs" / f"{n}.md", r"^```c\n(.*?)^```") for n in ("getting-started", "layout-and-events", "recipes")]
for path, pattern in sources:
    for code in re.findall(pattern, path.read_text(encoding="utf-8"), re.S | re.M):
        n += 1
        with tempfile.NamedTemporaryFile("w", suffix=".c", encoding="utf-8") as f:
            f.write(code if '#include' in code else '#include "zl_ui.h"\n' + code); f.flush()
            r = subprocess.run(["cc", "-std=c99", "-Wall", "-Wextra", "-Werror", "-Wno-missing-field-initializers",
                                "-fsyntax-only", f"-I{ROOT / 'src'}", f.name], capture_output=True, text=True)
        if r.returncode:
            bad += 1
            print(f"{path.name}, example {n}:\n{r.stderr}")
print(f"{n} examples, {bad} do not compile")
sys.exit(bool(bad))
