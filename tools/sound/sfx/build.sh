#!/bin/sh
# rebuild every one-shot
cd "$(dirname "$0")" && rm -f ../out/manifest.json && for f in guns bodies crashes cars goods ui stings; do python3 $f.py || exit 1; done
