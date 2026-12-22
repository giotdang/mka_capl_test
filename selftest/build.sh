#!/bin/bash
# usage: build.sh <wpa_supplicant source dir>
set -e
S=$(realpath "$1"); D=$(cd "$(dirname "$0")"; pwd); B=$D/build; rm -rf "$B"; mkdir -p "$B/pae"
[ -f "$D/../capl/MKA_Keys.cin" ] || cp "$D/../capl/MKA_Keys.template.cin" "$D/../capl/MKA_Keys.cin"
python3 -I "$D/capl2cpp.py" "$D/../capl/MKA_Conformance.can" "$B/out.cpp"; cat "$D/sim_main.inc" >> "$B/out.cpp"
cp "$S"/src/pae/*.[ch] "$B/pae/"; python3 -I "$D/mutants.py" "$B/pae"
F="-I$B -I$S/src -I$S/src/utils -I$S/src/crypto -DCONFIG_MACSEC -DIEEE8021X_EAPOL -DCONFIG_NO_RANDOM_POOL -g -O1 -w"
cd "$B"
for f in kay cp key secy_ops; do gcc $F -Dtime=vtime -include time.h -Dtime=vtime -c pae/ieee802_1x_$f.c & done
for f in utils/common utils/wpabuf utils/wpa_debug utils/os_unix crypto/aes-internal crypto/aes-internal-enc crypto/aes-internal-dec crypto/aes-omac1 crypto/aes-wrap crypto/aes-unwrap crypto/aes-encblock; do gcc $F -c $S/src/$f.c & done
gcc $F -c "$D/dut.c" & g++ -I"$D" -g -O1 -fpermissive -w -Wformat -c out.cpp & wait
g++ -g *.o -o sim
