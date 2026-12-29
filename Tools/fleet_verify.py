"""Check the real player trajectory, not the planned stick inputs. Stdlib only."""
import argparse
from array import array
import csv
import math
from pathlib import Path
import re
import statistics
import struct
import sys

CUTS = (0, 450, 900, 1320, 1680, 2040, 2400, 2760)
TYPES = (0, 0, 2, 1, 2, 3, 4)


def require(condition, reason):
    if not condition:
        raise ValueError(reason)


def verify(folder, capture=False, timing=False):
    root = Path(folder)
    log = Path(str(root) + '.log').read_text(errors='replace')
    qa = re.search(r'MINAGI (FLEET|DIP) END checks=(\d+) failed=0 frames=(\d+)', log)
    require(qa and 'MINAGI FLEET TEST' in log and 'Failed to compile Material' not in log, 'failed engine test or shader')
    with (root/'fleet.csv').open(encoding='utf-8') as stream:
        rows = [{k: float(v) for k, v in r.items()} for r in csv.DictReader(stream)]
    short = qa[1] == 'DIP'
    count = 3 if short else 7
    require(len(rows) == int(qa[3]) == CUTS[count], 'incomplete take')
    require(all(math.isfinite(x) for r in rows for x in r.values()), 'non-finite sample')
    if not short:
        audio = array('f')
        with (root/'mixer.f32').open('rb') as source:
            audio.frombytes(source.read())
        if sys.byteorder == 'big':
            audio.byteswap()
        require(len(audio) == len(rows)*1600, 'stereo length does not match 60 Hz video')
        require(all(math.isfinite(v) and abs(v) < 1. for v in audio), 'audio invalid or clipping')
        print(f'{len(rows)} frames / {len(audio)//2} stereo pairs / {qa[2]} engine tests')
    for shot in range(count):
        lo, hi = CUTS[shot:shot+2]
        part = rows[lo:hi]
        require(all((r['frame'], r['shot'], r['local'], r['type']) == (lo+j, shot, j, TYPES[shot])
                    and (not r['camcut'] or j == 0) for j, r in enumerate(part)), f'cut in take {shot}')
        if not short:
            audio_part = audio[lo*1600:hi*1600]
            require(.00001 < max(audio_part) < 1., f'silent take {shot}')
        if shot < 3:
            k = next(j for j, r in enumerate(part) if r['phase'] == 3)
            cross = next(j for j, r in enumerate(part) if r['cz'] < 0.)
            wet = part[k:]
            require(k < cross and all(r['phase'] == 0 and r['contacts'] == 0 for r in part[:k]), 'contact sequence')
            require(part[k-1]['strike'] != wet[0]['strike'] and all(r['phase'] == 3 and r['contacts'] == 1
                    and r['strike'] == wet[0]['strike'] and r['amps'] == r['rpm'] == 0 for r in wet), 'repeat impact or motor')
            require(all(abs(b['waterTime']-a['waterTime']-1/60) < .00011 and b['cz'] <= a['cz']+.001
                    and b['z'] <= a['z']+.001 for a, b in zip(wet, wet[1:])), 'time skip or upwards drift')
            steps = [math.dist([a[c] for c in ('cx','cy','cz')], [b[c] for c in ('cx','cy','cz')])
                     for a,b in zip(part[k-1:], wet)]
            require(all(step > .001 for step in steps[:cross-k+5]), 'camera held across waterline')
            require(max(steps) < (4 if shot < 2 else 19), 'camera teleported')
            end = wet[-1]
            require(end['grounded'] and abs(end['z']-end['depth']-(9 if shot < 2 else 15)) < .2, 'missed actual lakebed')
            if shot < 2:
                require(-36 < part[k-1]['vz'] < 0 and (shot == 0) == (end['z'] < -200), 'wrong shelf or entry speed')
            else:
                require(all(r['cy'] < r['y']-30 for r in wet), 'chase camera detached')
            if not short:
                require(max(map(abs,audio_part[-5*1600:])) < .0001, 'dive audio did not fade')
            print(f'Dive {shot}: hull {k}, lens {cross}, largest wet step {max(steps):.2f} cm, rest {end["z"]*.01:.2f} m')
        else:
            require(all(not r['contacts'] and not r['phase'] for r in part) and part[-1]['path'] > 24, 'interrupted flight')
            require(max(abs(r['roll']) for r in part) > 12, 'no bank captured')
            if shot in (4,5):
                require(set(r['brake'] for r in part) == {0,1,2} and part[-1]['device'] > .89, 'device travel')
            if shot == 5:
                require(part[-1]['fold'] > .94 and part[-1]['rpm'] < 10, 'glider prop did not fold')
            if shot == 6:
                require(all(r['rudDef'] == r['elevDef'] == 0 for r in part) and
                        max(abs(r['left']-r['right']) for r in part) > 3, 'delta mixing')
            print(f'Wing {shot-3}: {part[-1]["path"]:.2f} m / peak {max(r["air"] for r in part):.2f} m/s')
        if timing:
            require('ms' in part[0], 'missing interval data')
            ms = [r['ms'] for r in part]
            sample = ms[25:]
            window = f', contact window peak {max(ms[k-2:cross+10]):.2f}' if shot < 3 else ''
            print(f'  ms: median {statistics.median(sample):.2f}, p95 {statistics.quantiles(sample,n=20)[-1]:.2f}{window}')
    if capture:
        png = sorted(root.glob('Frame*.png'))
        require(len(png) == len(rows), 'wrong PNG count')
        res = None
        for j, p in enumerate(png):
            require(p.name == f'Frame{j:04d}.png' and p.stat().st_size > 800, f'incomplete frame {j}')
            with p.open('rb') as stream:
                head = stream.read(24)
            size = struct.unpack('>II', head[16:24])
            res = res or size
            require(size == res and head[:8] == b'\x89PNG\r\n\x1a\n', 'size or format changed')
        print('PNG sequence:', res, 'OK')
    return rows


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('folder')
    parser.add_argument('--capture', action='store_true')
    parser.add_argument('--timing', action='store_true')
    args = parser.parse_args()
    verify(args.folder,args.capture,args.timing)
