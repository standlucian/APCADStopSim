# StopSim rewrite roadmap

Branch: `main` (the untouched original is on `legacy`). Goal: port StopSim to current Geant4 (11.5), fix
silent physics bugs, add clarity and functionality, without breaking APCAD.

## Fixed contracts (must not break)

- **Output file**: APCAD reads `Stopmat.root` by exact names: `TraceTree`
  (branches `Velocity X/Y/Z/Beta`, `Layer`, `Vertex`, `Exit{T,B}{theta,phi,beta,kinE,point}`,
  `{TargetLike,BeamLike}{Stopped,Escaped}`) and `InfoTree` (`nLayers`,
  `LayerMat1..5`, `LayerThick`, `timeRes`, `MaxTime`, `MaxBeta`, `TrackBeamLike`).
  New information may be added; existing names and meanings may not change.
  Added so far: `StopSimReport` (TObjString: run summary + stopping-power
  sources), InfoTree `BeamIons`, `Reactions`, `RecordedReactions`.
- **Macro commands**: APCAD's "Simulate ion stopping" form (`APCAD_1.0/stopsim.cxx`)
  writes and imports macros using the existing `/StopSim/...` commands. Keep
  them working; new commands may be added.

## Steps

1. **Reference tests** — `tests/`: fixed-seed cases (Ni, Sorin, example),
   summaries, exact and statistical comparison. *Done.*
2. **Bug fixes and transparency, on Geant4 10.4**
   - [x] external nuclear dE/dx tables actually applied (`StopSimNucStopWrapper`)
   - [x] `override` on every Geant4 hook, so API drift is a compile error
   - [x] strict cross-section reader (305d19e): comments/blank lines, fatal
         errors with line numbers, energies sorted, clamp outside the range,
         report. Changed Ni (descending table now read right): 0.748 -> 1.004 ps.
   - [x] transfer tables whose angles end below 180 deg: the user must choose
         `/StopSim/Transfer/aboveMaxAngle zero|last` (fatal error otherwise;
         APCAD form asks too). Ni test uses `zero`: 1.004 -> 0.162 ps.
   - [x] startup report per ion x material: electronic and nuclear stopping
         source (external table or Geant4 built-in), table energy ranges
   - [x] run-time counters: steps outside table ranges, Geant4 fallbacks;
         stored in the output file (`StopSimReport` TObjString in Stopmat.root)
   - [x] unreadable/empty dE/dx table is a G4Exception, not a segfault
   - [x] below a table's lowest energy (tables start at 10 keV, ions are
         tracked to 1 keV): Geant4 built-in stopping (decided 2026-12-10).
         Sorin 1.519 -> 1.379 ps, Ni 0.834 -> 0.748 ps; mostly the nuclear
         part. The report prints table/Geant4 at each hand-over point.
   - [x] progress output (events, reactions, rate, ETA):
         `/StopSim/run/progressInterval` (default 10 s)
   - [x] run length by number of recorded reactions:
         `/StopSim/run/stopAfterReactions N` (`/run/beamOn` becomes a cap; warns if
         no reactions, or if the cap is hit first); APCAD form: "Stop after N
         recorded reactions". Test case `sorin_reactions`.
   - [x] failed macro command gives exit status 1 (was 0)
   - [x] end-of-run summary (`StopSimDiagnostics`): stopping time, stopped vs
         escaped, end and reaction layers, vertex depth, initial beta and angle,
         beam energy and CM angle of the transfer reactions, chi2 check of the
         sampled CM angles against the table. In the log, in the StopSimReport,
         as histograms in `Diagnostics/` and in `<output>_diagnostics.pdf`
         (`/StopSim/run/diagnosticsPlots false` to skip the PDF).
