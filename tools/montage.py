# montage.py out.jpg cols cellw files...
import sys, os; from PIL import Image, ImageDraw
o, c, w = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]); F = sys.argv[4:]
I = [Image.open(f).convert('RGB') for f in F]; h = max(int(i.height * w / i.width) for i in I)
S = Image.new('RGB', (c * w, -(-len(I) // c) * h)); D = ImageDraw.Draw(S)
for k, i in enumerate(I):
    x, y = k % c * w, k // c * h; S.paste(i.resize((w, int(i.height * w / i.width)), Image.LANCZOS), (x, y)); D.rectangle((x, y, x + 90, y + 13), fill=0); D.text((x + 2, y + 1), os.path.basename(F[k])[:14], fill=(255, 255, 0))
S.save(o, quality=88)
