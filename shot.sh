#!/usr/bin/env bash
# Renders one scene to a PNG for visual verification.
# Usage: ./shot.sh STATE SECONDS out.png [TAG]      (uses $BUILD_DIR or build/)
# Example: ./shot.sh CAMPUS 2 build/shots/campus.png
cd "$(dirname "$0")"
OUT="${BUILD_DIR:-build}"
png="$3"
bmp="${png%.png}.bmp"
mkdir -p "$(dirname "$png")"
"$OUT/SIU_Chess_Arena.exe" --shot "$1" "$2" "$bmp" "$4"
win_bmp=$(cygpath -w "$PWD/$bmp")
win_png=$(cygpath -w "$PWD/$png")
powershell -NoProfile -Command "Add-Type -AssemblyName System.Drawing; \$i=[System.Drawing.Image]::FromFile('$win_bmp'); \$i.Save('$win_png',[System.Drawing.Imaging.ImageFormat]::Png); \$i.Dispose()" && rm -f "$bmp"
echo "$png"
