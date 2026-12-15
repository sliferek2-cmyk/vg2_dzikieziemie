"""Generate a small, reproducible Windows bootstrap archive for GitHub downloads."""
from pathlib import Path
import tempfile
import zipfile
from pack import stage, ROOT, NAME, SHA

OUTPUT = ROOT / 'desktop/Dzikie-Ziemie-Start.zip'


def write(out, name, data):
    """Use a stable timestamp and ordinary file permissions."""
    item = zipfile.ZipInfo('Dzikie-Ziemie/' + name)
    item.external_attr = 0o100644 << 16
    out.writestr(item, data, compress_type=zipfile.ZIP_DEFLATED, compresslevel=9)


def build():
    """Package the exact same application as the full offline distribution."""
    launcher = (ROOT / 'desktop/Start.bat').read_text(encoding='ascii')
    if NAME not in launcher or SHA not in launcher:
        raise ValueError('Electron version or digest differs from pack.py')
    with tempfile.TemporaryDirectory() as tmp, zipfile.ZipFile(OUTPUT, 'w') as out:
        app = Path(tmp)
        stage(app)
        write(out, 'Start.bat', launcher.replace('\n', '\r\n').encode('ascii'))
        intro = ('Rozpakuj cały folder. Uruchom Start.bat. Za pierwszym razem potrzebujesz internetu, '
                 'aby pobrać Electron z GitHuba (ok. 152 MB). Po rozpakowaniu i instalacji możesz '
                 'usunąć plik ' + NAME + '. Później uruchamiaj DzikieZiemie.exe.\n\n')
        write(out, 'GRA.txt', (intro + (ROOT / 'desktop/GRA.txt').read_text(encoding='utf-8')).encode('utf-8-sig'))
        for file in sorted(app.rglob('*')):
            if file.is_file():
                write(out, 'resources/app/' + file.relative_to(app).as_posix(), file.read_bytes())


if __name__ == '__main__':
    build()
