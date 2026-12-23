#!/bin/bash
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="${JOS_BUILD_ROOT:-$HOME/JoS-iPlug2-build}"
if [[ $(uname) != Darwin ]]; then echo 'macOS krävs'; exit 1; fi
xcodebuild -version
mkdir -p "$ROOT"
cd "$ROOT"
if [[ ! -d iPlug2 ]]; then git clone --recursive https://github.com/iPlug2/iPlug2.git; fi
cd iPlug2
if [[ ! -d Examples/JoSDistorsion ]]; then
 cd Examples
 python3 ../duplicate.py IPlugEffect JoSDistorsion JoSAudio
 cd ..
fi
P="$PWD/Examples/JoSDistorsion"
cp "$HERE/JoSDistorsion.h" "$HERE/JoSDistorsion.cpp" "$P/"
python3 - "$P/config.h" <<'PY'
import sys,re,pathlib
p=pathlib.Path(sys.argv[1]);s=p.read_text()
for k,v in {'PLUG_NAME':'"JoS Distorsion"','PLUG_MFR':'"JoS Audio"','PLUG_UNIQUE_ID':"'JsD4'",'PLUG_MFR_ID':"'JoSA'",'PLUG_CHANNEL_IO':'"1-1 2-2"','PLUG_WIDTH':'780','PLUG_HEIGHT':'490','PLUG_TYPE':'0'}.items():
 s=re.sub(r'(?m)^#define '+k+r'\s+[^\n]+', '#define '+k+' '+v,s)
p.write_text(s)
PY
if [[ -f Dependencies/IGraphics/download-igraphics-libs.sh ]]; then (cd Dependencies/IGraphics && bash download-igraphics-libs.sh); fi
cd "$P"
PROJECT=$(find . -name '*.xcodeproj' -print -quit)
if [[ -z "$PROJECT" ]]; then echo 'Xcodeprojekt saknas'; exit 1; fi
xcodebuild -list -project "$PROJECT"
SCHEME=$(xcodebuild -list -json -project "$PROJECT" | python3 -c 'import json,sys; p=json.load(sys.stdin)["project"]; print(next(s for s in p.get("schemes",[]) if s.lower().endswith("-au") or s.lower()=="au"))')
xcodebuild -project "$PROJECT" -scheme "$SCHEME" -configuration Release -derivedDataPath "$ROOT/DerivedData" ARCHS='arm64 x86_64' ONLY_ACTIVE_ARCH=NO CODE_SIGN_IDENTITY=- build
COMP=$(find "$ROOT/DerivedData/Build/Products" -name '*.component' -print -quit)
if [[ -z "$COMP" ]]; then echo 'Ingen AU hittades'; exit 1; fi
DEST="$HOME/Library/Audio/Plug-Ins/Components"
mkdir -p "$DEST"
ditto "$COMP" "$DEST/$(basename "$COMP")"
codesign --force --deep --sign - "$DEST/$(basename "$COMP")"
mkdir -p "$HERE/dist"
ditto -c -k --keepParent "$DEST/$(basename "$COMP")" "$HERE/dist/JoS-Distorsion-AU.zip"
if [[ "${CI:-}" == true ]]; then
  killall -9 AudioComponentRegistrar 2>/dev/null || true
fi
auval -v aufx JsD4 JoSA
