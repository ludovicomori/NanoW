#!/bin/bash
# Run the NanoW simulation inside the container.
#   usage: ./run.sh [mode] [nevents] [outname]
#   mode    = standard | option4 | pai | pai_photon   (EM physics; default option4)
#   nevents = number of beam particles                  (default 2000)
#   outname = Results/<outname>.root                    (default run_<mode>)
# example: ./run.sh pai 1000 run_pai
#
# Beam + physics knobs (env vars, empty => in-code default):
#   NANOW_PARTICLE      beam species (proton|pi+|pi-|mu+|mu-|e-|...)  default proton
#   NANOW_MOMENTUM_GEV  beam momentum in GeV                          default 120
#   NANOW_HADRONIC      on|1 to add hadronic + muon-nuclear physics   default off
#   NANOW_WIRE_STEP_NM  wire max step (nm)                            default no limit
#   NANOW_CUT_EMIN_EV   production-cut energy-range floor (eV)        default 25 eV
#   NANOW_WIRE_CUT_UM   WireRegion production cut (um)                default global 1 mm
#
# Each run writes a sidecar manifest Results/<outname>.json recording its full config,
# so the analysis layer (nw_analysis.py) can slice/compare runs along any axis.
set -e
DIR="$(cd "$(dirname "$0")" && pwd)"
SIF="${NANOW_SIF:-/home/users/lumori/g4cmp-project/SMSPDs/RISQTutorial.sif}"

MODE="${1:-option4}"
N="${2:-2000}"
OUT="${3:-run_$MODE}"

mkdir -p "$DIR/Results/$(dirname "$OUT")"
# forward optional knobs into the container (empty => use the in-code defaults)
PART="${NANOW_PARTICLE:-}"          # beam species; empty => proton
MOM="${NANOW_MOMENTUM_GEV:-}"       # beam momentum (GeV); empty => 120
HAD="${NANOW_HADRONIC:-}"           # hadronic physics; empty/off => EM-only
WSTEP="${NANOW_WIRE_STEP_NM:-}"     # wire max step (nm); empty => no limit
EMIN="${NANOW_CUT_EMIN_EV:-}"       # production-cut energy-range floor (eV); empty => 25 eV
WCUT="${NANOW_WIRE_CUT_UM:-}"       # WireRegion production cut (um); empty => inherit global 1mm
apptainer exec --cleanenv "$SIF" bash -c "
  source '$DIR/_in_container.sh'
  cd '$DIR'
  NANOW_PARTICLE='$PART' NANOW_MOMENTUM_GEV='$MOM' NANOW_HADRONIC='$HAD' \
  NANOW_WIRE_STEP_NM='$WSTEP' NANOW_CUT_EMIN_EV='$EMIN' NANOW_WIRE_CUT_UM='$WCUT' \
    NANOW_PHYS=$MODE ./sim -rndgun -runevt $N -o $OUT
"

# sidecar config manifest (effective values; empty knob => its in-code default, recorded explicitly)
cat > "$DIR/Results/$OUT.json" <<EOF
{
  "root": "$(basename "$OUT").root",
  "particle": "${PART:-proton}",
  "momentum_gev": ${MOM:-120},
  "mode": "$MODE",
  "hadronic": "${HAD:-off}",
  "nevents": $N,
  "wire_step_nm": "${WSTEP:-}",
  "cut_emin_ev": "${EMIN:-25}",
  "wire_cut_um": "${WCUT:-}",
  "timestamp": "$(date -Iseconds)"
}
EOF
echo "wrote: $DIR/Results/$OUT.root  (+ .json manifest)"
