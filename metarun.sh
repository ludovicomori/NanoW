#!/bin/bash
# Sweep NanoW runs over one or more "axes" into a tagged folder, for systematic comparisons.
#
#   usage: ./metarun.sh <tag> [nevents] [pai_nevents]
#
# Each axis is a space-separated list in an env var. An axis you DON'T set collapses to a single
# default value (so it is effectively skipped as a sweep). An axis you set is swept, and the script
# runs the full PRODUCT of all active axes. Every run writes Results/<tag>/<name>.{root,json}; the
# .json manifest records the exact config, so analysis (nw_analysis.py) reads config from there --
# the filename only has to be unique.
#
#   AXES (env, space-separated):
#     PARTICLES   beam species          default "proton"     e.g. PARTICLES="proton pi+ mu+"
#     MODES       EM physics            default all 4 modes  e.g. MODES="option4 pai"
#     MOMENTA     beam momentum (GeV)   default 120          e.g. MOMENTA="60 120 180"
#     HADRONIC    hadronic on/off       default "off"        e.g. HADRONIC="off on"
#     WIRE_CUTS   WireRegion cut (um)   default (global)     e.g. WIRE_CUTS="0.001 0.01"
#     EMINS       cut-table floor (eV)  default 25           e.g. EMINS="25 100"
#     WIRE_STEPS  wire max step (nm)    default (none)       e.g. WIRE_STEPS="5 50"
#   (NB: MODES defaults to all 4 -- the original purpose of this script. Set MODES=... to narrow it.)
#   A list value of `none` (or `def`) means "the in-code default" for that axis, so you can include
#   the default point in a scan -- e.g. WIRE_STEPS="0.01 0.1 1 none" adds the no-limit run.
#
#   nevents      events per run for standard/option4   (default 2000)
#   pai_nevents  events per run for pai/pai_photon      (default = nevents; they're slower)
#
#   examples:
#     PARTICLES="proton pi+ mu+" ./metarun.sh beam 20000 5000        # 3 particles x 4 modes = 12 runs
#     PARTICLES="pi+" HADRONIC=on MODES="pai" ./metarun.sh pi_had 5000
#     MODES="pai" WIRE_CUTS="0.001 0.005 0.01" ./metarun.sh cutscan 5000   # 1 x 3 = 3 runs
#     DRYRUN=1 PARTICLES="proton mu+" ./metarun.sh test            # print the plan, run nothing
set -e
DIR="$(cd "$(dirname "$0")" && pwd)"

TAG="${1:?usage: ./metarun.sh <tag> [nevents] [pai_nevents]   (axes via env: PARTICLES MODES MOMENTA HADRONIC WIRE_CUTS EMINS WIRE_STEPS)}"
N="${2:-2000}"
NPAI="${3:-$N}"

# axis lists -> arrays; unset => single default. '_' is a sentinel meaning "leave that knob at its
# in-code default" (run.sh treats an empty env var as the default).
# Each axis can be given via its short name (PARTICLES, WIRE_STEPS, ...) OR via the matching
# per-run env knob (NANOW_PARTICLE, NANOW_WIRE_STEP_NM, ...) -- the latter so a single space-
# separated NANOW_* value just works as a sweep. Short name wins if both are set.
read -r -a A_PART <<< "${PARTICLES:-${NANOW_PARTICLE:-proton}}"
read -r -a A_MODE <<< "${MODES:-${NANOW_PHYS:-standard option4 pai pai_photon}}"
read -r -a A_MOM  <<< "${MOMENTA:-${NANOW_MOMENTUM_GEV:-_}}"
read -r -a A_HAD  <<< "${HADRONIC:-${NANOW_HADRONIC:-off}}"
read -r -a A_WCUT <<< "${WIRE_CUTS:-${NANOW_WIRE_CUT_UM:-_}}"
read -r -a A_EMIN <<< "${EMINS:-${NANOW_CUT_EMIN_EV:-_}}"
read -r -a A_STEP <<< "${WIRE_STEPS:-${NANOW_WIRE_STEP_NM:-_}}"

