# NanoW

Geant4 simulation of a charged-particle beam (120 GeV protons) hitting an **SMSPD**
(Superconducting Micro-wire Single-Photon Detector): an array of thin WSi wire strips on
an amorphous-Si / SiO₂ substrate. It measures **how much energy is deposited in the wires**
as a function of where the beam hits, to study the detector's response to ionizing particles.

## Requirements

Everything runs inside an Apptainer container that already has Geant4 11.2.2 + ROOT + Gmsh:

```
/home/users/lumori/g4cmp-project/SMSPDs/RISQTutorial.sif
```

The helper scripts use that path by default. Override it with `export NANOW_SIF=/path/to.sif`
if yours differs. You do **not** need Geant4/ROOT installed on the host.

## Build

```bash
./build.sh          # compiles ./sim
./build.sh clean    # wipe objects and rebuild from scratch
```

## Run

```bash
./run.sh [mode] [nevents] [outname]
```

- `mode`    — EM physics: `standard` | `option4` | `pai` | `pai_photon`  (default `option4`)
- `nevents` — number of beam particles                     (default `2000`)
- `outname` — result file `Results/<outname>.root`         (default `run_<mode>`)

The beam position is scanned randomly over a ±25 µm window (`-rndgun`, baked into `run.sh`).
Each run writes a ROOT file with two trees — `Event` (per-event total Edep + beam X/Y) and
`Hits` (per-hit Edep, position, time, particle) — **plus a sidecar `Results/<outname>.json`
manifest** recording the full config (used by the analysis layer).

### About the physics modes
- `standard`   — `G4EmStandardPhysics`: continuous energy loss (deposits the *mean* every crossing).
- `option4`    — `G4EmStandardPhysics_option4`: most accurate standard EM.
- `pai`        — `option4` + `G4PAIModel` on the wire region: correct **thin-film** energy-loss
                 statistics (discrete collisions / δ-rays). **Note: ~10× slower.**
- `pai_photon` — same, with `G4PAIPhotModel` (splits out explicit photon emission).

### Axes (run knobs, set via env vars)

Each is an independent axis of the study; unset uses the default shown.

- `NANOW_PARTICLE`     — beam species: `proton` | `pi+` | `pi-` | `mu+` | `mu-` | `e-` | …  (default `proton`)
- `NANOW_MOMENTUM_GEV` — beam momentum in GeV                                   (default `120`)
- `NANOW_HADRONIC`     — `on` to add hadronic + muon-nuclear physics (needed for realistic pions)  (default off)
- `NANOW_WIRE_CUT_UM`  — production cut inside the wire region, in µm           (default: global 1 mm)
- `NANOW_CUT_EMIN_EV`  — production-cut energy-range floor, in eV               (default `25`)
- `NANOW_WIRE_STEP_NM` — max step length inside the wire, in nm                 (default: no limit)

```bash
NANOW_PARTICLE=mu+ NANOW_HADRONIC=on ./run.sh pai 5000 mu_pai
```

### Sweeps (`metarun.sh`)

Run a grid over one or more axes into a tagged folder. Each axis is a space-separated env
list; an axis you don't set collapses to a single default (so it's skipped as a sweep), and
the script runs the **product** of the active axes, one manifest per run.

```bash
PARTICLES="proton pi+ mu+" ./metarun.sh beam 20000 5000   # 3 particles × 4 modes = 12 runs
MODES="pai" WIRE_CUTS="0.001 0.005 0.01" ./metarun.sh cutscan 5000   # a cut scan
DRYRUN=1 PARTICLES="proton mu+" ./metarun.sh test         # preview the plan, run nothing
```

Axis env lists: `PARTICLES`, `MODES`, `MOMENTA`, `HADRONIC`, `WIRE_CUTS`, `EMINS`, `WIRE_STEPS`.
Each axis also accepts its per-run knob name (e.g. `NANOW_WIRE_STEP_NM="0.01 0.05 0.1 1"` works the
same as `WIRE_STEPS=...`), so a space-separated `NANOW_*` value is swept rather than silently dropped.

## Analyze

Analysis is in Python (`nw_analysis.py`), run in the `nanow` micromamba env (has `uproot`):

```bash
micromamba activate nanow
```

A run = one `.root` + its `.json` manifest. `RunSet` discovers them all under `Results/`
(recursively — folder layout doesn't matter, config is read from the manifests). A plot is a
**slice** of config space: pick one axis to `vary` (the legend), fix the rest with `where={...}`.

```python
from nw_analysis import RunSet
rs = RunSet("Results")

rs.axes()                                   # what axes/values exist -> what you can vary or fix
rs.table(where={"tag": "beam"})             # summary row per run: every axis + events/eff/mean/RMS

rs.spectrum(vary="mode",     where={"particle": "proton"})            # overlay the physics modes
rs.spectrum(vary="particle", where={"mode": "pai"}, density=True)     # compare species (shape, normalised)
rs.efficiency(vary="wire_cut_um", where={"particle": "proton", "mode": "pai"})   # eff vs a knob
rs.xymap(where={"tag": "beam", "particle": "proton", "mode": "pai"}, lognorm=True)  # Edep-vs-position
```

`analysis.ipynb` wraps these calls. (Legacy ROOT macros in `Results/*.C` still work but are superseded.)

## Entering the container manually

To get an interactive shell inside the container — e.g. for debugging, or to make extra
host directories visible — use `apptainer exec` with `--bind` for any paths you need:

```bash
# generic example (set NANOW_SIF to your .sif path first):
apptainer exec --cleanenv --bind /host/path:/container/path "$NANOW_SIF" bash
# then inside the shell, set up the Geant4 11.2.2 environment:
source _in_container.sh
```

`--bind A:B` mounts host directory `A` at path `B` inside the container (repeat `--bind`
for several). `--cleanenv` avoids leaking your host shell environment into the container.


## Example: reproduce the basic result

```bash
./build.sh
./run.sh standard 2000 run_standard
./run.sh option4  2000 run_option4
./run.sh pai      1000 run_pai      # slower
./analyze.sh compare.C
```

Open `Results/nw_spectrum_compare.png`. You should see that `standard`/`option4` deposit a
fixed ~3.6 eV in every wire crossing (~60% of protons), while `pai` shows the physical
picture: energy deposition in a 3 nm wire is **rare but large** (δ-ray dominated) — most
protons deposit nothing in the wire.

## Layout

```
sim.cc, src_G4/      simulation source (geometry, physics, generator, readout)
  physics.{hh,cc}    physics list (standard/option4/pai switch + optional hadronic)
  construction.cc    detector geometry (substrate, SiO2, WSi wire strips, WireRegion)
  generator.cc       beam gun: configurable species & momentum (+ random-XY scan)
  detector.cc, run.cc  sensitive detector + ROOT ntuple output
nw_analysis.py       analysis layer (RunSet: discover, slice, plot)
analysis.ipynb       notebook wrapping nw_analysis
Results/             per-run .root + .json manifest, organised in tag folders
build.sh, run.sh, metarun.sh, _in_container.sh   container wrappers (+ sweeps)
```

> Build artifacts (`*.o`, `sim`), run outputs (`Results/*.root`) and plots (`Results/*.png`)
> are git-ignored — regenerate them with the scripts above.
