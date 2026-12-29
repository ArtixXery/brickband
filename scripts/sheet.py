"""Join pictures into one sheet: python scripts/sheet.py <out.png> <columns> <width> <pictures...>"""
import sys

from PIL import Image

out, columns, width = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
pictures = [Image.open(p).convert("RGB") for p in sys.argv[4:]]
pictures = [p.resize((width, p.height * width // p.width)) for p in pictures]
h = max(p.height for p in pictures)
sheet = Image.new("RGB", (columns * width, h * -(-len(pictures) // columns)))
for i, p in enumerate(pictures):
    sheet.paste(p, (i % columns * width, i // columns * h))
sheet.save(out)
