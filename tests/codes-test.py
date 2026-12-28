#!/usr/bin/env python3
"""Reads every QR code and barcode that test_code draws with a real reader (zxing-cpp).
Part of zerolag-ui. (c) 2026 Araham Abeddin.   pip install zxing-cpp pillow"""
import subprocess, sys, tempfile, pathlib
try:
    import zxingcpp
    from PIL import Image
except ImportError:
    print("no zxing-cpp / pillow: the codes are not read back"); sys.exit(0)
QR = ["https://araham7.github.io/zerolag-ui/", "0123456789012345", "HELLO WORLD $%*+-./:", "WIFI:T:WPA;S:Ghar;P:secret 12;;", "नमस्ते", "A", "z" * 1200]
BC = ["Zerolag-UI 42", "12345678", "AB123456x", "8901234567890", "96385074", "PUMP-12", "12345"]
d = pathlib.Path(tempfile.mkdtemp())
subprocess.run([str(pathlib.Path(__file__).parent.parent / "build/test_code"), str(d)], check=True, stdout=subprocess.DEVNULL)
bad = n = 0
for p in sorted(d.glob("*.png")):
    k = p.stem.split("-"); want = (QR if k[0] == "qr" else BC)[int(k[1])]
    got = [r.text for r in zxingcpp.read_barcodes(Image.open(p).convert("RGB"))]
    n += 1
    if want not in got: bad += 1; print("FAIL", p.name, want[:40], got[:2])
print(f"codes: {n} read back, {bad} failed"); sys.exit(bad > 0)
