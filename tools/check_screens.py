"""Plays by random taps with all rules on several displays and takes pictures of the windows in all languages.
Fails when something drawn was not shown on the display or when the application ends by itself."""
import json, os, random, sys
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import make, sim

SIZES = [(1072, 1448), (758, 1024), (1264, 1680), (600, 800), (1404, 1872)]


def storage(name, settings, game=None):
    d = f'build/check/{name}/system/dama'
    os.makedirs(d, exist_ok=True)
    for f in ('game.txt', 'settings.txt'):
        if os.path.exists(f'{d}/{f}'): os.remove(f'{d}/{f}')
    open(f'{d}/settings.txt', 'w', newline='\n').write(settings + '\n')
    if game: open(f'{d}/game.txt', 'w', newline='\n').write(game)
    return dict(SIM_STORAGE=f'build/check/{name}')


def begin(reader, human, k=1, width=1072, level=0):
    """The taps from the first screen of a new game to the board."""
    x = width / 2
    lines = [(x, 905 if reader else 1020)]
    if reader: lines += [(x, 905 if human > 0 else 1020), (x + (level - 2) * 120 * k, 882)]
    return '\n'.join(f'tap {a:.0f} {b * k:.0f}' for a, b in lines + [(x, 1230 if reader else 1022)])


def monkey(job):
    v, size, reader, human, seed = job
    name = f'monkey-{v}-{size[0]}-{reader}{human}'
    env, r, k = storage(name, f'{v} {reader} {human} 0'), random.Random(seed), min(size[0] / 1072, size[1] / 1448)
    lines = [begin(reader, human, k, size[0]), 'wait']
    for i in range(2500):
        # a square and then one on its diagonal: often enough a legal move
        n = 10 if v == 3 else 8
        x, y, d = r.randrange(n), r.randrange(n), r.choice((1, 1, 2, 2, 3))
        to = x + r.choice((-d, d)), y + r.choice((-d, d))
        for a, b in ((x, y), to):
            if 0 <= a < n and 0 <= b < n:
                lines.append(f'tap {size[0] / 2 + ((a + .5) * 840 / n - 420) * k:.0f} {(112 + (b + .5) * 840 / n) * k:.0f}')
        if i % 250 == 249: lines += ['wait', f'shot {name}']
        if i % 900 == 899: lines += [f'tap {size[0] - 40 * k:.0f} {50 * k:.0f}', f'shot {name}', f'tap {size[0] / 2:.0f} {580 * k:.0f}', 'wait']
        if i % 4 == 3: lines.append('wait')
    log = sim.run('\n'.join(lines + ['wait', f'shot {name}']), 'build/check', size, **env)
    moves = 0
    saved = f'build/check/{name}/system/dama/game.txt'
    if os.path.exists(saved): moves = len(open(saved).read().splitlines()) - 3
    return name, f'{moves} moves, {len(log)} updates', [l for l in log if not l.startswith('U ')]


MENU = """{"applications":{"PB_Chess":{"path":"x"},"UR_dama":{}},"view":{"groups":[
{"title":"@General","apps":["PB_Calc"]},{"title":"@Games","apps":["PB_Chess"]},{"title":"@User","apps":["UR_dama"]}]}}"""


def language(lang):
    env = storage('lang-' + lang, '3 1 1 1')
    desktop = f'build/check/lang-{lang}/system/config/desktop'
    os.makedirs(desktop, exist_ok=True)
    for f in ('view.json', 'view.json.dama.bak'):
        if os.path.exists(f'{desktop}/{f}'): os.remove(f'{desktop}/{f}')
    open(f'{desktop}/view.json', 'w').write(MENU)
    s = f'shot {lang}-note\ntap 536 650\n'
    s += f'shot {lang}-new\ntap 536 905\nshot {lang}-colour\ntap 536 905\nshot {lang}-level\ntap 536 1230\ntap 1007 51\nshot {lang}-menu'
    log = [l for l in sim.run(s, 'build/check', SIM_LANG=lang, **env) if not l.startswith('U ')]
    groups = {g['title']: g['apps'] for g in json.load(open(f'{desktop}/view.json', encoding='utf8'))['view']['groups']}
    if groups != {'@General': ['PB_Calc'], '@Games': ['PB_Chess', 'U_dama'], '@User': []}: log.append(f'menu: {groups}')
    if open(f'{desktop}/view.json.dama.bak').read() != MENU: log.append('no backup of the menu')
    return lang, '', log