# an axis with >1 value is "swept" -> include it in the run name (keeps names unique & readable)
swept() { [ "$1" -gt 1 ] && echo 1 || echo 0; }
S_MOM=$(swept ${#A_MOM[@]});   S_HAD=$(swept ${#A_HAD[@]})
S_WCUT=$(swept ${#A_WCUT[@]}); S_EMIN=$(swept ${#A_EMIN[@]}); S_STEP=$(swept ${#A_STEP[@]})

ptoken() { echo "$1" | sed 's/+/plus/g; s/-/minus/g'; }   # pi+ -> piplus, mu- -> muminus, e- -> eminus

# A list value of _, none, def, or default (any case) means "use the in-code default" for that
# axis -> pass an empty env var. So e.g. WIRE_STEPS="0.01 0.1 1 none" includes the no-limit point.
defenv() { case "${1,,}" in _|none|def|default) echo "" ;; *) echo "$1" ;; esac; }

OUT="$DIR/Results/$TAG"; mkdir -p "$OUT"
total=$(( ${#A_PART[@]} * ${#A_MODE[@]} * ${#A_MOM[@]} * ${#A_HAD[@]} * ${#A_WCUT[@]} * ${#A_EMIN[@]} * ${#A_STEP[@]} ))
echo "### meta-run tag='$TAG'  ->  $total run(s) into Results/$TAG/"
echo "### axes: PARTICLES=(${A_PART[*]}) MODES=(${A_MODE[*]}) MOMENTA=(${A_MOM[*]}) HADRONIC=(${A_HAD[*]}) WIRE_CUTS=(${A_WCUT[*]}) EMINS=(${A_EMIN[*]}) WIRE_STEPS=(${A_STEP[*]})"
[ -n "$DRYRUN" ] && echo "### DRYRUN: printing the plan only, launching nothing."

i=0
for part in "${A_PART[@]}"; do
 for mode in "${A_MODE[@]}"; do
  for mom in "${A_MOM[@]}"; do
   for had in "${A_HAD[@]}"; do
    for wcut in "${A_WCUT[@]}"; do
     for emin in "${A_EMIN[@]}"; do
      for step in "${A_STEP[@]}"; do
        i=$((i + 1))
        # unique, readable name: always particle+mode, plus a token for each swept knob axis
        name="$(ptoken "$part")_${mode}"
        [ "$S_MOM"  = 1 ] && name="${name}_${mom}GeV"
        [ "$S_HAD"  = 1 ] && name="${name}_had${had}"
        [ "$S_WCUT" = 1 ] && name="${name}_wcut${wcut}"
        [ "$S_EMIN" = 1 ] && name="${name}_emin${emin}"
        [ "$S_STEP" = 1 ] && name="${name}_step${step}"

        case "$mode" in pai|pai_photon) ev=$NPAI ;; *) ev=$N ;; esac   # pai modes are slower

        # _/none/def -> empty env (run.sh uses the in-code default; for wire_step that's no limit)
        env_mom="$(defenv "$mom")";   env_wcut="$(defenv "$wcut")"
        env_emin="$(defenv "$emin")"; env_step="$(defenv "$step")"
        # guard: a literal 0 step is a 0 nm max-step -> tracking stalls; almost surely a mistake
        case "$env_step" in 0|0.0|0.00|.0) echo "### WARNING: wire_step=$step gives a 0 nm max step (stalls tracking) -- use 'none' for no limit" ;; esac

        echo "### [$i/$total] $name   (particle=$part mode=$mode mom=${env_mom:-120} had=$had wcut=${env_wcut:-def} emin=${env_emin:-def} step=${env_step:-def}, $ev evt)"
        if [ -n "$DRYRUN" ]; then continue; fi
        NANOW_PARTICLE="$part" NANOW_MOMENTUM_GEV="$env_mom" NANOW_HADRONIC="$had" \
        NANOW_WIRE_CUT_UM="$env_wcut" NANOW_CUT_EMIN_EV="$env_emin" NANOW_WIRE_STEP_NM="$env_step" \
          "$DIR/run.sh" "$mode" "$ev" "$TAG/$name"
      done
     done
    done
   done
  done
 done
done

echo "### done. Results/$TAG/:"
[ -z "$DRYRUN" ] && ls -la "$OUT"/*.root 2>/dev/null
