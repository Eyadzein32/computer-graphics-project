#!/bin/bash
# Makes dist/Tower-Defense-Mac.dmg (on a Mac with the Xcode command line tools, cmake and ninja)
set -e
cd "$(dirname "$0")/.."
source packaging/copy_assets.sh
cmake -G Ninja -S packaging -B build/mac -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0
cmake --build build/mac

APP="build/mac/Tower Defense.app"
copy_assets "$APP/Contents/Resources"
codesign --force --deep --sign - "$APP"     # free "ad-hoc" signature, Apple silicon needs at least this

rm -rf build/dmg; mkdir -p build/dmg dist
cp -R "$APP" "packaging/HOW TO PLAY.txt" build/dmg/
ln -s /Applications build/dmg/Applications
hdiutil create -volname "Tower Defense" -srcfolder build/dmg -ov -format UDZO dist/Tower-Defense-Mac.dmg
