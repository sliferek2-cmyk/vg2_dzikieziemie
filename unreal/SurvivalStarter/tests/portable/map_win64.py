"""Run the two packaged HeroQA sessions in a fresh test build. Never install a build."""
import argparse
from hashlib import sha256
from pathlib import Path
import re
import subprocess

from check_valley_battle import frame_size

SCREENS = ('Mapa.png', 'MapaKlawiatura.png', 'MapaTrop.png', 'Poziomy.png', 'Chwyt.png', 'Sakwa.png')


def verify(log, reload):
    """Match controller events in order, preserving the previous inventory and trading checks."""
    if re.search(r'Fatal error|Assertion failed|Ensure condition failed|Shader compilation failures', log):
        raise ValueError('Engine error in HeroQA')
    markers = [
        f'TreeMouseQA ok=1 reload={reload}', f'TraitsQA ok=1 reload={reload}',
        f'DZHeroQA ok=1 reload={reload} xp=90 level=10 wood=6',
        'FieldQA belt=1 slot=2', 'FieldQA moved=1', 'FieldQA rejected=1', 'LedgerQA pack=1 slot=0',
        'FieldQA swapped=1', 'FieldQA pin=98471', 'FieldQA survey=4',
        'MapQA focus=98481 pin=98481 survey=4', 'MapQA cleared=1 survey=4',
        'MarketQA sale boards=7 coins=12 food=6', 'MarketQA buy boards=7 coins=9 food=7',
    ]
    cursor = 0
    for marker in markers:
        match = re.compile(re.escape(marker) + r'(?!\d)').search(log, cursor)
        if not match:
            raise ValueError(f'Missing or out of order: {marker}')
        cursor = match.end()


def collect(saved, phase):
    """Find the current run's captures, including UE's nested screenshot folder."""
    seen = set()
    captures = []
    for name in SCREENS:
        found = list(saved.rglob(name))
        if len(found) != 1:
            raise ValueError(f'Expected exactly one {name}, found {len(found)}')
        image = found[0]
        if image.is_symlink() or saved.resolve() not in image.resolve().parents:
            raise ValueError(f'Unexpected screenshot path for {name}')
        if image.stat().st_size < 4096 or frame_size(image) != (1600, 900):
            raise ValueError(f'Incomplete screenshot or unexpected resolution in {name}')
        digest = sha256(image.read_bytes()).digest()
        if digest in seen:
            raise ValueError(f'Repeated screenshot in {name}')
        seen.add(digest)
        captures.append((image, phase / name))
    for source, target in captures:
        source.rename(target)


def run(windows):
    """Keep both captures outside the release. Reject old QA saves and stale screenshots."""
    project = windows.resolve() / 'SurvivalStarter'
    exe = project / 'Binaries/Win64/SurvivalStarter.exe'
    saved = project / 'Saved'
    output = windows.resolve().parent / 'MapQA'
    if not exe.is_file() or saved.exists() or output.exists():
        raise ValueError('Expected a fresh Windows build with no Saved or previous MapQA directory')
    output.mkdir()
    for reload in (0, 1):
        phase = output / ('load' if reload else 'new')
        phase.mkdir()
        log = phase / 'HeroQA.log'
        args = [str(exe), '/Game/Maps/SurvivalMap', '-Dolina1000', '-DZOrcs', '-DZCheck',
                '-DZHeroQA', '-dx11', '-RenderOffscreen', '-unattended', '-nosound',
                '-windowed', '-ResX=1600', '-ResY=900', f'-abslog={log}']
        if reload:
            args.append('-DZHeroLoad')
        subprocess.run(args, cwd=exe.parent, check=True, timeout=300)
        verify(log.read_text(encoding='utf-8-sig', errors='replace'), reload)
        collect(saved, phase)
        print(f'PASS HeroQA reload={reload}. Review screenshots in {phase}')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('windows', type=Path)
    try:
        run(parser.parse_args().windows)
    except (ValueError, OSError, subprocess.SubprocessError) as error:
        parser.exit(1, f'FAIL {error}\n')
