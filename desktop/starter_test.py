"""Check the downloadable archive against the staged Windows game."""
from pathlib import Path
from tempfile import TemporaryDirectory
from zipfile import ZipFile
from pack import stage, NAME, SHA
from starter import OUTPUT

with TemporaryDirectory() as tmp, ZipFile(OUTPUT) as z:
    app = Path(tmp)
    stage(app)
    assert z.testzip() is None
    bat = z.read('Dzikie-Ziemie/Start.bat').decode('ascii')
    assert NAME in bat and SHA in bat
    assert bat.index('Get-FileHash') < bat.index('tar.exe') < bat.index('ren "electron.exe"')
    files = [f for f in app.rglob('*') if f.is_file()]
    for f in files:
        assert f.read_bytes() == z.read('Dzikie-Ziemie/resources/app/' + f.relative_to(app).as_posix())
    assert len(z.namelist()) == len(files) + 2
    print('PASS: archive CRC, launcher, checksum and', len(files), 'application files')