3. **Port to Geant4 11.5** — *done 2026-12-10: `stopsim` (and APCAD's Run
   button) runs the 11.5 build; `stopsim-g4-10.4` the same code on 10.4.
   References regenerated on 11.5, 10.4 ones kept in `tests/reference*_g4-10.4`.*: new `CorrectionsAlongStep` signature,
   `G4EmProcessOptions` -> `G4EmParameters`, modern CMake. Validate against
   `tests/reference` statistically; explain every difference.
   - [x] builds against 10.4 and 11.5 (`StopSimG4Compat.hh`, version checks);
         10.4 stays bit-identical to its references. Builds:
         `build.sh ../StopSim_build_main` (11.5, default),
         `build.sh ../StopSim_build_main_g4-10.4 /home/lucian/geant4-v10-install`.
   - [x] external el. tables used on 11.5 (hook ported, steps counted)
   - [x] `/StopSim/run/printBuiltinDEDX`: Geant4's own dE/dx per ion x material
   - [x] 10000-trace comparison (`tests/cases/long`) 10.4 vs 11.5:
         Ni with `tableAngle recoil` (the right reading, see below):
         1.3749 -> 1.3768 ps (+0.14%; 6.8 sigma, because all recoils stop
         after nearly the same time: error 0.0002 ps). Cause: multiple
         scattering. With msc off both give 1.3768/1.3771 ps (0.7 sigma);
         10.4's ion msc widens the time spread (rms 0.029 vs 0.015 ps) and
         shortens the mean by ~1.5 fs. Fluctuations off: gap unchanged.
         Earlier comparison (Ni table read as ejectile angle, obsolete):
         stopping time Ni 0.1661 -> 0.1653 ps (-0.5%, 0.7 sigma),
         Sorin 1.3833 -> 1.3885 ps (+0.4%, 0.7 sigma); stop layers, initial
         beta/angle, vertex all within 2 sigma. One real change: in Ni the
         12C ejectile leaves the target more often (43% -> 51%); 12C has no
         table, so this is the along-step change below. It only matters with
         ForceBeamLikeExit (not used in the Ni case).
   - Differences found so far (Geant4 itself, not StopSim):
     - Europium: Geant4's built-in electronic dE/dx below ~20 keV is half in
       11.5 (Gold unchanged). Only used below the tables' 10 keV (Gd152:
       ~4% of the flight time in Eu). Sorin +0.6%, within errors.
     - ions without a table (example: Sn120 in C/Cu): 10.4's
       G4IonParametrisedLossModel added an effective-charge correction and
       high-order corrections along each step; 11.5 dropped them. Stopping
       time +0.7% (+1.1% without msc). Tabulated dE/dx identical.
