#!/bin/bash
# alle.sh name farbe dreh hoch breite hoehe bildschirm
cd "$(dirname "$0")"; P=$PWD
r(){ if [ "$7" = - ]; then U="[[\"\",\"$P/roh/$1.png\"]]"; elif [ "$7" = aus ]; then U="[[\"$P/ui/aus.png\",\"$P/roh/$1.png\"]]"
else U="[[\"$P/ui/ar-$7.png\",\"$P/roh/$1.png\"],[\"$P/ui/de-$7.png\",\"$P/roh/$1-de.png\"],[\"$P/ui/en-$7.png\",\"$P/roh/$1-en.png\"]]"; fi
blender -b -P render.py -- "{\"farbe\":\"$2\",\"dreh\":$3,\"hoch\":$4,\"w\":$5,\"h\":$6,\"rand\":1.1,\"sm\":${SM:-300},\"uis\":$U}" 2>&1 | grep -iE 'error|Trace|Saved'; }
r "$@"
