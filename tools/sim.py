"""Runs the application on this computer and saves its screens: python tools/sim.py <script> <folder>
Shows only what the application asked the display to update. Needs Pillow and Roboto-Regular.ttf (ROBOTO=<file>)."""
import os, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import make
from PIL import Image, ImageDraw, ImageFont
root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
os.chdir(root)
FONT = os.environ.get('ROBOTO', r'C:\Windows\Fonts\Roboto-Regular.ttf')
fonts = {}
font = lambda s: fonts.setdefault(s, ImageFont.truetype(FONT, s))


def build():
    os.makedirs('build', exist_ok=True)
    big = font(1000)
    with open('build/roboto.txt', 'w') as f:
        for c in list(range(32, 0x180)) + [0x2019, 0x2026]:
            f.write(f'{c} {round(big.getlength(chr(c)))}\n')
    make.program('sim', make.CORE + ['src/ui/' + f for f in ('app.cpp', 'shapes.cpp', 'files.cpp', 'platform_sim.cpp')])


def run(script, folder, size=(1072, 1448), **env):
    e = dict(os.environ, SIM_SIZE='%dx%d' % size, **env)
    p = subprocess.run([os.path.abspath('build/sim.exe')], input=script.encode(), stdout=subprocess.PIPE, env=e, check=True)
    frame, screen = Image.new('L', size, 255), Image.new('L', size, 128)
    draw, log = ImageDraw.Draw(frame), []
    for line in p.stdout.decode('utf8').splitlines():
        a = line.split(' ', 5)
        if a[0] == 'F':
            x, y, w, h, g = map(int, a[1:])
            draw.rectangle((x, y, x + w - 1, y + h - 1), fill=g)
        elif a[0] == 'B':
            x, y, w, h = map(int, a[1:5])
            frame.paste(Image.frombytes('L', (w, h), bytes.fromhex(a[5])), (x, y))
        elif a[0] == 'T':
            x, y, s, g = map(int, a[1:5])
            draw.text((x, y), a[5], font=font(s), anchor='lm', fill=g)
        elif a[0] == 'U':
            x, y, w, h = map(int, a[1:5])
            screen.paste(frame.crop((x, y, x + w, y + h)), (x, y))
            log.append(line)
        elif a[0] == 'S':
            screen.save(os.path.join(folder, a[1] + '.png'))
            if screen.tobytes() != frame.tobytes():
                log.append(f'NOT SHOWN at {a[1]}: {frame.getbbox()}')
        else:
            log.append(line)
    return log


if __name__ == '__main__':
    build()
    os.makedirs(sys.argv[2], exist_ok=True)
    print('\n'.join(run(open(sys.argv[1]).read(), sys.argv[2])))
