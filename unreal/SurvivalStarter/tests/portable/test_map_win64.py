"""Synthetic runner fixtures. These tests do not represent a Win64 run."""
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import map_win64


def log(reload):
    """Provide an isolated sample of the markers emitted by the game."""
    return f"""TreeMouseQA ok=1 reload={reload}
TraitsQA ok=1 reload={reload}
DZHeroQA ok=1 reload={reload} xp=90 level=10 wood=6
FieldQA belt=1 slot=2
FieldQA moved=1
FieldQA rejected=1
LedgerQA pack=1 slot=0
FieldQA swapped=1
FieldQA pin=98471
FieldQA survey=4
MapQA focus=98481 pin=98481 survey=4
MapQA cleared=1 survey=4
MarketQA sale boards=7 coins=12 food=6
MarketQA buy boards=7 coins=9 food=7
"""


class MapQA(unittest.TestCase):
    """Test acceptance criteria and isolation of the two runs."""

    def test_checkpoints(self):
        """Refuse a lost trail, stale pin, wrong reload flag, crash or reversed trade."""
        map_win64.verify(log(0), 0)
        map_win64.verify(log(1), 1)
        for bad in (log(1), log(0)+'Fatal error', log(0).replace('survey=4','survey=40'),
                    log(0).replace('pin=98481','pin=98471'), log(0).replace('cleared=1','cleared=0'),
                    log(0).replace('MarketQA sale','MarketQA buy')):
            with self.assertRaises(ValueError):
                map_win64.verify(bad, 0)

    def test_bad_captures(self):
        """Reject missing, ambiguous, tiny, wrong-size and repeated images before moving any."""
        with tempfile.TemporaryDirectory() as tmp:
            saved = Path(tmp) / 'Saved'
            phase = Path(tmp) / 'output'
            saved.mkdir()
            phase.mkdir()
            first, second, third = [saved / name for name in map_win64.SCREENS[:3]]
            with patch('map_win64.frame_size', return_value=(1600,900)) as size:
                for f in (first, second):
                    f.write_bytes(f.name.encode() * 5000)
                with self.assertRaisesRegex(ValueError, 'found 0'):
                    map_win64.collect(saved, phase)
                third.write_bytes(b'bad')
                with self.assertRaisesRegex(ValueError, 'Incomplete'):
                    map_win64.collect(saved, phase)
                third.write_bytes(second.read_bytes())
                with self.assertRaisesRegex(ValueError, 'Repeated'):
                    map_win64.collect(saved, phase)
                third.write_bytes(b'c' * 5000)
                (saved / 'Screenshots').mkdir()
                (saved / 'Screenshots' / third.name).touch()
                with self.assertRaisesRegex(ValueError, 'found 2'):
                    map_win64.collect(saved, phase)
                size.return_value = (1280,720)
                with self.assertRaisesRegex(ValueError, 'resolution'):
                    map_win64.collect(saved, phase)
                self.assertEqual(list(phase.iterdir()), [])

    def test_two_processes(self):
        """Check command flags, separate capture folders and refusal to reuse a live build."""
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            windows = root / 'Windows'
            project = windows / 'SurvivalStarter'
            exe = project / 'Binaries/Win64/SurvivalStarter.exe'
            exe.parent.mkdir(parents=True)
            exe.touch()
            saved = project / 'Saved'
            saved.mkdir()
            with self.assertRaises(ValueError):
                map_win64.run(windows)
            saved.rmdir()

            def simulate(args, **opts):
                """Write marker files only. The PNG reader is tested separately."""
                self.assertEqual(opts['cwd'], exe.parent)
                self.assertIn('-DZHeroQA', args)
                self.assertIn('-DZCheck', args)
                mode = int('-DZHeroLoad' in args)
                dest = Path(next(a.split('=',1)[1] for a in args if a.startswith('-abslog=')))
                dest.write_text(log(mode))
                tree = saved / 'Screenshots' / 'Windows' if mode else saved
                tree.mkdir(exist_ok=True, parents=True)
                for name in map_win64.SCREENS:
                    self.assertFalse((saved/name).exists())
                    (tree/name).write_bytes((str(mode) + name).encode() * 5000)

            with patch('map_win64.subprocess.run', side_effect=simulate), \
                 patch('map_win64.frame_size', return_value=(1600,900)), patch('builtins.print'):
                map_win64.run(windows)
            for mode, phase in enumerate(('new','load')):
                for name in map_win64.SCREENS:
                    self.assertEqual((root/'MapQA'/phase/name).read_bytes(), (str(mode) + name).encode() * 5000)
