"""Draws the icon: two pieces on each other with a crown, lines as thin as in the menu of PocketBook. Needs Pillow."""
import os
from PIL import Image, ImageDraw, ImageOps
os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
K = 8
im = Image.new('L', (100 * K, 100 * K), 255)
d = ImageDraw.Draw(im)
W = 3.4
def line(p):
    d.line([(x * K, y * K) for x, y in p], fill=0, width=round(W * K), joint='curve')
    for x, y in (p[0], p[-1]):
        d.ellipse(((x - W / 2) * K, (y - W / 2) * K, (x + W / 2) * K, (y + W / 2) * K), fill=0)
def arc(y, a, b, rx=36, ry=10):
    d.arc(((50 - rx - W / 2) * K, (y - ry - W / 2) * K, (50 + rx + W / 2) * K, (y + ry + W / 2) * K), a, b, fill=0, width=round(W * K))
line([(14, 52), (14, 82)]); line([(86, 52), (86, 82)])
arc(52, 0, 180); arc(67, 0, 180); arc(82, 0, 180)
arc(52, 180, 222); arc(52, 318, 360)
crown = [(32, 46), (27, 18), (40, 30), (50, 11), (60, 30), (73, 18), (68, 46), (32, 46)]
line(crown)
im = im.resize((100, 100), Image.LANCZOS)
im.save('assets/icon.bmp'); ImageOps.invert(im).save('assets/icon_f.bmp')
