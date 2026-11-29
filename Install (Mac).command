#!/bin/bash
SRC="$(cd "$(dirname "$0")" && pwd)/GorillaLocomotion"
PROJ="$1"
if [ -z "$PROJ" ]; then
  PROJ=$(osascript -e 'POSIX path of (choose file with prompt "Gorilla Locomotion by Polar (@lmaopolar) - pick your .uproject" of type {"uproject"})' 2>/dev/null)
fi
if [ -z "$PROJ" ] || [ "${PROJ##*.}" != "uproject" ]; then
  echo "No .uproject chosen."
  exit 1
fi
DEST="$(dirname "$PROJ")/Plugins/GorillaLocomotion"
rm -rf "$DEST"
mkdir -p "$(dirname "$DEST")"
cp -R "$SRC" "$DEST"
echo "Installed Gorilla Locomotion by Polar (@lmaopolar) into: $DEST"
echo "Open your project. If Unreal asks to rebuild GorillaLocomotion, click Yes."
