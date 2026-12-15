"""Build the portable Windows game from a pinned, verified Electron distribution."""
import argparse
import hashlib
import json
from pathlib import Path
import tempfile
import urllib.request
import zipfile

ROOT = Path(__file__).resolve().parents[1]
NAME = 'electron-v45.7.0-win32-x64.zip'
SHA = '911cf1d9f6f0af55971f53a3e316b5c22706eaba6c54095f976446932c3cfd82'
URL = 'https://github.com/electron/electron/releases/download/v45.7.0/' + NAME


def stage(target):
    """Prepare an isolated application with local controls and the LAN simulation."""
    manifest = json.loads((ROOT / 'desktop/update.json').read_text(encoding='utf-8'))
    for name in ['desktop/package.json', 'desktop/main.cjs', 'desktop/updates.cjs',
                 'desktop/update.json', *manifest['files']]:
        if name in manifest['files'] and hashlib.sha256((ROOT / name).read_bytes()).hexdigest() != manifest['files'][name]:
            raise ValueError(f'Run node build.js before packaging: {name}')
        file = target / ('package.json' if name == 'desktop/package.json' else name)
        file.parent.mkdir(parents=True, exist_ok=True)
        file.write_bytes((ROOT / name).read_bytes())
    original = (target / 'Dzikie_Ziemie_Native.html').read_text(encoding='utf-8')
    controls = (ROOT / 'desktop/controls.js').read_text(encoding='utf-8')
    anchor = 'boot();'
    if original.count(anchor) != 1:
        raise ValueError('Missing game entry point')
    game = original.replace(anchor, controls + '\n' + anchor)
    game = game.replace('PPM obraca kamerę', 'Tab uwalnia mysz')
    if hashlib.sha256(game.encode('utf-8')).hexdigest() != manifest['game']:
        raise ValueError('Run node build.js before packaging the desktop overlay')
    (target / 'desktop/game.html').write_bytes(game.encode('utf-8'))


def package(runtime, output):
    """Verify upstream bytes, retain licenses and include only Polish and English locales."""
    if hashlib.sha256(runtime.read_bytes()).hexdigest() != SHA:
        raise ValueError('Invalid Electron checksum')
    with tempfile.TemporaryDirectory() as tmp:
        base = Path(tmp)
        stage(base)
        with zipfile.ZipFile(runtime) as src, zipfile.ZipFile(output, 'w', zipfile.ZIP_DEFLATED, compresslevel=3) as out:
            for name in src.namelist():
                if name == 'resources/default_app.asar' or name.endswith('/'):
                    continue
                if name.startswith('locales/') and name not in ('locales/pl.pak','locales/en-US.pak'):
                    continue
                out.writestr('Dzikie-Ziemie/' + ('DzikieZiemie.exe' if name == 'electron.exe' else name), src.read(name))
            for file in base.rglob('*'):
                if file.is_file():
                    out.write(file, 'Dzikie-Ziemie/resources/app/' + file.relative_to(base).as_posix())
            out.write(ROOT/'desktop/GRA.txt', 'Dzikie-Ziemie/GRA.txt')
    with zipfile.ZipFile(output) as out:
        if out.testzip() is not None or not out.read('Dzikie-Ziemie/DzikieZiemie.exe').startswith(b'MZ'):
            raise ValueError('Invalid package')
    print(output, output.stat().st_size, hashlib.sha256(output.read_bytes()).hexdigest())


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--runtime', type=Path, default=Path(NAME))
    parser.add_argument('--stage', type=Path)
    parser.add_argument('--output', type=Path, default=Path('Dzikie-Ziemie-Windows-x64.zip'))
    args = parser.parse_args()
    if args.stage:
        stage(args.stage)
    else:
        if not args.runtime.exists():
            urllib.request.urlretrieve(URL, args.runtime)
        package(args.runtime, args.output)
