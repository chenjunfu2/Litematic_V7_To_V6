
from PIL import Image
import numpy as np
import svgwrite

INPUT = "input.png"
OUTPUT = "output.svg"

# =========================
# 网格配置
# =========================

# 每个面的四个角：
# A = 左上角
# B = 右上角
# C = 右下角
# D = 左下角
#
# n = 横向格子数
# m = 纵向格子数

FACES = [
    {
        "name": "top",
        "corners": [
            (16, 64),
            (128, 0),
            (240, 64),
            (128, 128)
        ],
        "n": 8,
        "m": 8
    },
    {
        "name": "left",
        "corners": [
            (16, 64),
            (128, 128),
            (128, 256),
            (16, 192)
        ],
        "n": 8,
        "m": 8
    },
    {
        "name": "right",
        "corners": [
            (128, 128),
            (240, 64),
            (240, 192),
            (128, 256)
        ],
        "n": 8,
        "m": 8
    }
]


def interpolate(A, B, C, D, u, v):
    """计算四边形内部的双线性坐标"""
    return (
        (1-u)*(1-v)*np.array(A) +
        u*(1-v)*np.array(B) +
        u*v*np.array(C) +
        (1-u)*v*np.array(D)
    )


def sample_color(image, x, y, radius=2):
    """采样网格中心附近的平均颜色"""
    h, w, _ = image.shape

    x = int(round(x))
    y = int(round(y))

    x1 = max(0, x-radius)
    x2 = min(w, x+radius+1)
    y1 = max(0, y-radius)
    y2 = min(h, y+radius+1)

    patch = image[y1:y2, x1:x2]

    # 忽略完全透明的像素
    valid = patch[patch[:, :, 3] > 0]

    if len(valid) == 0:
        return (0, 0, 0, 0)

    # 用中位数避免边缘颜色干扰
    color = np.median(valid, axis=0)

    return tuple(int(v) for v in color)


def color_to_hex(color):
    return "#{:02X}{:02X}{:02X}".format(*color[:3])


# =========================
# 读取图片
# =========================

img = Image.open(INPUT).convert("RGBA")
image = np.array(img)

width, height = img.size

dwg = svgwrite.Drawing(
    OUTPUT,
    size=(f"{width}px", f"{height}px"),
    viewBox=f"0 0 {width} {height}"
)

# =========================
# 生成平行四边形色块
# =========================

for face in FACES:

    A, B, C, D = face["corners"]
    n = face["n"]
    m = face["m"]

    for j in range(m):
        for i in range(n):

            # 网格四个顶点
            u0 = i / n
            u1 = (i + 1) / n
            v0 = j / m
            v1 = (j + 1) / m

            p1 = interpolate(A, B, C, D, u0, v0)
            p2 = interpolate(A, B, C, D, u1, v0)
            p3 = interpolate(A, B, C, D, u1, v1)
            p4 = interpolate(A, B, C, D, u0, v1)

            # 中心采样
            center = interpolate(
                A, B, C, D,
                (u0+u1)/2,
                (v0+v1)/2
            )

            color = sample_color(
                image,
                center[0],
                center[1]
            )

            if color[3] == 0:
                continue

            points = [
                tuple(p1),
                tuple(p2),
                tuple(p3),
                tuple(p4)
            ]

            dwg.add(dwg.polygon(
                points=points,
                fill=color_to_hex(color),
                fill_opacity=color[3] / 255,
                stroke="none"
            ))

dwg.save()

print("SVG 生成成功:", OUTPUT)
print("图片尺寸:", width, "x", height)
