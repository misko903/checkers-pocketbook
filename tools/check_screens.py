"""Plays by random taps with all rules on several displays and takes pictures of the windows in all languages.
Fails when something drawn was not shown on the display or when the application ends by itself."""
import json, os, random, sys
from concurrent.futures import ThreadPoolExecutor
from PIL import Image
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import make, sim

SIZES = [(1072, 1448), (758, 1024), (1264, 1680), (600, 800), (1404, 1872)]


ITEMS = 'new undo hint review rules settings stats save quit about'.split()
def item(name, hints=False): return f'tap 536 {363 + 96 * [i for i in ITEMS if hints or i != "hint"].index(name)}'
def menu(name=None, hints=False): return 'tap 1007 51' + ('\n' + item(name, hints) if name else '')
def same(a, b): return open(f'build/check/{a}.png', 'rb').read() == open(f'build/check/{b}.png', 'rb').read()


def counted(name):
    """Won, won with a hint, lost and drawn games of all levels."""
    return [int(n) for n in open(f'build/check/{name}/system/dama/stats.txt').read().split()[2:]]


def storage(name, settings, game=None, notes=True, board=0, hints=0):
    d = f'build/check/{name}/system/dama'
    os.makedirs(d, exist_ok=True)
    for f in ('game.txt', 'settings.txt'):
        if os.path.exists(f'{d}/{f}'): os.remove(f'{d}/{f}')
    open(f'{d}/settings.txt', 'w', newline='\n').write(settings + '\n' + f'notes {int(notes)}\nboard {board}\nhints {hints}\n')
    if game: open(f'{d}/game.txt', 'w', newline='\n').write(game)
    return dict(SIM_STORAGE=f'build/check/{name}')


def begin(reader, human, k=1, width=1072, level=0):
    """The taps from the first screen of a new game to the board."""
    x = width / 2
    lines = [(x, 905 if reader else 1020)]
    if reader: lines += [(x, 905 if human > 0 else 1020), (x + (level - 1.5) * 120 * k, 752)]
    return '\n'.join(f'tap {a:.0f} {b * k:.0f}' for a, b in lines + [(x, 1230 if reader else 1152)])


def monkey(job):
    v, size, reader, human, seed, notes = job
    side = 840 if notes else 960
    name = f'monkey-{v}-{size[0]}-{reader}{human}{"" if notes else "-plain"}'
    env, r, k = storage(name, f'{v} {reader} {human} 0', notes=notes, board=v % 3), random.Random(seed), min(size[0] / 1072, size[1] / 1448)
    lines = [begin(reader, human, k, size[0]), 'wait']
    top = 112 * k if notes else 101 * k + (size[1] - (101 + side) * k) / 2
    for i in range(2500):
        # a square and then one on its diagonal: often enough a legal move
        n = 10 if v == 3 else 8
        x, y, d = r.randrange(n), r.randrange(n), r.choice((1, 1, 2, 2, 3))
        to = x + r.choice((-d, d)), y + r.choice((-d, d))
        for a, b in ((x, y), to):
            if 0 <= a < n and 0 <= b < n:
                lines.append(f'tap {size[0] / 2 + ((a + .5) * side / n - side / 2) * k:.0f} {top + (b + .5) * side / n * k:.0f}')
        if i % 250 == 249: lines += ['wait', f'shot {name}']
        if i % 900 == 899: lines += [f'tap {size[0] - 40 * k:.0f} {50 * k:.0f}', f'shot {name}', f'tap {size[0] - 40 * k:.0f} {50 * k:.0f}', 'wait']
        if i % 4 == 3: lines.append('wait')
    log = sim.run('\n'.join(lines + ['wait', f'shot {name}']), 'build/check', size, **env)
    moves = 0
    saved = f'build/check/{name}/system/dama/game.txt'
    if os.path.exists(saved): moves = len(open(saved).read().splitlines()) - 3
    return name, f'{moves} moves, {len(log)} updates', [l for l in log if not l.startswith('U ')]


LAST = 'c1', 'a3'  # the move that ends the game in tests/last-move.txt
MENU = """{"applications":{"PB_Chess":{"path":"x"},"UR_dama":{}},"view":{"groups":[
{"title":"@General","apps":["PB_Calc"]},{"title":"@Games","apps":["PB_Chess"]},{"title":"@User","apps":["UR_dama"]}]}}"""


