# StopSim reference tests

Regression tests for the StopSim rewrite. Every change to StopSim is checked
against `reference/` (and `reference_long/`), produced by the multithreaded
Geant4 11.5 build (`bin/stopsim`); any thread count reproduces them. The same
code built against Geant4 10.4.3 (`bin/stopsim-g4-10.4`, sequential)
reproduces `reference_g4-10.4/` and `reference_long_g4-10.4/` exactly; the
differences between the two versions are explained in ../ROADMAP.md (step 3).
All four were last regenerated when the built-in materials moved to the
Geant4 NIST densities (2026-12-12).

## Cases (`cases/`)

| Case | What it exercises | Events |
|---|---|---|
| `ni10um` | 62Ni(13C,12C)63Ni transfer, 1 layer Ni, external el. + nucl. dE/dx tables, target-like recoil, `ForceExcitation` | 20k |
| `sorin` | 151Eu(11B,10Be)152Gd transfer, Au/Eu/Au, 8 external tables, placeholder cross-section | 100k |
| `sorin_reactions` | as `sorin`, but ends after 2000 recorded reactions (`/StopSim/run/stopAfterReactions`); its traces equal the first 2000 of `sorin` | until 2000 reactions |
| `example` | APCAD's bundled example: 120Sn beam on C/Cu, beam-like tracking, `KillInLayer2/3`, `ForceTargetLikeExit`, no external tables | 200k |

Long cases in `cases/long/` run only when named, and have their own
references in `reference_long/` (compare with `./compare.py reference_long OUT`).
They exist for statistical comparisons such as the Geant4 11.5 port:

| Case | What | Traces |
|---|---|---|
| `ni10um_10k` | `ni10um` until 10000 recorded reactions | 10000 |
| `sorin_10k` | `sorin` until 10000 recorded reactions | 10000 |

Each macro fixes the random seed with `/random/setSeeds`, so a given build
reproduces its output exactly. Input files live in `data/` and are found via
the `STOPSIM_TESTDATA` environment variable, which `run_tests.sh` sets.

## Running

```bash
# bin/stopsim sets up Geant4 11.5 itself (bin/stopsim-g4-10.4: Geant4 10.4)
./run_tests.sh ../../bin/stopsim /some/output/dir         # all cases
./run_tests.sh /path/to/StopSim /some/output/dir sorin    # one case
./compare.py reference /some/output/dir --exact           # bit-identical?
./compare.py reference /some/output/dir                   # within 3 sigma?
STOPSIM_THREADS=1 ./run_tests.sh ../../bin/stopsim /out/t1   # thread count
```

The Geant4 11.5 build is multithreaded (all hardware threads by default).
`STOPSIM_THREADS=N` runs every case on N threads (it puts
`/run/numberOfThreads N` before the case macro). The output must not depend
on N: `./compare.py /out/t1 /out/t20 --exact` has to pass.

`summarise.C` turns a `Stopmat.root` into `name value error` lines: physics
quantities with a statistical error (mean stopping time, initial beta and
angle, vertex depth, stop-layer and escape fractions) plus exact checksums of
all trace data.

`recoil.stop_time_ps` (mean trace length) is the mean stopping time. The
`hist.TimeLayer_*` values only check the histograms StopSim writes for APCAD's
plots: stopped ions are padded to the longest trace there, so the histogram's
time mean is MaxTime/2 by construction, not a stopping time.

## Which comparison to use

- `--exact`: refactoring that must not change any number (same seed, same
  physics). Any difference is a bug.
- statistical (default): changes that legitimately alter the random sequence
  (multithreading, Geant4 version, reordered processes). Everything must agree
  within 3 sigma; a genuine physics change must be explained, then the
  reference regenerated in its own commit.
