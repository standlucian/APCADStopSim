# Handoff: APCAD + StopSim rewrite (state of 2026-12-10)

You are picking up work on this repository from another AI assistant. This
file is the full context. Read it before changing anything. The plan and its
checklist are in `StopSim_1.0/ROADMAP.md`.

## What this is

- **APCAD_1.0/**: a ROOT (6.36) GUI program for DSAM lifetime analysis
  (continuous-angle Doppler line shapes). It reads gamma spectra (`.spc`), a
  detector setup (`.det`) and a "Stop File" (`Stopmat.root`) of simulated
  recoil velocity traces.
- **StopSim_1.0/**: a Geant4 Monte Carlo that makes `Stopmat.root`. It
  slows ions through a layered target, with transfer or Coulex reactions
  and optional external dE/dx tables (SRIM-style). APCAD's "Simulate ion
  stopping" form (`APCAD_1.0/stopsim.cxx`) writes StopSim macros and can now
  run StopSim directly.
- The user is rewriting StopSim for clarity, correctness and features, and
  will later port it to Geant4 11.5. The work is staged in
  `StopSim_1.0/ROADMAP.md`.

## Git

- Repo root: `/home/lucian/APCADStopSim`. Branches: `legacy` (the original
  code, baseline commit 748a2c1) and `main` (all work).
- One logical change per commit. Messages say why. Every commit ends with a
  `Co-Authored-By:` trailer naming the assistant that wrote it.
- Physics-changing commits regenerate the test references **in their own
  commit**, with the reason in the message.
- Untracked and not ours: `APCAD_1.0/unnamed2.spc`, `Sorin/Stopmat_run.mac`
  (made by the user's GUI run). Leave them alone.
- `.gitignore` covers build dirs (`StopSim_build*/`), `*.o *.so *.d *.pcm`,
  `apcadDict.*`, the `apcad` binary, `*.root`, `*.proj`, `*.log`.

## Build and run

Geant4 **10.4.3** is the validated version: `/home/lucian/geant4-v10-install`,
sourced in `~/.bashrc`. Geant4 11 also exists on the machine but StopSim
isn't ported to it yet (see "Known physics issues").

```bash
# StopSim (CMake wrapper: works around ROOT/VDT and include issues)
StopSim_1.0/build.sh StopSim_build_main            # -> StopSim_build_main/StopSim
# APCAD (plain Makefile, now with header dependency tracking via -MMD)
cd APCAD_1.0 && make -j$(nproc)                     # -> APCAD_1.0/apcad
```

Commands on PATH (set in `~/.bashrc`):
- `stopsim <macro>`: wrapper `bin/stopsim`, runs `StopSim_build_main/StopSim`
  (the current main build) with the Geant4 10.4 environment.
- `stopsim-legacy <macro>`: the original unfixed build (`StopSim_build_g4-10.4/StopSim`),
  kept for comparison only.
- `apcad`.
- The capital-S `StopSim` was removed from PATH on purpose. Don't add it back.

Note: `Geant4_USE_FILE` overwrites `CMAKE_CXX_FLAGS`. `build.sh` passes extra
flags through `add_compile_options`. `-Werror=suggest-override` is on, so every
Geant4 virtual override must say `override`. This is deliberate: it makes
Geant4 API drift a compile error.

## Regression tests (run after every StopSim change)

```bash
source /home/lucian/geant4-v10-install/bin/geant4.sh
StopSim_1.0/tests/run_tests.sh StopSim_build_main/StopSim /tmp/somewhere   # ~2.5 min
StopSim_1.0/tests/compare.py StopSim_1.0/tests/reference /tmp/somewhere --exact
```

- Cases (`tests/cases/*.mac`, fixed seeds): `ni10um`, `sorin`,
  `sorin_reactions`, `example`. `tests/summarise.C` reduces each Stopmat.root to
  about 25 numbers, including checksums of the trace branches.
- **Non-physics changes must stay `--exact` (bit-identical).** Diagnostics and
  bookkeeping must never draw random numbers.
- For physics changes, use `compare.py ... --sigma 3` and explain every
  difference, then regenerate `tests/reference/*.txt` in a separate commit.
- The stopping time is `recoil.stop_time_ps`, the mean trace length. **Never use
  the TimeLayerHist mean**: it equals MaxTime/2 by construction. (An earlier
  analysis got this wrong and had to be corrected.)

## What has been done on main (newest first)

| Commit | Change |
|---|---|
| 7104cd1, 305d19e | **Strict transfer cross-section reader** (`ParseXSecFile`, `EnergyBracket` in G4TransferReaction.cc): `#` comments, blank lines, fatal G4Exception with file/line for malformed lines, negatives, duplicates, mismatched angle grids; energies sorted; nearest-edge clamp outside the energy range; table summary + per-run reaction counts in the report. Sorin/example bit-identical. **Ni changed**: its table is descending (28, 26, 24 MeV; 24 MeV row = 0 mb) and was effectively read as 1000 mb everywhere. Now reactions only happen at the target front: Ni stopping time 0.748 -> 1.004 +- 0.022 ps (the original author's 0.966 +- 0.027, previously unexplained). Ni reference regenerated. |
| 2bdceb0, 25128d5 | **Below a table's lowest energy, Geant4's built-in stopping is used** (electronic: G4IonParametrisedLossModel, also inside the range-table integration; nuclear: ICRU49). Decided by the user. Stopping times: Sorin 1.519 -> 1.379 ps, Ni 0.834 -> 0.748 ps; almost all from the nuclear part. The report prints table/Geant4 at each hand-over point: nuclear 0.62-0.74; electronic 0.13-0.49 (Geant4's low-energy electronic stopping for heavy ions is far above SRIM, but adds only ~1% to the Sorin time). References regenerated. |
| bacd8f0, 68a6795 | APCAD GUI zoom. `APCAD_1.0/uiscale.h`: `UIS(px)` scales every pixel size, `UIFont()` scales font names, ROOT `Gui.*Font` resources scaled before TApplication. Factor `APCAD_SCALE` env var, **default 1.5** (the user found 2 too big). **All new GUI code must wrap pixel sizes in `UIS()`** and fonts in `UIFont()`. |
| f82928a | APCAD StopSim form: big **Run StopSim** button + progress bar + status line. Writes `<output>_run.mac` (adds `/StopSim/run/progressInterval 1 s`), forks `bin/stopsim`, logs to `<output>_run.log`, polls the log with a TTimer. Stop button: 1st click SIGINT (graceful), 2nd kills. StopSim: SIGINT/SIGTERM soft-aborts the run and still writes output. |
| 09454e6 | APCAD: fixed the crash when changing the number of target layers (rows deleted parent-first inside their own signal; now deep cleanup + deferred `DeleteWindow()`). |
| a6d4ed3 | APCAD Makefile: `-MMD -MP` header dependencies. A stale `rootapp.o` had caused a `malloc(): invalid size` crash. |
| 3989da8 | `/StopSim/run/stopAfterReactions N` (run ends after N *recorded* reactions; `/run/beamOn` becomes a cap). Progress line every `/StopSim/run/progressInterval` (default 10 s). InfoTree gains `BeamIons`, `Reactions`, `RecordedReactions`. A failed macro now exits 1 (on 10.4 detected by watching G4cerr for "Batch is interrupted", working around a 10.4 bug where cerr transformers only run if a cout transformer exists). APCAD form: "Stop after N recorded reactions" checkbox. |
| 6e9b753 | `StopSimReport`: startup table of the stopping source per ion x material (external table vs Geant4 built-in), per-step counters (energy range seen, steps/flight time outside the table range), stored in Stopmat.root as TObjString `StopSimReport` (together with the run summary). A missing table gives a G4Exception instead of a deliberate segfault. |
| 891d5c5 | Nuclear dE/dx outside the table range: linear to 0 below the first point, last value held above (was an out-of-bounds read). |
| 9ad66ec | Histogram fix: out-of-bounds read and wrong axis in layer histograms. |
| c85e00d | `override` everywhere, made a build error. |
| 736905c | Test suite + ROADMAP. |
| 51e6dd3 | **Nuclear tables were never applied** in the original code: G4NuclearStopping calls `ComputeDEDXPerVolume`, which StopSim did not override (ICRU49's is `final`). Fixed with `StopSimNucStopWrapper`. Effect: Ni stopping time 0.697 -> 0.834 ps (+20%), Sorin 1.367 -> 1.519 ps (+11%). |

## Contracts that must not break

- **Stopmat.root names** read by APCAD: `TraceTree` branches `Velocity X/Y/Z/Beta`,
  `Layer`, `Vertex`, `Exit{T,B}{theta,phi,beta,kinE,point}`,
  `{TargetLike,BeamLike}{Stopped,Escaped}`; `InfoTree` `nLayers`, `LayerMat1..5`,
  `LayerThick`, `timeRes`, `MaxTime`, `MaxBeta`, `TrackBeamLike`. Adding is fine;
  renaming or changing meaning is not.
- **Macro commands** written and parsed by `APCAD_1.0/stopsim.cxx`
  (`SetupMacro()` writes, `ProcessCommand()` imports). New commands need both.

## Known physics issues / open decisions (ask the user, don't decide alone)

1. **Below-table energies**: DONE (see 25128d5). Geant4 built-in below each
   table's lowest energy. Regenerating the SRIM tables down to 1 keV would
   still make the electronic part more accurate (the tables would then cover
   it), with no code change needed.
2. **Geant4 11**: electronic tables are silently ignored there.
   `G4VEmModel::CorrectionsAlongStep` changed signature from
   `(couple, dp, eloss&, niel&, length)` to `(couple, dp, const length&, eloss&)`.
   `G4EmProcessOptions` was removed (use `G4EmParameters`). This is ROADMAP
   step 3; validate statistically against the 10.4 references.
3. **Ni case**: the user said "We'll handle Ni another day". **Don't modify Ni
   data files unprompted.** The descending-table problem is fixed (see 305d19e).
   OPEN, waiting for the user: the transfer table's angle is the **ejectile's**
   CM angle; theta_cm is sampled over 0-180 deg and a table ending below 180
   (Ni: 20 deg) has its last value extended to 180. Restricting sampling to the
   table range changes Ni from 1.00 to 0.16 ps (recoil beta 0.0144 -> 0.0020).
   Don't change this without the user's decision.

## Next tasks (ROADMAP step 2 remainder, then 3 and 4)

1. (done: strict cross-section reader)
2. **End-of-run diagnostics**: recoil summary (stop layers, escapes), energy
   coverage, histogram of sampled reaction angles, and an optional diagnostics
   PDF/macro.
3. Step 3 port to Geant4 11.5 (latest release 11.5, 2026-12-04).
4. Step 4: multithreading (per-thread histograms merged at end of run; shared
   atomic reaction counter for `stopAfterReactions`), and a 2D drawing of the
   target layers in APCAD's StopSim form (use `UIS()` for sizes).

## Sorin experiment (user's current data, `Sorin/`)

- 151Eu(11B,10Be)152Gd, Au/Eu/Au target. `Sorin/sorin.mac`. The cross-section
  table is a **placeholder template** (Gd recoils forward); someone else will
  provide the real one. Spectra were converted to APCAD `.spc` with
  `Sorin/dat2spc.py` (`Sorin/779keV_Spectra.spc`).
- `setup_estimated.det`: RoSphere detector geometry with phi converted to
  -180..180. Detector "B3" (a 70 deg detector) is missing from the data; which one
  it is is unknown.
- The data are particle-gated, but the particle detector geometry is not in
  StopSim yet. Open items: particle detector geometry and gating, B3
  identity, 152Eu efficiency calibration.
- `Sorin/Stopmat.root` was made with the old build (no nuclear tables). Rerun
  with `stopsim` (or the Run button) for corrected stopping times.

## Working style the user expects

- Direct, concise answers. The user is a nuclear physicist who knows the
  physics; explain software and Geant4 internals, not DSAM basics.
- Verify before claiming: build, run the tests, quote numbers. Say plainly
  when something is untested. The assistant has no view of the GUI, so GUI
  changes must be tried by the user.
- Confirm before anything hard to undo or physics-changing. Don't touch the Ni
  files unprompted.
- Temporary files go in a scratch dir, not the repo.