def language(lang):
    env = storage('lang-' + lang, '3 1 1 1')
    desktop = f'build/check/lang-{lang}/system/config/desktop'
    os.makedirs(desktop, exist_ok=True)
    for f in ('view.json', 'view.json.dama.bak'):
        if os.path.exists(f'{desktop}/{f}'): os.remove(f'{desktop}/{f}')
    open(f'{desktop}/view.json', 'w').write(MENU)
    s = [f'shot {lang}-note', 'tap 536 650', f'shot {lang}-new', 'tap 536 905', f'shot {lang}-colour', 'tap 536 905', f'shot {lang}-level',
         *[l for v in range(4) for l in ('tap 536 1005', f'shot {lang}-rules{v}', 'tap 536 1385', 'tap 842 934')], 'tap 842 1120', f'shot {lang}-fewer', 'tap 230 1120',
         'tap 536 1230', f'shot {lang}-board', menu(), f'shot {lang}-menu', item('settings')]
    for i in range(3): s += [f'shot {lang}-settings{i}', 'tap 906 725']
    s += ['tap 906 580', 'tap 906 870', f'shot {lang}-settings3', 'tap 166 580', 'tap 536 1015', menu(), f'shot {lang}-menu2', item('stats', True), f'shot {lang}-stats', 'tap 536 930',
          menu('about', True), f'shot {lang}-about', 'tap 750 1100', f'shot {lang}-market', 'tap 536 1100', menu('hint', True), f'shot {lang}-wait', 'wait',
          f'shot {lang}-hint', 'tap 536 1300', f'shot {lang}-closed']
    log = [l for l in sim.run('\n'.join(s), 'build/check', SIM_LANG=lang, **env) if not l.startswith('U ')]
    if not same(f'{lang}-board', f'{lang}-hint') and same(f'{lang}-wait', f'{lang}-hint'): log.append('no hint')
    # tapping outside of the board does nothing, the hint stays
    if not same(f'{lang}-hint', f'{lang}-closed'): log.append('the hint is gone')
    if same(f'{lang}-about', f'{lang}-market'): log.append('nothing said about the missing market')
    groups = {g['title']: g['apps'] for g in json.load(open(f'{desktop}/view.json', encoding='utf8'))['view']['groups']}
    if groups != {'@General': ['PB_Calc'], '@Games': ['PB_Chess', 'U_dama'], '@User': []}: log.append(f'menu: {groups}')
    if open(f'{desktop}/view.json.dama.bak').read() != MENU: log.append('no backup of the menu')
    return lang, '', log


def resume(kind):
    """The game opened again is the one that was played, also after the application was killed."""
    env = storage('resume-' + kind, '0 0 1 1')
    first, second = f'resume-{kind}-1', f'resume-{kind}-2'
    moves = '' if kind == 'new' else 'tap 379 689\ntap 484 584\ntap 274 374\ntap 169 479\n'
    end = {'home': 'tap 60 50', 'back': 'back', 'kill': 'kill', 'new': 'kill', 'menu': menu('save')}[kind]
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
    new, end = menu('new') + '\n', '\nkill'
    pages = f'shot back-a\n{new}tap 536 905\ntap 536 905\nback\ntap 536 1370\ntap 536 1020\ntap 536 1370\nshot back-first\nback\nshot back-b'
    bad += [l for l in sim.run(f'{begin(0, 1)}\n{pages}{end}', 'build/check', **env) if not l.startswith('U ')]
    a, b = (open(f'build/check/back-{n}.png', 'rb').read() for n in 'ab')
    if a != b: bad.append('another game after going back')
    sim.run('shot back-start\nkill', 'build/check', **storage('back-start', '0 0 1 1'))
    if open('build/check/back-first.png', 'rb').read() != open('build/check/back-start.png', 'rb').read(): bad.append('not the first question')
    return 'back', '', bad


def runner(env, bad):
    def run(*script):
        log = sim.run('\n'.join(script), 'build/check', **env)
        bad.extend(l for l in log if not l.startswith('U ') and l not in ('closed', 'market'))
        return log
    return run


