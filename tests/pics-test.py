#!/usr/bin/env python3
"""Pictures of every kind made with Pillow, read by zerolag-ui, compared pixel by pixel.
Part of zerolag-ui. (c) 2026 Araham Abeddin.   pip install pillow"""
import struct, subprocess, sys, tempfile, pathlib, zlib
try: from PIL import Image
except ImportError: print("no pillow: picture files are not tested"); sys.exit(0)
d = pathlib.Path(tempfile.mkdtemp()); root = pathlib.Path(__file__).parent.parent
W, H = 61, 47
rgba = Image.new("RGBA", (W, H)); rgba.putdata([((x * 4) & 255, (y * 5) & 255, (x * y) & 255, 255 if x < 40 else (y * 5) & 255) for y in range(H) for x in range(W)])
rgb = rgba.convert("RGB"); soft = Image.new("RGB", (W, H)); soft.putdata([(x * 4, y * 5, 128 + (x + y) // 2) for y in range(H) for x in range(W)])
files = {}
def add(name, im, ref=None, tol=0, **k): im.save(d / name, **k); files[name] = ((ref or im).convert("RGBA"), tol)
add("rgba.png", rgba); add("rgb.png", rgb); add("gray.png", rgb.convert("L")); add("la.png", rgba.convert("LA")); add("pal.png", rgb.quantize(200)); add("pal4.png", rgb.quantize(13), bits=4); add("pal2.png", rgb.quantize(4), bits=2); add("one.png", rgb.convert("1")); add("stored.png", rgb, compress_level=0); add("fast.png", rgb, compress_level=1)
g16 = Image.new("I;16", (W, H)); g16.putdata([(x * 1000 + y) & 65535 for y in range(H) for x in range(W)]); g16.save(d / "g16.png"); files["g16.png"] = (Image.frombytes("L", (W, H), bytes(((x * 1000 + y) & 65535) >> 8 for y in range(H) for x in range(W))).convert("RGBA"), 0)
def adam7(im, n):                                                        # Pillow writes no interlaced PNG
    px, raw = im.convert("RGBA").load(), b""
    for ox, oy, dx, dy in [(0, 0, 8, 8), (4, 0, 8, 8), (0, 4, 4, 8), (2, 0, 4, 4), (0, 2, 2, 4), (1, 0, 2, 2), (0, 1, 1, 2)]:
        for y in range(oy, im.height, dy):
            r = b"".join(bytes(px[x, y]) for x in range(ox, im.width, dx))
            if r: raw += b"\0" + r
    ch = lambda t, b: struct.pack(">I", len(b)) + t + b + struct.pack(">I", zlib.crc32(t + b))
    z = zlib.compress(raw); (d / n).write_bytes(b"\x89PNG\r\n\x1a\n" + ch(b"IHDR", struct.pack(">IIBBBBB", im.width, im.height, 8, 6, 0, 0, 1)) + ch(b"IDAT", z[:100]) + ch(b"IDAT", z[100:]) + ch(b"IEND", b"")); files[n] = (im.convert("RGBA"), 0)
adam7(rgba, "lace.png"); adam7(rgba.crop((0, 0, 3, 2)), "small-lace.png")
for q, s in ((95, 0), (90, 1), (80, 2)):
    soft.save(d / f"j{s}.jpg", quality=q, subsampling=s); files[f"j{s}.jpg"] = (Image.open(d / f"j{s}.jpg").convert("RGBA"), 3 if s == 0 else 14)
soft.convert("L").save(d / "gray.jpg", quality=90); files["gray.jpg"] = (Image.open(d / "gray.jpg").convert("RGBA"), 2)
soft.save(d / "rst.jpg", quality=95, subsampling=0, restart_marker_blocks=3); files["rst.jpg"] = (Image.open(d / "rst.jpg").convert("RGBA"), 3); soft.save(d / "opt.jpg", quality=95, subsampling=0, optimize=True); files["opt.jpg"] = (Image.open(d / "opt.jpg").convert("RGBA"), 3)
add("a.bmp", rgb); add("p.bmp", rgb.quantize(100)); add("one.bmp", rgb.convert("1")); add("x.bmp", rgba, rgb)   # the 4th byte of such a file means nothing
add("g.gif", rgb.quantize(256)); add("g2.gif", rgb.quantize(5))
for s in (0, 1, 2):                                                      # progressive JPEG and WebP
    soft.save(d / f"p{s}.jpg", quality=92, subsampling=s, progressive=True); files[f"p{s}.jpg"] = (Image.open(d / f"p{s}.jpg").convert("RGBA"), 3 if s == 0 else 14)
soft.convert("L").save(d / "pg.jpg", quality=90, progressive=True); files["pg.jpg"] = (Image.open(d / "pg.jpg").convert("RGBA"), 2)
try:
    soft.save(d / "w.webp", quality=90); files["w.webp"] = (Image.open(d / "w.webp").convert("RGBA"), 14)
    add("wl.webp", rgb, lossless=True); rgba.save(d / "wa.webp", lossless=True, exact=True); files["wa.webp"] = (Image.open(d / "wa.webp").convert("RGBA"), 0)
except (KeyError, OSError): print("this Pillow has no WebP: not tested")
args = []
for n in files: args += [str(d / n), str(d / (n + ".raw"))]
print(subprocess.run([str(root / "build/test_pic"), *args], capture_output=True, text=True, check=True).stdout, end="")
bad = 0
for n, (ref, tol) in files.items():
    p = d / (n + ".raw")
    if not p.exists(): bad += 1; print("FAIL", n, "not read"); continue
    b = p.read_bytes(); w, h = struct.unpack("<II", b[:8]); got = Image.frombytes("RGBA", (w, h), b[8:], "raw", "BGRA")
    if (w, h) != ref.size: bad += 1; print("FAIL", n, w, h); continue
    worst = max((max(abs(a - c) for a, c in zip(x, y)) if y[3] else 0) for x, y in zip(got.get_flattened_data() if hasattr(got, 'get_flattened_data') else got.getdata(), ref.get_flattened_data() if hasattr(ref, 'get_flattened_data') else ref.getdata()))
    if worst > tol: bad += 1; print("FAIL", n, "differs by", worst)
print(f"pictures: {len(files)} files read back, {bad} failed"); sys.exit(bad > 0)
