# python unreal/tools/stage_pics.py : the cards of the places one can travel to, cut from the loading pictures -> Emberfall/Data/icons/stage_<name>.jpg
import os
from PIL import Image
D = os.path.normpath(os.path.dirname(os.path.abspath(__file__)) + '/../Emberfall/Content/Emberfall/Data') + '/'
for n, f, b in (('abbey', 'splash', (.40, .04, .92, .56)), ('belfry', 'load_belfry', (0, 0, 1, 1)), ('cradle', 'load_cradle', (0, 0, 1, 1)), ('cruise', 'load_cruise', (0, 0, 1, 1)), ('walk', 'load_walk', (.18, .18, 1, 1))): i = Image.open(D + f + '.jpg').convert('RGB'); w, h = i.size; i.crop((int(b[0] * w), int(b[1] * h), int(b[2] * w), int(b[3] * h))).resize((640, 360), Image.LANCZOS).save(D + 'icons/stage_' + n + '.jpg', quality=88, subsampling=2)
