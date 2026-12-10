#!/usr/bin/env python3
"""Merge per-angle spectra (<tag>_<angle>deg.dat) into one APCAD .spc file.

Input  .dat : '#' comments, then rows "energy_keV counts error".
Output .spc : rows "theta  E  N  dN" (tab-separated, %.15e), angles ascending,
              i.e. the layout APCAD writes on export and reads by default
              (columns 1..4 = theta, E, N, dN).

Usage: dat2spc.py OUTPUT.spc INPUT1.dat [INPUT2.dat ...]
"""
import re
import sys


def read_dat(path):
    rows = []
    with open(path) as f:
        for line in f:
            line = line.strip()
            if not line or line.startswith('#'):
                continue
            e, n, dn = line.split()[:3]
            rows.append((float(e), float(n), float(dn)))
    return rows


def angle_of(path):
    m = re.search(r'(\d+(?:\.\d+)?)deg', path)
    if not m:
        sys.exit(f'cannot find "<angle>deg" in file name: {path}')
    return float(m.group(1))


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    out, inputs = sys.argv[1], sys.argv[2:]
    spectra = sorted((angle_of(p), p) for p in inputs)
    with open(out, 'w') as fo:
        for theta, path in spectra:
            rows = read_dat(path)
            for e, n, dn in rows:
                fo.write(f'{theta:.15e}\t{e:.15e}\t{n:.15e}\t{dn:.15e}\n')
            print(f'{path}: theta={theta:g} deg, {len(rows)} bins, '
                  f'{sum(r[1] for r in rows):.0f} counts')
    print(f'wrote {out}')


if __name__ == '__main__':
    main()
