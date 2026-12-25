#!/bin/sh
# Builds the host node (node.cpp) for tools/mesh_sim/check.py: tools/mesh_sim/build.sh PROGRAM
# Needs the libraries of the m9 environment (.pio/libdeps/m9: pio pkg install -e m9). SANITIZE=undefined or address,undefined: with sanitizers (shift: the reference ed25519 shifts negative numbers).
set -e
ROOT=$(cd "$(dirname "$0")/../.." && pwd);cd "$ROOT"
OUT=${1:?program to write};LIB=.pio/libdeps/m9;B=$(mktemp -d);trap 'rm -rf "$B"' EXIT
FLAGS="-O1 -g -w";[ -n "$SANITIZE" ]&&FLAGS="$FLAGS -fsanitize=${SANITIZE} -fno-sanitize=alignment,shift -fno-sanitize-recover=all"
DEF="-DMAX_CONTACTS=48 -DMAX_GROUP_CHANNELS=8 -DARDUINO=10819 -DMM_UI_PREVIEW=1 -DMM_HELTEC_V4=1 -DMM_COMPACT=1 -DARDUINOJSON_ENABLE_PROGMEM=0 -DARDUINOJSON_ENABLE_ARDUINO_STREAM=0 -DARDUINOJSON_ENABLE_ARDUINO_PRINT=0 -DARDUINOJSON_ENABLE_STD_STRING=0 -DARDUINOJSON_ENABLE_STD_STREAM=0"
INC="-Itools/mesh_sim/shim -Itools/ui_preview/shim -Iinclude -Ilib/MeshProtocol -Ilib/MeshCore/src -Ilib/MeshCore/src/ed25519 -Ilib/CayenneLPP/src -I$LIB/ArduinoJson/src -I$LIB/U8g2_for_Adafruit_GFX/src -I$LIB/Crypto"
SRC="tools/mesh_sim/node.cpp src/MeshRadio.cpp src/Channels.cpp src/ChannelPolicy.cpp src/Regions.cpp src/Notifications.cpp src/History.cpp src/HistoryStorage.cpp src/HistoryReply.cpp
 lib/MeshCore/src/Dispatcher.cpp lib/MeshCore/src/Mesh.cpp lib/MeshCore/src/Packet.cpp lib/MeshCore/src/Utils.cpp lib/MeshCore/src/Identity.cpp
 lib/MeshCore/src/helpers/BaseChatMesh.cpp lib/MeshCore/src/helpers/AdvertDataHelpers.cpp lib/MeshCore/src/helpers/StaticPoolPacketManager.cpp lib/MeshCore/src/helpers/TransportKeyStore.cpp lib/MeshCore/src/helpers/TxtDataHelpers.cpp
 $LIB/Crypto/SHA256.cpp $LIB/Crypto/Hash.cpp $LIB/Crypto/Crypto.cpp $LIB/Crypto/AES128.cpp $LIB/Crypto/AESCommon.cpp $LIB/Crypto/BlockCipher.cpp $LIB/Crypto/Ed25519.cpp $LIB/Crypto/Curve25519.cpp $LIB/Crypto/BigNumberUtil.cpp $LIB/Crypto/SHA512.cpp"
# One compiler per file, a few at a time.
{ for f in $SRC;do echo "$f";done;ls lib/MeshCore/src/ed25519/*.c; }|xargs -P "${JOBS:-4}" -I{} sh -c '
 o="$1/o$(echo "$2"|tr / _).o"
 case "$2" in *.c)exec ${CC:-cc} $3 -c "$2" -o "$o";;esac
 exec ${CXX:-c++} -std=gnu++17 $3 $4 $5 "-I$6/Adafruit GFX Library" -include tools/mesh_sim/shim/sim.h -c "$2" -o "$o"' sh "$B" {} "$FLAGS" "$DEF" "$INC" "$LIB"
rm -f "$OUT";${CXX:-c++} $FLAGS "$B"/*.o -o "$OUT"
