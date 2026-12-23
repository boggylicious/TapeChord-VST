#!/bin/bash
set -e

cd "$(dirname "$0")"

echo "============================================================"
echo "   TAPECHORD — Instalare rapida pe macOS (Pre-Compiled)"
echo "   VST3 + AudioUnit (AU) + Standalone (Ableton & Studio One)"
echo "============================================================"
echo ""

VST3_DIR="$HOME/Library/Audio/Plug-Ins/VST3"
AU_DIR="$HOME/Library/Audio/Plug-Ins/Components"
APP_DIR="$HOME/Applications"
mkdir -p "$VST3_DIR" "$AU_DIR" "$APP_DIR"

if [ -d "TapeChord.vst3" ]; then
    rm -rf "$VST3_DIR/TapeChord.vst3"
    cp -R "TapeChord.vst3" "$VST3_DIR/"
    xattr -cr "$VST3_DIR/TapeChord.vst3" 2>/dev/null || true
    codesign --force --deep --sign - "$VST3_DIR/TapeChord.vst3" 2>/dev/null || true
    echo "✅ Instalat VST3: $VST3_DIR/TapeChord.vst3"
fi

if [ -d "TapeChord.component" ]; then
    rm -rf "$AU_DIR/TapeChord.component"
    cp -R "TapeChord.component" "$AU_DIR/"
    xattr -cr "$AU_DIR/TapeChord.component" 2>/dev/null || true
    codesign --force --deep --sign - "$AU_DIR/TapeChord.component" 2>/dev/null || true
    echo "✅ Instalat AU:   $AU_DIR/TapeChord.component"
fi

if [ -d "TapeChord.app" ]; then
    rm -rf "$APP_DIR/TapeChord.app"
    cp -R "TapeChord.app" "$APP_DIR/"
    xattr -cr "$APP_DIR/TapeChord.app" 2>/dev/null || true
    codesign --force --deep --sign - "$APP_DIR/TapeChord.app" 2>/dev/null || true
    echo "✅ Instalat App:  $APP_DIR/TapeChord.app"
fi

# Refresh macOS AudioUnit cache
killall -9 AudioComponentRegistrar 2>/dev/null || true

echo ""
echo "============================================================"
echo "   🎉 GATA! TapeChord a fost instalat pe Mac-ul tau!"
echo "============================================================"
echo ""
echo "👉 In Ableton Live:"
echo "   Settings -> Plug-Ins -> Rescan (daca era deja deschis)"
echo "   Il gasesti la: Plug-Ins -> VST3 (sau AU) -> Antigravity Audio -> TapeChord"
echo ""
echo "👉 In Studio One:"
echo "   Il gasesti la: Instruments -> Antigravity Audio -> TapeChord"
echo ""
read -p "Apasa Enter ca sa inchizi aceasta fereastra..."