def notes(_):
    """Without the moves the board stands in the middle, also after opening again or leaving without saving, and comes back."""
    bad = []
    run, switch = runner(storage('notes', '0 0 1 1'), bad), [menu('settings'), 'tap 906 580', 'tap 536 1015']
    run(begin(0, 1), 'tap 379 689', 'tap 484 584', 'shot notes-1', *switch, 'shot notes-2', 'kill')
    run('shot notes-3', menu('quit'))
    run('shot notes-4', *switch, 'shot notes-5', 'kill')
    if same('notes-1', 'notes-2') or not same('notes-2', 'notes-3') or not same('notes-3', 'notes-4') or not same('notes-1', 'notes-5'):
        bad.append('the board is elsewhere')
    dark = [y for y, row in enumerate(Image.open('build/check/notes-2.png').crop((60, 110, 61, 1448)).tobytes(), 110) if row < 255]
    if abs(dark[0] + dark[-1] - 101 - 1448) > 3: bad.append(f'not in the middle: {dark[0]} to {dark[-1]}')
    return 'notes', '', bad


def seats(_):
    """Two players: the board turns after every move, or black pieces are upside down."""
    bad, first, reply = [], ['tap 379 689', 'tap 484 584'], ['tap 379 689', 'tap 484 584']
    for v in (1, 2):
        env = storage(f'seats-{v}', '0 0 1 1')
        run = runner(env, bad)
        run(begin(0, 1), menu('settings'), *['tap 906 725'] * v, 'tap 536 1015', *first, f'shot seats-{v}', *(reply if v == 1 else []), 'kill')
        run(f'shot seats-{v}-again', 'kill')
        moves = len(open(f'build/check/seats-{v}/system/dama/game.txt').read().splitlines()) - 3
        if moves != (2 if v == 1 else 1): bad.append(f'{moves} moves with {v}')  # the same taps are a move of the other side
        if (v == 2) != same(f'seats-{v}', f'seats-{v}-again'): bad.append(f'seats {v} not kept')
    return 'seats', '', bad


def hint(_):
    """A hint changes only the picture, a tap on the board takes it away."""
    bad = []
    run = runner(storage('hint', '0 0 1 1', hints=1), bad)
    run(begin(0, 1), 'shot hint-1', menu('hint', True), 'shot hint-2', 'tap 379 689', 'shot hint-3', 'wait', 'shot hint-4', 'tap 169 169', 'shot hint-5', 'kill')
    if not same('hint-2', 'hint-3') or same('hint-3', 'hint-4') or not same('hint-1', 'hint-5'): bad.append('hint')
    # switched off it goes away and the key gives none
    run('next', 'wait', 'shot hint-6', menu('settings', True), 'tap 166 870', 'tap 536 1015', 'shot hint-7', 'next', 'wait', 'shot hint-8', 'kill')
    if same('hint-1', 'hint-6') or not same('hint-1', 'hint-7') or not same('hint-1', 'hint-8'): bad.append('hint switched off')
    if len(open('build/check/hint/system/dama/game.txt').read().splitlines()) != 3: bad.append('the hint was played')
    return 'hint', '', bad


def stats(_):
    """A finished game is counted once, undo takes it back."""
    game = 'dama 1\n' + open('tests/last-move.txt').read()
    bad, file = [], 'build/check/stats/system/dama/stats.txt'
    env = storage('stats', '0 1 1 1', game)
    if os.path.exists(file): os.remove(file)
    counts, run = [], runner(env, bad)
    def square(name): return f'tap {116 + 105 * (ord(name[0]) - 97) + 52} {112 + 105 * (8 - int(name[1])) + 52}'
    last = [square(n) for n in LAST]
    run(*last, 'shot stats-over', 'kill')
    counts.append(counted('stats'))
    run('kill')  # the finished game opened again
    counts.append(counted('stats'))
    storage('stats', '0 1 1 1', game)
    run(*last, 'tap 250 680', menu('undo'), 'kill')
    counts.append(counted('stats'))
    if [sum(c) for c in counts] != [1, 1, 1] or any(c[8] != 1 for c in counts): bad.append(f'{counts}')
    # left without saving the game is open again, so its end does not count, also after another game was begun
    for more in ([], [menu('new'), begin(1, 1)]):
        storage('stats', '0 1 1 1', game)
        os.remove(file)
        run(*last, 'tap 250 680', *more, menu('quit'))
        left = sum(counted('stats'))
        if left or open('build/check/stats/system/dama/game.txt').read() != game: bad.append(f'without saving: {left} counted')
        run(*last, 'kill')
        if sum(counted('stats')) != 1: bad.append('played again: not counted once')
    return 'stats', '', bad


