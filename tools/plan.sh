#!/bin/bash
# Work out where every shop, statue and scooter goes and write the answer down in src/townplan.inc.
# Run it (from the repo) after changing the map, the hills or the list in src/town.cpp; the game notices a stale one and works it out itself, only slower.
set -e; cd "$(dirname "$0")/.."; make -s -f Makefile.linux; t=$(mktemp -d); printf '3 bakeplan\n4 quit\n' > $t/s.txt
SF_PLANFRESH=1 SF_BAKE=$t/plan.inc SF_SAVE=$t/x.sav SF_SCRIPT=$t/s.txt xvfb-run -a -s "-screen 0 960x544x24" ./san-ferro-desktop > /dev/null; test -s $t/plan.inc; cp $t/plan.inc src/townplan.inc; grep -c '^    {' src/townplan.inc
