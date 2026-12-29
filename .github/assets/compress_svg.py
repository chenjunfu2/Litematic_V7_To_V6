# compress_svg.py
import re
import sys
import base64
from collections import OrderedDict
import xml.etree.ElementTree as ET

SVG_NS = "{http://www.w3.org/2000/svg}"

def fmt(v):
    if abs(v - round(v)) < 1e-9:
        return str(int(round(v)))
    return f"{v:.3f}".rstrip("0").rstrip(".")

def polygon_to_d(points):
    nums = [float(x) for x in re.findall(r"-?\d+(?:\.\d+)?", points)]
    pts = list(zip(nums[0::2], nums[1::2]))
    x0, y0 = pts[0]
    segs = []
    px, py = x0, y0
    for x, y in pts[1:]:
        segs.append(f"{fmt(x - px)} {fmt(y - py)}")
        px, py = x, y
    return f"M{fmt(x0)} {fmt(y0)}l" + " ".join(segs) + "z"

def compress_svg_string(svg_text):
    svg_text = svg_text.lstrip("\ufeff").strip()
    svg_text = re.sub(r"<\?xml[^>]*\?>", "", svg_text, flags=re.S).strip()
    root = ET.fromstring(svg_text)

    groups = OrderedDict()
    for poly in root.iter(SVG_NS + "polygon"):
        fill = poly.get("fill")
        points = poly.get("points")
        if not fill or not points:
            continue
        groups.setdefault(fill, []).append(polygon_to_d(points))

    out = ['<svg xmlns="http://www.w3.org/2000/svg" '
           'viewBox="0 0 256 256" width="16" height="16">']
    for fill, ds in groups.items():
        out.append(f'<path fill="{fill}" d="{"".join(ds)}"/>')
    out.append("</svg>")
    return "".join(out)

def is_dataurl(s):
    return s.startswith("data:image/svg+xml;base64,")

def process(src):
    src = src.lstrip("\ufeff").strip()
    if is_dataurl(src):
        m = re.match(r"^data:image/svg\+xml;base64,(.*)$", src, re.S)
        raw = base64.b64decode(m.group(1)).decode("utf-8")
        compact = compress_svg_string(raw)
        b64 = base64.b64encode(compact.encode("utf-8")).decode("ascii")
        return "data:image/svg+xml;base64," + b64
    else:
        return compress_svg_string(src)

if __name__ == "__main__":
    if len(sys.argv) != 2:
        print("用法: python compress_svg.py <input>")
        sys.exit(1)
    with open(sys.argv[1], "r", encoding="utf-8") as f:
        src = f.read()
    result = process(src)
    # 输出到 stdout（可直接重定向到文件）
    sys.stdout.write(result)
    if not result.endswith("\n"):
        sys.stdout.write("\n")