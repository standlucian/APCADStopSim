#!/usr/bin/env python3
"""Compare StopSim test summaries (from run_tests.sh) against a reference.

Usage: compare.py REFERENCE_DIR NEW_DIR [--exact] [--sigma N]

  default   statistical: quantities with an uncertainty must agree within
            N sigma (combined, default 3); exact-only quantities (checksums,
            counts) are reported but do not fail.
  --exact   every quantity must be bit-identical (same seed, physics unchanged).

Exit code 0 if everything passes, 1 otherwise.
"""
import math
import os
import sys


def load(path):
    d = {}
    with open(path) as f:
        for line in f:
            p = line.split()
            if len(p) == 3:
                d[p[0]] = (float(p[1]), float(p[2]), p[1])
    return d


def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    exact = '--exact' in sys.argv
    sigma = 3.0
    if '--sigma' in sys.argv:
        sigma = float(sys.argv[sys.argv.index('--sigma') + 1])
        args = [a for a in args if a != sys.argv[sys.argv.index('--sigma') + 1]]
    if len(args) != 2:
        sys.exit(__doc__)
    ref_dir, new_dir = args
    ok = True
    for name in sorted(f for f in os.listdir(ref_dir) if f.endswith('.txt')):
        case = name[:-4]
        new_path = os.path.join(new_dir, name)
        if not os.path.exists(new_path):
            print(f'[{case}] MISSING in {new_dir}')
            ok = False
            continue
        ref, new = load(os.path.join(ref_dir, name)), load(new_path)
        bad = []
        for k in sorted(set(ref) | set(new)):
            if (k not in ref or k not in new) and not (k.startswith('frac.') and not exact):
                bad.append(f'  {k}: only in {"reference" if k in ref else "new"}')
                continue
            # a fraction that is 0 is not written (e.g. no trace ended outside
            # the target): compare it as 0 +- 1/N
            (rv, re, rs) = ref[k] if k in ref else (0.0, 1.0 / max(ref['traces.nonempty'][0], 1), '0')
            (nv, ne, ns) = new[k] if k in new else (0.0, 1.0 / max(new['traces.nonempty'][0], 1), '0')
            if exact:
                if rs != ns:
                    bad.append(f'  {k}: {rs} != {ns}')
            elif re > 0 or ne > 0:
                z = abs(nv - rv) / math.sqrt(re * re + ne * ne)
                if z > sigma:
                    bad.append(f'  {k}: {rv:.6g} -> {nv:.6g}  ({z:.1f} sigma)')
        mode = 'exact' if exact else f'{sigma:g} sigma'
        if bad:
            ok = False
            print(f'[{case}] FAIL ({mode})')
            print('\n'.join(bad))
        else:
            print(f'[{case}] OK ({mode})')
    sys.exit(0 if ok else 1)


if __name__ == '__main__':
    main()
