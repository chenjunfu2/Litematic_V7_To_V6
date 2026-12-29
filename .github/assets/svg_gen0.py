from PIL import Image
import svgwrite

INPUT = "input.png"
OUTPUT = "output.svg"

# 读取图片，保留透明通道
img = Image.open(INPUT).convert("RGBA")
width, height = img.size
pixels = img.load()

dwg = svgwrite.Drawing(
    OUTPUT,
    size=(f"{width}px", f"{height}px"),
    viewBox=f"0 0 {width} {height}"
)

# 逐行扫描，将连续的相同颜色像素合并
for y in range(height):
    x = 0

    while x < width:
        color = pixels[x, y]

        # 完全透明的像素跳过
        if color[3] == 0:
            x += 1
            continue

        # 寻找同一行连续的相同颜色
        start_x = x

        while x < width and pixels[x, y] == color:
            x += 1

        run_width = x - start_x

        r, g, b, a = color

        hex_color = f"#{r:02X}{g:02X}{b:02X}"

        dwg.add(dwg.rect(
            insert=(start_x, y),
            size=(run_width, 1),
            fill=hex_color,
            fill_opacity=a / 255
        ))

dwg.save()

print(f"生成成功：{OUTPUT}")
print(f"图片尺寸：{width} × {height}")