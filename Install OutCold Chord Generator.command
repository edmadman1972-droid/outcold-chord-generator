#!/bin/bash
# Double-click this file to build and install OutCold Chord Generator.
bash "$(dirname "$0")/build.sh"
echo ""
read -n 1 -s -r -p "Press any key to close this window."
