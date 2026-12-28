# a contact sheet of a run's pictures: python sheet.py <folder> <out.jpg> [columns] [names...]
import sys, os
from PIL import Image, ImageDraw
d, o = sys.argv[1:3]; n = int(sys.argv[3]) if len(sys.argv) > 3 else 3; f = [x for x in sorted(os.listdir(d)) if x.endswith('.png') and (len(sys.argv) < 5 or any(x.startswith(q) for q in sys.argv[4:]))]; w = 1920 // n; h = w * 9 // 16; s = Image.new('RGB', (w * n, h * -(-len(f) // n)))
for i, x in enumerate(f): m = Image.open(os.path.join(d, x)).convert('RGB').resize((w, h)); ImageDraw.Draw(m).text((6, 4), x, fill=(255, 255, 0)); s.paste(m, (i % n * w, i // n * h))
s.save(o, quality=88)
