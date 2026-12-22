"""Regression tests for the two-process packaged valley log checker."""
import tempfile
import unittest
from pathlib import Path
from check_valley_log import check


def fixture(load):
    """Provide deterministic synthetic counts for QA checkpoints, never an engine result."""
    lines=['Valley1km size=100000 nodes=1000 stacks=303','RegionQA terrain=25/25',
           'ValleyPlants mesh=GladeTuft count=54000 quality=1','ValleyPlants mesh=GladeFern count=2100 quality=1']
    for t in (35,73,89,123,144,165):
        built=load or t>=144
        gathered=load or t>=89
        lines.append(f'RegionQA load={load} t={t} wood={6 if gathered and not built else 0} stone={2 if gathered else 0} '
                     f'drops={300 if gathered else 303} nodes=1005 built={2 if built else 0} gap={200 if built else 0} '
                     f'strip={2 if not load and t in (123,144) else 1} walking=1')
    return '\n'.join(lines)


class ValleyLog(unittest.TestCase):
    """Match both runs and reject missing foliage, lost saves and obsolete layouts."""

    def test_roundtrip(self):
        """Check the parser for both launch modes with intentional failures."""
        with tempfile.TemporaryDirectory() as folder:
            path=Path(folder)/'test.log'
            for mode in (0,1):
                data=fixture(mode)
                path.write_text(data)
                check(path,mode)
                for bad in ('nodes=1005','nodes=1000','GladeFern','GladeTuft','t=165'):
                    path.write_text(data.replace(bad,'missing'))
                    with self.assertRaises(SystemExit):check(path,mode)
