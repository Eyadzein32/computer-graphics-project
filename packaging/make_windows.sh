#!/bin/bash
# Makes dist/Tower-Defense-Windows-Setup.exe and dist/Tower-Defense-Windows.zip (on Linux, with mingw-w64 and nsis)
set -e
cd "$(dirname "$0")/.."
source packaging/copy_assets.sh
cmake -G Ninja -S packaging -B build/windows -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_TOOLCHAIN_FILE="$PWD/packaging/windows-toolchain.cmake"
cmake --build build/windows

GAME="dist/Tower Defense"
rm -rf "$GAME"; mkdir -p "$GAME"
cp build/windows/TowerDefense.exe "packaging/HOW TO PLAY.txt" "$GAME/"
sed -i 's/\r*$/\r/' "$GAME/HOW TO PLAY.txt"
copy_assets "$GAME"

rm -f dist/Tower-Defense-Windows*
(cd dist && zip -qr Tower-Defense-Windows.zip "Tower Defense")
makensis -V2 packaging/installer.nsi
