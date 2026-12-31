"""The package for the reader: python tools/package.py <version>
Builds the program for both kinds of processors with zig and makes dist/applications and dist/checkers-pocketbook.zip.
Needs inkview.h and hwconfig.h of the PocketBook SDK (SDK_6.3.0, branch 6.5, SDK-B288) in build/sdk."""
import os, re, shutil, subprocess, sys, zipfile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import make
from concurrent.futures import ThreadPoolExecutor
from elftools.elf.elffile import ELFFile

VERSION = sys.argv[1]
TARGETS = {'allwinner': ('arm-linux-gnueabi.2.17', 'cortex_a7', '/lib/ld-linux.so.3'),
           'rk3566': ('arm-linux-gnueabihf.2.31', 'cortex_a55', '/lib/ld-linux-armhf.so.3')}
SOURCES = make.CORE + ['src/ui/' + f for f in ('app.cpp', 'shapes.cpp', 'files.cpp', 'platform_inkview.cpp')]


def build(name):
    triple, cpu, loader = TARGETS[name]
    target = ('-target', triple, '-mcpu=' + cpu)
    # the older libraries pass numbers in integer registers, but the processor counts with fractions itself
    fast = ['-mfloat-abi=softfp'] if name == 'allwinner' else []
    stubs = f'build/stub-{name}'
    os.makedirs(stubs, exist_ok=True)
    # an empty library with the names of the functions; on the reader its own one is loaded
    calls = 'InkViewMain CloseApp ScreenWidth ScreenHeight SetPanelType FillArea DrawBitmap OpenFont SetFont StringWidth ' \
            'DrawTextRect PartialUpdate FullUpdate SetHardTimer ClearTimer currentLang iv_get_default_font'.split()
    with open(f'{stubs}/inkview.c', 'w') as f:
        f.writelines(f'void {c}(void) {{}}\n' for c in calls)
    open(f'{stubs}/zlib.h', 'w').close()  # inkview.h asks for it and uses nothing of it here
    lib = f'{stubs}/libinkview.so'
    subprocess.check_call(make.ZIG + ['cc', *target, '-shared', '-Wl,-soname,libinkview.so', f'{stubs}/inkview.c', '-o', lib])
    out = make.program('dama-' + name, SOURCES, target, [lib, '-s', '-lpthread', '-ldl'],
                       [*fast, '-isystem', 'build/sdk', '-isystem', stubs, f'-DDAMA_VERSION="{VERSION}"'], '')
    with open(out, 'rb') as f:  # the market reads the version from the program: the only x.y.z between zeros
        found = {v.decode() for v in re.findall(rb'(?<=\0)v?(\d+\.\d+\.\d+)(?=\0)', f.read())}
    assert found == ({VERSION} if re.fullmatch(r'\d+\.\d+\.\d+', VERSION) else set()), f'versions in {name}: {found}'
    with open(out, 'rb') as f:
        elf = ELFFile(f)
        assert elf.get_section_by_name('.interp').data().rstrip(b'\0').decode() == loader
        needed = [t.needed for t in elf.get_section_by_name('.dynamic').iter_tags('DT_NEEDED')]
        versions = {a.name for s in elf.iter_sections() if s.name == '.gnu.version_r' for _, v in s.iter_versions() for a in v}
        print(name, os.path.getsize(out) // 1024, 'kB', hex(elf['e_flags']), needed, sorted(versions, key=lambda v: [int(n) for n in re.findall(r'\d+', v)])[-1])
    return out


if __name__ == '__main__':
    make.JOBS = max(2, make.JOBS // 2)  # both at the same time
    with ThreadPoolExecutor(2) as pool:
        programs = dict(zip(TARGETS, pool.map(build, TARGETS)))
    shutil.rmtree('dist', ignore_errors=True)
    own = 'dist/applications/dama'
    os.makedirs(own)
    files = {'assets/dama.app': 'dist/applications/dama.app', 'assets/dama.sh': own + '/dama', 'LICENSE': own + '/LICENSE',
             'third_party/cjson/LICENSE': own + '/cJSON-LICENSE', 'assets/icon.bmp': own + '/icon.bmp',
             'assets/icon_f.bmp': own + '/icon_f.bmp', **{p: f'{own}/dama-{n}' for n, p in programs.items()}}
    # the reader takes documents in applications/ for books, whoever put them there
    books = [t for t in files.values() if re.search(r'\.(txt|html?|rtf|pdf|epub|fb2|docx?|md|zip|tar|cb[rz])$', t, re.I)]
    assert not books, f'would be among the books: {books}'
    with zipfile.ZipFile('dist/checkers-pocketbook.zip', 'w', zipfile.ZIP_DEFLATED) as z:
        for source, target in files.items():
            data = open(source, 'rb').read()
            if source.startswith('assets/dama'):
                data = data.replace(b'\r\n', b'\n')  # the shell of the reader needs Unix lines
            with open(target, 'wb') as f:
                f.write(data)
            info = zipfile.ZipInfo(target[len('dist/'):], (2026, 12, 26, 12, 0, 0))
            info.create_system, info.compress_type = 3, zipfile.ZIP_DEFLATED
            info.external_attr = (0o100755 if 'LICENSE' not in target and not target.endswith('.bmp') else 0o100644) << 16
            z.writestr(info, data)
    print('dist/checkers-pocketbook.zip', os.path.getsize('dist/checkers-pocketbook.zip') // 1024, 'kB')
