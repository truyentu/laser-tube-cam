"""Generate scoped Qt control artwork from vector geometry, not screenshot pixels."""
from pathlib import Path
from PIL import Image, ImageDraw
from math import hypot

root = Path(__file__).resolve().parents[1] / 'src/ui/resources'
scale = 64

def draw_asset(name, size, paint):
    for dpr in (1, 2):
        image = Image.new('RGBA', (size[0]*scale, size[1]*scale))
        paint(ImageDraw.Draw(image), scale)
        # Area coverage avoids Lanczos halos on these small, flat-color controls.
        image = image.resize((size[0]*dpr, size[1]*dpr), Image.Resampling.BOX)
        image.save(root / (name + ('@2x' if dpr == 2 else '') + '.png'))

def draw_radio(name, checked):
    color = (44, 125, 170) if checked else (118, 118, 118)
    for dpr in (1, 2):
        image = Image.new('RGBA', (13*dpr, 13*dpr))
        for y in range(13*dpr):
            for x in range(13*dpr):
                distance = hypot((x+.5)/dpr-6.5, (y+.5)/dpr-6.5)
                # Analytic edge coverage at pixel centers. The 1px ring and
                # 30%-radius dot retain the reviewed geometry at either DPR.
                layers = [(6.5, color), (5.5, (255, 255, 255))]
                if checked:
                    layers.append((13*.3, color))
                premultiplied = [0., 0., 0.]
                opacity = 0.
                for radius, rgb in layers:
                    coverage = max(0., min(1., .5+(radius-distance)*dpr))
                    premultiplied = [c*(1-coverage)+f*coverage
                                     for c, f in zip(premultiplied, rgb)]
                    opacity = opacity*(1-coverage)+coverage
                pixel = tuple(round(c/opacity) for c in premultiplied) + (round(opacity*255),) if opacity else (0,0,0,0)
                image.putpixel((x,y),pixel)
        image.save(root / (name + ('@2x' if dpr == 2 else '') + '.png'))

def chevron(color):
    def paint(draw, s):
        # Open V with butt ends and miter join. The measured 2.05px stroke
        # compensates area coverage at DPR1 while retaining vector geometry.
        # Keep room around diagonal end caps instead of clipping the canvas.
        from math import sqrt
        d = 2.05 / (2 * sqrt(2))
        points = [(1-d, 2+d), (5, 6+2*d), (9+d, 2+d),
                  (9-d, 2-d), (5, 6-2*d), (1+d, 2-d)]
        draw.polygon([(round(x*s), round(y*s)) for x,y in points], fill=color)
    return paint

draw_radio('layer-radio-checked', True)
draw_radio('layer-radio-unchecked', False)
draw_asset('layer-chevron', (10, 8), chevron('#253c4c'))
draw_asset('layer-chevron-disabled', (10, 8), chevron('#c4cdd2'))