def resume(kind):
    """The game opened again is the one that was played, also after the application was killed."""
    env = storage('resume-' + kind, '0 0 1 1')
    first, second = f'resume-{kind}-1', f'resume-{kind}-2'
    moves = '' if kind == 'new' else 'tap 379 689\ntap 484 584\ntap 274 374\ntap 169 479\n'
    end = {'home': 'tap 60 50', 'back': 'back', 'kill': 'kill', 'new': 'kill', 'menu': 'tap 1007 51\ntap 536 770'}[kind]
    log = sim.run(f'{begin(0, 1)}\n{moves}shot {first}\n{end}', 'build/check', **env)
    log += sim.run(f'shot {second}\nkill', 'build/check', **env)
    log = [l for l in log if not l.startswith('U ') and l != 'closed']
    a, b = (open(f'build/check/{n}.png', 'rb').read() for n in (first, second))
    if a != b: log.append('another screen after opening again')
    text = open(f'build/check/resume-{kind}/system/dama/game.txt').read()
    if len(text.splitlines()) != (3 if kind == 'new' else 5): log.append('stored: ' + text)
    return 'resume ' + kind, '', log


def back(_):
    """Back goes through the screens of a new game to the game that was open, without one it ends the application."""
    env = storage('back', '0 0 1 1')
    log = sim.run('back\nshot back-none', 'build/check', **env)
    bad = [] if 'closed' in log and not os.path.exists('build/check/back/system/dama/game.txt') else ['not closed without a game']
    new, end = 'tap 1007 51\ntap 536 480\n', '\nkill'
    pages = f'shot back-a\n{new}tap 536 905\ntap 536 905\nback\ntap 536 1370\ntap 536 1020\ntap 536 1370\nshot back-first\nback\nshot back-b'
    bad += [l for l in sim.run(f'{begin(0, 1)}\n{pages}{end}', 'build/check', **env) if not l.startswith('U ')]
    a, b = (open(f'build/check/back-{n}.png', 'rb').read() for n in 'ab')
    if a != b: bad.append('another game after going back')
    sim.run('shot back-start\nkill', 'build/check', **storage('back-start', '0 0 1 1'))
    if open('build/check/back-first.png', 'rb').read() != open('build/check/back-start.png', 'rb').read(): bad.append('not the first question')
    return 'back', '', bad


def splash(_):
    """The first picture goes away by itself and by a tap, the dedication is in Slovak only."""
    bad, pictures = [], {}
    for lang in ('sk', 'en', 'cs'):
        for end in ('wait', 'tap 536 905', 'back'):
            env = storage('splash', '0 1 1 1')
            name = f'splash-{lang}'
            bad += [l for l in sim.run(f'shot {name}\n{end}\nshot {name}-after\nkill', 'build/check', SIM_SPLASH='1', SIM_LANG=lang, **env)
                    if not l.startswith('U ')]
            pictures[lang], after = (open(f'build/check/{n}.png', 'rb').read() for n in (name, name + '-after'))
            sim.run('shot splash-new\nkill', 'build/check', SIM_LANG=lang, **env)
            if after != open('build/check/splash-new.png', 'rb').read(): bad.append(f'{lang} {end}: not the first question')
    if pictures['en'] != pictures['cs'] or pictures['en'] == pictures['sk']: bad.append('dedication')
    return 'splash', '', bad


if __name__ == '__main__':
    os.makedirs('build/check', exist_ok=True)
    sim.build()
    jobs = [(v, SIZES[(v + i) % 5], int(i < 2), 1 if i != 1 else -1, v * 10 + i) for v in range(4) for i in range(3)]
    with ThreadPoolExecutor(make.JOBS) as pool:
        results = list(pool.map(monkey, jobs)) + list(pool.map(language, 'sk cs en de pl fr es it'.split())) + \
            list(pool.map(resume, ('new', 'home', 'back', 'kill', 'menu'))) + [back(0), splash(0)]
    for r in results: print(*r)
    sys.exit(any(r[2] for r in results))