4. **Functionality**
   - [x] multithreading (Geant4 11.5 build; output independent of the thread count)
     - [x] counters thread-safe: StopSimReport step counts per thread, merged
           at end of run; Diagnostics hooks locked; RunControl atomic, aborts
           through the master run manager; transfer reaction counters shared
     - [x] physics list process/model pointers thread-local; reaction
           processes' material tables per instance (were static); table
           reporting, RegisterTable and XSec histograms master-only; master
           reads the transfer table at the start of the run
     - [x] split StopSimHisto: per-thread StopSimTraceRecorder (event logic,
           selections) hands finished traces to StopSimHisto (settings,
           layers, ROOT file), which sorts them by event ID at the end of the
           run (FinishTraces), so the output does not depend on the thread
           count; traces are held in memory until then (~6 kB each).
           Reaction target: traces/counts after the event of the target-th
           recorded reaction are dropped (needs event modulo 1, step below).
           Stepping action per thread; /StopSim/stepping/verbose is a shared
           setting. Exit angle/beta/energy are now reset at each beam ion
           (were the previous event's values when that ion did not exit or
           stop; no reference changed)
     - [x] main (Geant4 11.5 build): G4MTRunManager (not the task-based
           default: its workers report the master's commands as unknown),
           all hardware threads by default, `/run/numberOfThreads N` in the
           macro (bin/stopsim unsets G4FORCENUMBEROFTHREADS from ~/.bashrc,
           which would override it), event modulo 1. The 10.4 build stays
           sequential. StopSimActionInitialization: generator, stepping and
           event action per worker; run action (book, reports, save) on the
           master, with its own particle source (/gps/ settings are shared).
           Master-only messengers are left broadcast: workers ignore unknown
           commands. Coulex: one table cache for all threads (CLX/DWEIKO use
           fixed file names, so one thread at a time), filled by the master at
           the start of the run (histograms); untested, CLX/DWEIKO are not
           installed here. Coulex is left as is for now (2026-12-11): warning
           in the code, in the manual addendum (last page of Manual.pdf), in
           the log (StopSimCoulexMT) and in APCAD (confirmation before a Coulex
           run on several threads). Worker threads print no table/settings echoes.
           Wall-clock run time (clock() added up all threads). Thread count in
           the "Run started" line.
     - [x] Geant4 11.5 bug, found by 1 vs N threads: G4IonParametrisedLossModel
           ::CorrectionsAlongStep scales the loss by q2/chargeSquareRatio, a
           member that its cache rebuilds overwrite (dE/dx cache for a new
           ion/material, range vectors built at first use), so the first step
           of a track without external table depended on the ion the thread had
           tracked before (e.g. 0.240 vs 0.205 MeV for 13C entering Ni).
           StopSimElStopModel fills the caches and sets the start-of-step value
           first. 10.4 path unchanged. Also FindIon -> GetIon (FindIon sees only
           the calling thread's ions).
     - [x] reaction target on N threads: the transfer summary and the CM-angle
           check keep only the written events, in event order (samples carry
           the event ID); the stopping-power step counts include the extra
           events and the report says how many
     - [x] tests: `STOPSIM_THREADS=N run_tests.sh ...`; 1, 7 and 20 threads
           give identical summaries and end-of-run reports (except the step
           counts above); 10.4 bit-identical to its references; 20 threads:
           2-5 s per case instead of 16-69 s
     - [x] 11.5 references regenerated (random streams now come per event
           from the master, plus the charge fix above). All within 3 sigma of
           the old ones; stopping time e.g. ni10um_10k 1.37683 -> 1.37636 ps
           (1.5 sigma), sorin_10k 1.3885 -> 1.3976 ps (1.2 sigma). Long cases
           checked 20 vs 7 threads exact, short ones 1 vs 20.
     - [x] APCAD form: "CPU threads" next to the Run button (0 = all, the
           default; N writes `/run/numberOfThreads N` before /run/initialize;
           imported from macros)
   - [x] APCAD StopSim form: **Run** button (writes `<out>_run.mac`, launches
         `bin/stopsim` in the background, progress bar, Stop = graceful SIGINT)
   - [x] Target audit before the drawing (2026-12-12):
     - [x] StopSim: world volume has its own y half-size (the target stuck
           out of it above ~48 deg rotation; overlap check now clean up to 89)
     - [x] StopSim: unknown material in setMatN, a bad formula/state in
           /geometry/material/add, or setLayerNumber outside 1-5 now stop the
           macro (were: layer silently Lead, or a half-built material)
     - [x] form: layers keep material/thickness when the layer count changes;
           material checks as in StopSim; user materials removable; CsI, Air,
           HeGold offered; gas densities written in full (%.10g); target
           rotation limited to |rot| < 90 deg; CenterAtOrigin checkbox
     - [x] built-in single-element targets, in StopSim and the form: every
           element solid at room temperature and long-lived up to U (74
           materials with Air, CsI, HeGold)
     - [x] all single elements on the Geant4 NIST densities, the older
           entries too: Al 2.7->2.699, Si 2.329->2.33, C 2.26->2.0,
           Cu 8.92->8.96, Pb 11.3->11.35, Ta 16.65->16.654,
           Gd 7.901->7.9004, Ti 4.506->4.54; Ni (8.9->8.902) and Eu
           (5.24->5.243) now built in (the test macros no longer define
           them). Same um thickness = different mg/cm2, so the
           references were regenerated
     - [x] StopSim: CenterAtOrigin for rotated targets: the output origin is
           now the middle of the target along the beam axis
           (offset + full thickness/(2 cos rot)); it used full thickness/2,
           short of the middle by up to ~20% of the thickness at 45 deg.
           ni10um at 60 deg: mean vertex -9.3 um (0 deg: -4.3 um)
     - [x] form import: starts from StopSim's defaults, reads thickness units,
           applies them with the layer's final material, and lists what
           StopSim would ignore or refuse
   - [x] APCAD StopSim form: **2D drawing of the target layers** (Target
         tab, above "Define Material"): top view as StopSimDetectorConstruction
         builds it (rotation sign checked against the layer centres StopSim
         prints), beam arrow and beam spot (+-half, 3 sigma), target size as
         written to the macro; thin layers enlarged ("not to scale"), legend
         with mg/cm2 and um; redraws on every target change and tab switch
   - [x] form: material lists jump to the next material starting with a
         typed letter (either case, repeat = next); list ~20 rows tall.
         Imported thicknesses rounded to the shortest mg/cm2 that gives the
         um the macro wrote (old %f macros: 0.155280 um Au -> 0.3, not
         0.300001), never by more than 1e-5
   - [x] form, Target tab finishing touches (2026-12-13):
     - thickness unit per layer (mg/cm2 or um); switching converts the
       number shown, changing the material keeps the number in its unit;
       the macro still gets um (a um entry is written exactly). Import
       shows mg/cm2 as before
     - up/down buttons per layer and a "Reverse" button (the Output tab's
       kill-tracking layer is not renumbered: it counts from the beam side)
     - totals under the layers: mg/cm2 and um, and along the beam
       (/ cos rot) for a rotated target
     - drawing hatches the layers where unexcited ions are not tracked
       (Output tab, with Coulex or transfer on)
     - "Save drawing..." as PNG, PDF, SVG or EPS (vector page sized to the
       drawing); default name `<output>_target.png`
     - "Origin at target centre" checkbox moved into the top row to make room
     - rows fitted to the window at the default 1.5 scale (measured): top
       row "Layers:" / "Rotation (Y):", layer rows "Layer n:", and the
       along-beam total on a second line (the checkbox, the down arrow and
       "Save drawing..." were off screen)
   - [x] form, Beam tab audit (2026-12-13):
     - import: a sharp energy (/gps/energy) now sets the unit to MeV; it
       stayed at MeV/u if the form showed that, so 60 MeV 13C came back
       as 780 MeV on export
     - import lists what the form drops (any unknown command, e.g.
       /gps/ang/..., /gps/ene/type Lin; /gps/direction other than 0 0 1,
       /gps/pos/centre other than 0, /gps/particle other than ion);
       /gps/ene/type Mono and /gps/pos/type Point are understood
     - checks before writing: Z, A >= 1, Z <= A (message said "Z<A"),
       energy > 0, widths and spot sizes >= 0, ion and reaction counts >= 1
     - energy-width and beam-spot rows built once and shown/hidden (the
       width unit menu sat in two rows; hidden widgets left fragments)
     - Coulex energy range: a width in % is taken of the beam energy (was
       of the energy plus two bins); shared BeamEnergyMeV/BeamSigmaMeV
     - initial charge state field removed for now: the form writes
       `/gps/ion Z A Z 0` (fully stripped, Geant4's default; the old default
       0 started every ion neutral). Import keeps no other Q and says so.
       See "To investigate"
     - the isotope is shown next to Z and A (e.g. "11B"), with a hint
       when A < Z or no element has that Z
     - Gaussian energy: a small plot right of the energy rows (mean
       +-4 sigma, +-1 sigma shaded, FWHM in MeV and %), redrawn on any
       change of energy, width, units or A
     - beam spot shape: Circle (default; /gps/pos/shape Circle +
       /gps/pos/radius, sigma_x/sigma_y) or Rectangle (halfx/halfy, GPS's
       default shape, so older macros import unchanged); import also reads
       /gps/pos/radius and /gps/pos/sigma_r. Rows relabelled (Radius / Half
       width X, Half width Y, Sigma X, Sigma Y) with tooltips
     - beam spot plot right of those rows: beam's-eye view to scale
       (uniform disc/rectangle smeared by the Gaussians, nominal edge
       dashed), x projection above, y projection right
     - "Stop after N recorded reactions" greys out the number of primary
       ions and shows two optional caps under it: at most N beam ions
       (/run/beamOn; unticked writes 2147483647 = none) and at most T of
       run time (s/min/h, /StopSim/run/maxTime in s). Old macros import
       with their /run/beamOn as the beam-ion cap. The Run progress bar
       also follows the time limit
   - [x] StopSim: /StopSim/run/maxTime T (2026-12-13): wall-clock limit;
         soft stop like Ctrl-C (events in progress finish, output written
         as usual; a stop on time does not bias the traces). /run/beamOn
         2147483647 is reported as "no beam-ion limit". Progress lines show
         "elapsed/limit"; summary gives the limit and "(time limit
         reached)". References unchanged (all four cases exact)
   - [ ] APCAD StopSim form: show the end-of-run summary and the diagnostics
         plots in the app after a run (from the StopSimReport and the
         `Diagnostics/` folder of the output file)

## To investigate

- **Initial charge state of the beam ions.** The ions start with Q from
  `/gps/ion Z A Q`, but Geant4's ion energy loss and StopSim's electronic
  stopping (`StopSimElStopModel`, `GetChargeSquareRatio`) use the
  equilibrium effective charge from the first step on; there is no
  charge-exchange model. ni10um with Q = 0, 3, 6 and the same seed: results
  agree to ~8 digits (only the first step differs). To find out: where
  exactly Q still enters; whether non-equilibrium charge states matter for
  any target StopSim is used for (thin or gas layers, where equilibrium
  takes longer); whether the form should offer Q again (removed 2026-12-13,
  Q = Z written).
- **Target thickness uncertainty, single layer.** How an uncertainty on one
  layer's thickness propagates into the results (stopping time, reaction
  vertex depth, exit energies and angles, the lifetime APCAD fits); whether
  StopSim/APCAD should offer it (e.g. runs at +-1 sigma, or sampling the
  thickness per event).
- **Target thickness uncertainty, several layers.** The same for multi-layer
  targets: each layer's uncertainty and their correlations (e.g. a total
  thickness known better than its parts), and how they combine.
- **Beam dispersion, error propagation.** How the spread of the beam (the
  energy width, Gaussian sigma; and the spatial spot: radius / half widths
  and sigmas, which matter for rotated targets) and the uncertainties on
  them propagate into the results (stopping time, reaction vertex depth,
  exit energies and angles, the lifetime APCAD fits).

## Decisions

- 2026-12-10: run button and target visualisation go into APCAD's existing
  StopSim form (not a separate Geant4 GUI).
- Every step is checked with `tests/`; physics changes regenerate the
  reference in their own commit with the reason in the message.
