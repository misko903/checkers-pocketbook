"""Draws the icon: the queen of the built-in chess, the same as king() in src/ui/shapes.cpp, with lines as thick as those
of the icons in the menu of PocketBook. Needs Pillow."""
import math, os
from PIL import Image, ImageDraw, ImageOps
K = 8            # drawn larger and made smaller
W = 3.2          # line, in points of the icon
SCALE = .83      # of the piece, 105 units


class Icon:
    def __init__(self):
        self.im = Image.new('L', (100 * K, 100 * K), 255)
        self.d = ImageDraw.Draw(self.im)

    def shape(self, points):
        p = [((50 + (x - 52.5) * SCALE) * K, (50 + (y - 55.1) * SCALE) * K) for x, y in points]
        self.d.polygon(p, fill=255)
        self.d.line(p + p[:1], fill=0, width=round(W * K))
        for x, y in p:  # round joints
            self.d.ellipse([x - W * K / 2, y - W * K / 2, x + W * K / 2, y + W * K / 2], fill=0)


def both(p):
    """The right side completed by the left one."""
    return p + [(105 - x, y) for x, y in reversed(p)]


def queen():
    i = Icon()
    # only the part of the ball between the points of the crown: more would melt together in this size
    i.shape(both([(52.5 + 23.7 * math.sin(a / 20), 37.9 - 23.7 * math.cos(a / 20)) for a in range(20)] + [(66, 50)]))
    i.shape(both([(52.5, 9.4), (60.7, 32.6), (73.7, 13.9), (71.3, 35.4), (83.6, 23.1), (67.4, 56)]))
    i.shape(both([(52.5 + 11.3 + 1.6 * t + 5.3 * t * t, 62 + 26 * t) for t in (k / 10 for k in range(11))]))
    i.shape(both([(67.4, 56), (63.8, 62)]))
    i.shape(both([(52.5 + 18.8 + 9 * math.sin(a / 8 * math.pi / 2), 97 - 9 * math.cos(a / 8 * math.pi / 2)) for a in range(9)] +
                 [(80.3, 100.7)]))
    return i.im.resize((100, 100), Image.LANCZOS)


if __name__ == '__main__':
    os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    im = queen()
    im.save('assets/icon.bmp')
    ImageOps.invert(im).save('assets/icon_f.bmp')
    im.save('docs/icon.png')