def review(_):
    """The moves are shown one after another by buttons, keys and taps on the written ones; the game stays as it is."""
    bad = []
    for notes in (True, False):
        n = 'review' + ('' if notes else '-plain')
        env = storage(n, '0 1 1 1', 'dama 1\n' + open('tests/last-move.txt').read(), notes)
        before = open(f'build/check/{n}/system/dama/game.txt').read()
        runner(env, bad)(f'shot {n}-game', menu('review'), f'shot {n}-last', *['tap 206 1398'] * 3, f'shot {n}-back', *['next'] * 5, f'shot {n}-last2',
            'previous', 'previous', 'previous', f'shot {n}-back2', *['previous'] * 99, f'shot {n}-start', 'tap 536 1398', f'shot {n}-game2',
            *(['tap 180 1330', f'shot {n}-tapped', 'back', f'shot {n}-game3'] if notes else []), 'kill')
        if not same(n + '-last', n + '-last2') or not same(n + '-back', n + '-back2') or not same(n + '-game', n + '-game2'): bad.append(n)
        if same(n + '-last', n + '-back') or same(n + '-back', n + '-start') or same(n + '-game', n + '-last'): bad.append(n + ' does not move')
        if notes and (same(n + '-tapped', n + '-game') or not same(n + '-game', n + '-game3')): bad.append(n + ' by a tap')
        if open(f'build/check/{n}/system/dama/game.txt').read() != before: bad.append(n + ' changed the game')
    return 'review', '', bad


def waiting(_):
    """The reader answers only after the review of the game ends."""
    bad = []
    env = storage('waiting', '0 1 1 -1')
    game = 'build/check/waiting/system/dama/game.txt'
    move = ['tap 379 689', 'tap 484 584', 'tap 180 1042']
    runner(env, bad)(begin(1, 1), *move, 'tick', 'pause', 'tick', 'tick', 'shot waiting-review', 'kill')
    if len(open(game).read().splitlines()) != 4: bad.append('a move during the review')
    env = storage('waiting', '0 1 1 -1')
    runner(env, bad)(begin(1, 1), *move, 'tick', 'pause', 'tick', 'back', 'wait', 'kill')
    if len(open(game).read().splitlines()) != 5: bad.append('no move after the review')
    return 'waiting', '', bad


def fewer(_):
    """Men missing at the start are stored with the game."""
    bad = []
    for taps, side, key in ((1, 842, '1'), (3, 842, '3'), (2, 230, '-2')):
        env = storage('fewer', '0 0 1 1')
        runner(env, bad)('tap 536 1020', *[f'tap {side} 1042'] * taps, 'tap 536 1152', f'shot fewer{key}', 'kill')
        line = open('build/check/fewer/system/dama/game.txt').read().splitlines()[1]
        if line != '0 0 1 1 ' + key: bad.append(line)
        runner(env, bad)('shot fewer-again', 'kill')
        if not same(f'fewer{key}', 'fewer-again'): bad.append('another board')
    return 'fewer', '', bad


def confirm(_):
    """A game in progress is given up only after a question; one without a move or a finished one without it."""
    bad, file = [], 'build/check/confirm/system/dama/game.txt'
    run, new = runner(storage('confirm', '0 0 1 1'), bad), [menu('new'), 'tap 536 1020']
    run(begin(0, 1), 'shot confirm-empty', *new, 'tap 536 1152', 'shot confirm-none', 'tap 379 689', 'tap 484 584', 'shot confirm-game', *new,
        'tap 842 1042', 'shot confirm-page', 'tap 536 1152', 'shot confirm-ask', 'tap 321 680', 'shot confirm-page2', 'tap 536 1152', 'back',
        'shot confirm-page3', 'back', 'back', 'shot confirm-game2', 'kill')
    if not same('confirm-empty', 'confirm-none'): bad.append('asked without a move')
    if same('confirm-game', 'confirm-ask') or not same('confirm-game', 'confirm-game2') or len(open(file).read().splitlines()) != 4: bad.append('the game is lost')
    if not same('confirm-page', 'confirm-page2') or not same('confirm-page', 'confirm-page3'): bad.append('the choices are lost')
    run(*new, 'tap 536 1152', 'tap 751 680', 'shot confirm-new', 'kill')
    if len(open(file).read().splitlines()) != 3 or not same('confirm-new', 'confirm-empty'): bad.append('no new game')
    return 'confirm', '', bad


