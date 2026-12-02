"""Convert captured LVGL frames and compose the product image. Requires Pillow."""
from pathlib import Path
from PIL import Image, ImageDraw

root = Path(__file__).resolve().parents[1]
screens = root / 'web/assets/screens'
for frame in screens.glob('*.ppm'):
    Image.open(frame).save(frame.with_suffix('.png'))

canvas = Image.new('RGB', (1600, 1000), '#111214')
draw = ImageDraw.Draw(canvas)
for name, x, y, width in [('lock', 44, 44, 1080), ('home', 514, 350, 1020)]:
    height = width * 480 // 800
    draw.rounded_rectangle((x, y, x + width + 32, y + height + 32),
                           radius=26, fill='#0b0d0e', outline='#45494b', width=2)
    frame = Image.open(screens / (name + '.png')).resize((width, height), Image.Resampling.LANCZOS)
    canvas.paste(frame, (x + 16, y + 16))
canvas.save(root / 'web/assets/product.png')
