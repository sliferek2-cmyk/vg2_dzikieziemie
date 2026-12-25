"""Synthetic file fixtures exercise the validator only, never Unreal gameplay."""
import struct
import tempfile
from pathlib import Path
import unittest
import zlib

from check_valley_battle import check


def chunk(tag, data):
    """Build one valid PNG chunk for a one-pixel parser fixture."""
    return struct.pack('>I', len(data)) + tag + data + struct.pack('>I', zlib.crc32(tag+data))


class CaptureTest(unittest.TestCase):
    """Do not let a successful process exit conceal missing game assets or output."""

    def setUp(self):
        """Write a minimal matched log, sequence and PCM buffer."""
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.log = self.root / 'test.log'
        self.text = ''.join(
            f'SculptOrc active rank={i} vertices=39567\nOrcKit render rank={i} item={39+3*i} sections=3\n'
            f'Armour finish item={39+3*i} material=M_DZPatina{kind}\n'
            for i, kind in enumerate(('Iron', 'Hide', 'Bronze')))
        self.text += ('ValleyLive START guards=3\nOrcVoice onset=0 rank=0 cue=1 samples=32000\n'
                      'ValleyLive END frames=2 guards=0 hp=83\n')
        self.log.write_text(self.text)
        self.png = (b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>II5B',1,1,8,2,0,0,0))
                    + chunk(b'IDAT', zlib.compress(bytes(4))) + chunk(b'IEND', b''))
        for i in range(2):
            (self.root / f'valley{i:05}.png').write_bytes(self.png)
        self.audio = self.root / 'OrcVoices.pcm'
        self.audio.write_bytes(b'\x01\x00' * 7680)

    def test_log(self):
        """Accept both outcomes and reject a partial or fallback run."""
        self.assertEqual(check(self.log, self.root), (2, 0, 83))
        self.log.write_text(self.text.replace('guards=0 hp=83', 'guards=1 hp=0'))
        self.assertEqual(check(self.log, self.root), (2, 1, 0))
        for marker in ('SculptOrc active rank=2', 'M_DZPatinaHide', 'OrcVoice', 'ValleyLive END'):
            self.log.write_text(self.text.replace(marker, 'missing'))
            with self.assertRaises(ValueError):
                check(self.log, self.root)

    def test_media(self):
        """Reject truncated, silent, missing, stale and damaged outputs."""
        for data in (b'bad', bytes(15360)):
            self.audio.write_bytes(data)
            with self.assertRaises(ValueError):
                check(self.log, self.root)
        self.audio.write_bytes(b'\x01\x00' * 7680)
        frame = self.root / 'valley00001.png'
        frame.write_bytes(self.png[:-1])
        with self.assertRaises(ValueError):
            check(self.log, self.root)
        frame.rename(self.root / 'valley00002.png')
        with self.assertRaises(ValueError):
            check(self.log, self.root)
