#!/bin/bash
# Good device in several configurations, then every defect. Needs build/sim.
cd "$(dirname "$0")"; C32=$(printf 'a1b2c3d4%.0s' 1 2 3 4 5 6 7 8)
echo "== correct device, expected fail=0"
( PRIO=0 ./build/sim | tail -1 >r1 & PRIO=16 ./build/sim | tail -1 >r2 & PRIO=254 ./build/sim | tail -1 >r3 & PRIO=255 ./build/sim | tail -1 >r4 &
  CS=1 BOTH=1 ./build/sim | tail -1 >r5 & CAK=$C32 CKN=0102030405 ./build/sim | tail -1 >r6 & CAK=$C32 CKN=$C32 CS=1 ./build/sim | tail -1 >r7 & wait ); cat r[1-7]; rm r[1-7]
echo "== device with one defect each, expected fail>0"
( for b in $(seq 1 31); do (BUG=$b ./build/sim | tail -1) & done; wait ) | sort -t= -k2 -n
