"""Builds the programs for this computer; files that did not change are not compiled again.
python tools/make.py test    builds and runs the tests, in parts at the same time. Needs the package ziglang."""
import glob, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
ZIG = [sys.executable, '-m', 'ziglang']
FLAGS = ['-O2', '-Wall', '-Wextra', '-Isrc/core', '-Isrc/ui', '-Ithird_party/cjson']
CORE = sorted(glob.glob('src/core/*.cpp')) + ['third_party/cjson/cJSON.c']
JOBS = max(2, min(6, (os.cpu_count() or 4) // 2))  # leaves the computer usable


def program(name, sources, target=(), link=(), flags=(), suffix='.exe'):
    folder = 'build/obj-' + (target[1] if target else 'pc')
    os.makedirs(folder, exist_ok=True)
    newest = max(map(os.path.getmtime, [h for e in ('h', 'inc') for h in glob.glob(f'**/*.{e}', recursive=True)] + [__file__]))

    def compile(src):
        out = f"{folder}/{src.replace(chr(92), '_').replace('/', '_')}.o"
        if not os.path.exists(out) or os.path.getmtime(out) < max(newest, os.path.getmtime(src)):
            c = src.endswith('.c')
            subprocess.check_call(ZIG + (['cc'] if c else ['c++', '-std=c++17']) + [*target, *FLAGS, *flags, '-c', src, '-o', out])
        return out
    with ThreadPoolExecutor(JOBS) as pool:
        objects = list(pool.map(compile, sources))
    subprocess.check_call(ZIG + ['c++', *target, *objects, *link, '-o', f'build/{name}{suffix}'])
    return f'build/{name}{suffix}'


def test():
    exe = os.path.abspath(program('tests', CORE + sorted(glob.glob('tests/*.cpp'))))
    with ThreadPoolExecutor(JOBS) as pool:
        runs = list(pool.map(lambda i: subprocess.run([exe, str(i), str(JOBS)], capture_output=True, text=True, encoding='utf8'), range(JOBS)))
    print('\n'.join(r.stdout.strip() for r in runs))
    bad = sum(r.returncode != 0 for r in runs)
    print('ALL TESTS PASSED' if not bad else f'FAILED in {bad} parts')
    return bad


if __name__ == '__main__':
    sys.exit(test())
