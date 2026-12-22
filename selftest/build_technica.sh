#!/bin/bash
# usage: build_technica.sh <MKAdaemon source dir>   (tested with commit 23c987f)
set -e
S=$(realpath "$1"); D=$(cd "$(dirname "$0")"; pwd); B=$D/build_technica; rm -rf "$B"; mkdir -p "$B"
[ -f "$D/../capl/MKA_Keys.cin" ] || cp "$D/../capl/MKA_Keys.template.cin" "$D/../capl/MKA_Keys.cin"
python3 -I "$D/capl2cpp.py" "$D/../capl/MKA_Conformance.can" "$B/out.cpp"; cat "$D/sim_main.inc" >> "$B/out.cpp"
F="-I$D/technica_cfg -I$S/src -I$S/src/pae -I$S/src/l2 -I$S/src/utils -I$S/src/crypto -D_GNU_SOURCE -DMKA_ALLOW_OTHER_VERSIONS=1 -g -O1 -w"
cd "$B"
for f in pae/mka_kay pae/mka_kay_params pae/mka_cp pae/mka_logon pae/mka_secy utils/mka_logging crypto/aes-kdf crypto/aes-omac1 crypto/mka_crypto_openssl; do gcc $F -c $S/src/$f.c; done
gcc $F -Dclock_gettime=sim_clock -include time.h -c $S/src/mka_main.c; gcc $F -c "$D/dut_technica.c"; g++ -I"$D" -g -O1 -fpermissive -w -c out.cpp
g++ -g *.o -lcrypto -o sim
