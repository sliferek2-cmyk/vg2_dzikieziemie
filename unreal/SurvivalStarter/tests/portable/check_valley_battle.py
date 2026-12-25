"""Verify one -DZOrcs -DZValleyBattle recording from a clean Saved/ValleyBattle."""
import argparse
from pathlib import Path
import re
import struct
import zlib


def frame_size(path):
    """Check PNG chunk integrity and read the dimensions without an image library."""
    data = path.read_bytes()
    if not data.startswith(b'\x89PNG\r\n\x1a\n'):
        raise ValueError(f'Bad PNG signature in {path.name}')
    pos, size, pixels = 8, None, False
    while pos + 12 <= len(data):
        length, tag = struct.unpack_from('>I4s', data, pos)
        end = pos + 8 + length
        if end + 4 > len(data) or zlib.crc32(data[pos+4:end]) != struct.unpack_from('>I', data, end)[0]:
            raise ValueError(f'Damaged PNG chunk in {path.name}')
        if pos == 8 and tag == b'IHDR' and length == 13:
            size = struct.unpack_from('>II', data, pos + 8)
        if tag == b'IDAT' and length:
            pixels = True
        pos = end + 4
        if tag == b'IEND':
            if size and min(size) > 0 and pixels and not length and pos == len(data):
                return size
            break
    raise ValueError(f'Incomplete frame {path.name}')


def check(log, folder):
    """Match the actual fighters, armour, voice events and PCM length to the frame sequence."""
    text = log.read_text(encoding='utf-8-sig', errors='replace')
    if re.search(r'Fatal error|Assertion failed|Ensure condition failed|Failed to compile Material|'
                 r'Shader compilation failures|ValleyLive start failed|Cannot write OrcVoices', text):
        raise ValueError('Engine or capture error in log')
    start = 'ValleyLive START guards=3'
    ends = re.findall(r'ValleyLive END frames=(\d+) guards=(\d+) hp=(-?\d+)', text)
    if text.count(start) != 1 or len(ends) != 1 or text.index(start) > text.index('ValleyLive END'):
        raise ValueError('Expected one complete 1v3 fight')
    frames, remaining, hp = map(int, ends[0])
    if not 0 < frames <= 1800 or remaining > 3 or (remaining and hp > 0):
        raise ValueError('Fight did not reach an outcome')
    for rank, finish in enumerate(('Iron', 'Hide', 'Bronze')):
        item = 39 + 3 * rank
        if not re.search(rf'SculptOrc active rank={rank} vertices=[1-9]\d*', text):
            raise ValueError(f'Missing sculpt for rank {rank}')
        if (f'OrcKit render rank={rank} item={item} sections=3' not in text or
                not re.search(rf'Armour finish item={item} material=M_DZPatina{finish}\b', text)):
            raise ValueError(f'Missing {finish} armour')
    fight = text.split(start)[1].split('ValleyLive END')[0]
    onsets = re.findall(r'OrcVoice onset=(\d+) rank=[012] cue=[123] samples=[1-9]\d*', fight)
    if not any(int(t) < frames for t in onsets):
        raise ValueError('No recorded voice event')
    names = {f'valley{i:05}.png' for i in range(frames)}
    differences = names ^ {p.name for p in folder.glob('valley*.png')}
    if differences:
        raise ValueError('Missing or stale frame ' + min(differences))
    if len({frame_size(folder / name) for name in names}) != 1:
        raise ValueError('Frame dimensions changed')
    audio = folder / 'OrcVoices.pcm'
    if audio.stat().st_size != frames * (48000 // 25) * 2 * 2:
        raise ValueError('Expected 1920 stereo S16LE samples per frame')
    if not any(audio.read_bytes()):
        raise ValueError('Silent recording')
    return frames, remaining, hp


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('log', type=Path)
    parser.add_argument('folder', type=Path)
    args = parser.parse_args()
    try:
        count, guards, health = check(args.log, args.folder)
    except (ValueError, OSError) as exc:
        parser.exit(1, f'FAIL {exc}\n')
    print(f'PASS capture only, {count} frames at 25 fps, guards={guards}, player HP={health}')
