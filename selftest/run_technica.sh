#!/bin/bash
# MKAdaemon in several configurations. Needs build_technica/sim. TC 3_12 fails: MKAdaemon only accepts EAPOL version 3.
cd "$(dirname "$0")"; C32=$(printf 'a1b2c3d4%.0s' 1 2 3 4 5 6 7 8); export MKAVER=3 XPN=1
for c in PRIO=16 PRIO=0 PRIO=254 PRIO=255 DP=1 "RAMP=1 ANN=1" "CS=1 BOTH=1" "CS=2 BOTH=1" "CS=3 BOTH=1" "CAK=$C32 CKN=0102030405" "SEED=7 PRIO=16"; do echo "$c: $(env $c ./build_technica/sim | tail -1)"; done
