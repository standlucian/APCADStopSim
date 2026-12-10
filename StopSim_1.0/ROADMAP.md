# StopSim rewrite roadmap

Branch: `main` (the untouched original is on `legacy`). Goal: port StopSim to current Geant4 (11.5), fix
silent physics bugs, add clarity and functionality, without breaking APCAD.

## Fixed contracts (must not break)

- **Output file**: APCAD reads `Stopmat.root` by exact names: `TraceTree`
  (branches `Velocity X/Y/Z/Beta`, `Layer`, `Vertex`, `Exit{T,B}{theta,phi,beta,kinE,point}`,
  `{TargetLike,BeamLike}{Stopped,Escaped}`) and `InfoTree` (`nLayers`,
  `LayerMat1..5`, `LayerThick`, `timeRes`, `MaxTime`, `MaxBeta`, `TrackBeamLike`).
  New information may be added; existing names and meanings may not change.
- **Macro commands**: APCAD's "Simulate ion stopping" form (`APCAD_1.0/stopsim.cxx`)
  writes and imports macros using the existing `/StopSim/...` commands. Keep
  them working; new commands may be added.

## Steps

1. **Reference tests** — `tests/`: fixed-seed cases (Ni, Sorin, example),
   summaries, exact and statistical comparison. *Done.*
2. **Bug fixes and transparency, on Geant4 10.4**
   - [x] external nuclear dE/dx tables actually applied (`StopSimNucStopWrapper`)
   - [ ] `override` on every Geant4 hook, so API drift is a compile error
   - [ ] strict cross-section reader: ascending energies, `#` comments and
         blank lines allowed, refuse/flag energies outside the table
   - [ ] startup report per ion x material: electronic and nuclear stopping
         source (external table or Geant4 built-in), table energy ranges
   - [ ] run-time counters: steps outside table ranges, Geant4 fallbacks;
         stored in the output file
   - [ ] progress output (events, reactions, rate, ETA)
   - [ ] end-of-run summary (recoils, stop layers, escapes, energy coverage,
         sampled reaction angles) and a diagnostics plot file
3. **Port to Geant4 11.5**: new `CorrectionsAlongStep` signature,
   `G4EmProcessOptions` -> `G4EmParameters`, modern CMake. Validate against
   `tests/reference` statistically; explain every difference.
4. **Functionality**
   - [ ] multithreading (per-thread histogramming with merge at end of run)
   - [ ] APCAD StopSim form: **Run** button (export macro, launch `stopsim`,
         show progress) and a **2D drawing of the target layers**

## Decisions

- 2026-12-10: run button and target visualisation go into APCAD's existing
  StopSim form (not a separate Geant4 GUI).
- Every step is checked with `tests/`; physics changes regenerate the
  reference in their own commit with the reason in the message.
