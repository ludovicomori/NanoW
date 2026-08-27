#!/bin/bash
# Build the NanoW 'sim' executable inside the container.
#   usage: ./build.sh [clean]
set -e
DIR="$(cd "$(dirname "$0")" && pwd)"
SIF="${NANOW_SIF:-/home/users/lumori/g4cmp-project/SMSPDs/RISQTutorial.sif}"

CLEAN=""
[ "$1" = "clean" ] && CLEAN="rm -f *.o src_G4/*.o sim;"

apptainer exec --cleanenv "$SIF" bash -c "
  source '$DIR/_in_container.sh'
  cd '$DIR'
  $CLEAN
  make -f Makefilev2
"
echo "built: $DIR/sim"