def why(_):
    """A piece that cannot move says why until the next tap."""
    bad = []
    run = runner(storage('why', '0 0 1 1'), bad)
    run(begin(0, 1), 'shot why-1', 'tap 379 899', 'shot why-2', 'tap 536 1300', 'tap 169 479', 'shot why-3', 'tap 379 689', 'shot why-4', 'tap 484 584',
        'tap 693 374', 'tap 589 479', 'shot why-5', 'tap 169 689', 'shot why-6', 'kill')
    if same('why-1', 'why-2') or not same('why-1', 'why-3') or same('why-5', 'why-6'): bad.append('why')
    return 'why', '', bad


def beside(_):
    """A tap beside a window closes it, one into it between the buttons does not."""
    bad = []
    run = runner(storage('beside', '0 0 1 1'), bad)
    run(begin(0, 1), 'shot beside-game')
    for name in ('', 'settings', 'stats', 'about'):
        inside = 'tap 536 305' if not name else 'tap 536 440'
        run(menu(name), 'shot beside-1', inside, 'shot beside-2', 'tap 30 1200', 'shot beside-3', 'kill')
        if not same('beside-1', 'beside-2') or not same('beside-game', 'beside-3'): bad.append(name or 'menu')
    return 'beside', '', bad


def keys(_):
    """The keys of the reader: a move back and again, a hint without one to repeat, the end of a game again, Menu and Home."""
    bad = []
    env = storage('keys', '0 0 1 1', hints=1)
    log = runner(env, bad)(begin(0, 1), 'shot keys-1', 'tap 379 689', 'tap 484 584', 'shot keys-2', 'previous', 'shot keys-3', 'previous', 'next',
        'shot keys-4', 'menu', 'shot keys-5', 'previous', 'next', 'shot keys-6', 'menu', 'next', 'wait', 'shot keys-7', 'next', 'shot keys-8', 'home')
    if not same('keys-1', 'keys-3') or not same('keys-2', 'keys-4') or same('keys-1', 'keys-2'): bad.append('a move back and again')
    if same('keys-4', 'keys-5') or not same('keys-5', 'keys-6'): bad.append('menu')
    if same('keys-4', 'keys-7') or not same('keys-7', 'keys-8'): bad.append('hint')
    if log[-1:] != ['closed'] or len(open('build/check/keys/system/dama/game.txt').read().splitlines()) != 4: bad.append('home')
    env = storage('keys-end', '0 1 1 1', 'dama 1\n' + open('tests/last-move.txt').read())
    if os.path.exists('build/check/keys-end/system/dama/stats.txt'): os.remove('build/check/keys-end/system/dama/stats.txt')
    square = [f'tap {116 + 105 * (ord(n[0]) - 97) + 52} {112 + 105 * (8 - int(n[1])) + 52}' for n in LAST]
    runner(env, bad)(*square, 'shot keys-over', 'back', 'previous', 'next', 'shot keys-again', 'kill')
    if not same('keys-over', 'keys-again') or sum(counted('keys-end')) != 1: bad.append('the end again')
    return 'keys', '', bad


def market(_):
    """The button starts the market and ends the application."""
    bad = []
    env = storage('market', '0 0 1 1')
    os.makedirs('build/check/market/applications', exist_ok=True)
    open('build/check/market/applications/market.app', 'w').close()
    log = runner(env, bad)(begin(0, 1), menu('about'), 'tap 750 1100')
    if log[-2:] != ['market', 'closed']: bad.append(f'{log[-2:]}')
    return 'market', '', bad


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
    jobs = [(v, SIZES[(v + i) % 5], int(i < 2), 1 if i != 1 else -1, v * 10 + i, (v + i) % 2 == 0) for v in range(4) for i in range(3)]
    with ThreadPoolExecutor(make.JOBS) as pool:
        results = list(pool.map(monkey, jobs)) + list(pool.map(language, 'sk cs en de pl fr es it'.split())) + \
            list(pool.map(resume, ('new', 'home', 'back', 'kill', 'menu'))) + list(pool.map(lambda f: f(0), (back, notes, seats, hint, stats, keys, review, waiting, fewer, confirm, why, beside, market, splash)))
    for r in results: print(*r)
    sys.exit(any(r[2] for r in results))
