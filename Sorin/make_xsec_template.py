#!/usr/bin/env python3
"""TEMPORARY placeholder transfer cross-section table for StopSim:
151Eu(11B,10Be)152Gd, beam 44 MeV.  Replace with real (e.g. DWBA) values.

StopSim table format (G4TransferReaction::ReadXSecTable):
  - one line per (energy, angle):   E_beam/MeV   theta_cm/deg   sigma/mb
  - NO header, NO comments, NO blank lines (a blank line re-adds the previous row)
  - energies in ASCENDING order, at least 2 energies, identical angle grid each
  - theta_cm is the angle of the BEAM-LIKE ejectile (10Be) in the CM frame;
    the 152Gd recoil goes at 180 deg - theta_cm in CM
  - StopSim draws theta_cm uniformly in 0..180 deg and gives it the weight of the
    first table angle >= theta_cm, i.e. a row at angle a covers (a - step, a].
    The value is the cross section integrated over that angular bin (no sin
    weighting); total sigma = 2*pi * sum over the bins.

Shape used here: flat for 10Be theta_cm in (THETA_MIN, 180] deg, zero elsewhere.
With THETA_MIN = 150 every 152Gd recoil goes forward within ~14 deg of the beam
(lab), at 9.1-10.0 MeV (44 MeV beam, Ex = 1.232 MeV).

Usage: make_xsec_template.py [OUTPUT]
"""
import sys

ENERGIES = [40.0, 42.0, 44.0, 46.0]  # MeV; brackets the beam in the Eu layer (~43-44 MeV)
STEP = 5                             # deg, angle grid 0..180
THETA_MIN = 150                      # deg; 10Be CM angles above this get weight
SIGMA_BIN = 1.0                      # mb per bin (arbitrary normalisation)

out = sys.argv[1] if len(sys.argv) > 1 else 'CrossSection_151Eu_11B_10Be_TEMPLATE.txt'
with open(out, 'w') as f:
    for e in ENERGIES:
        for a in range(0, 181, STEP):
            s = SIGMA_BIN if a > THETA_MIN else 0.0
            f.write(f'{e:g}\t{a}\t{s:g}\n')
print(f'wrote {out}')
