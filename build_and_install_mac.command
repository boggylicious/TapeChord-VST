#!/bin/bash
set -e

cd "$(dirname "$0")"

echo "============================================================"
echo "   TAPECHORD — Installer automat pentru macOS"
echo "   VST3 + AudioUnit (AU) + Standalone (Ableton & Studio One)"
echo "============================================================"
echo ""

# Adauga Homebrew in PATH daca exista (Apple Silicon & Intel)
export PATH="/opt/homebrew/bin:/usr/local/bin:/Applications/CMake.app/Contents/bin:$PATH"

# 1. Verifica Xcode Command Line Tools
if ! xcode-select -p >/dev/null 2>&1; then
    echo "⚠️  Lipsesc Xcode Command Line Tools (necesare pentru compilarea pe Mac)."
    echo "   Deschid fereastra oficiala Apple de instalare..."
    xcode-select --install || true
    echo ""
    echo "👉 Apasa 'Install' in fereastra Apple, asteapta sa se termine,"
    echo "   apoi da din nou dublu-click pe build_and_install_mac.command."
    read -p "Apasa Enter ca sa inchizi..."
    exit 1
fi

# 2. Verifica CMake
if ! command -v cmake >/dev/null 2>&1; then
    echo "⚠️  Lipseste CMake."
    if command -v brew >/dev/null 2>&1; then
        echo "📦 Instalez automat CMake prin Homebrew..."
        brew install cmake
    else
        echo "👉 Instaleaza CMake (gratuit) de la https://cmake.org/download/ (macOS .dmg)"
        echo "   sau ruleaza in Terminal: brew install cmake"
        echo "   Apoi da din nou dublu-click pe acest fisier."
        read -p "Apasa Enter ca sa inchizi..."
        exit 1
    fi
fi

# 3. Verifica Git (folosit de CMake FetchContent pentru JUCE 8.0.9)
if ! command -v git >/dev/null 2>&1; then
    echo "⚠️  Lipseste git. Asigura-te ca Xcode Command Line Tools sunt instalate."
    read -p "Apasa Enter ca sa inchizi..."
    exit 1
fi

echo "✅ Uneltele sunt pregatite: $(cmake --version | head -n 1)"
echo ""
echo "⏳ Pasul 1/3: Configurez proiectul cu JUCE 8.0.9 (prima rulare descarca JUCE ~20 sec)..."
cmake -B build-mac -S . -DCMAKE_BUILD_TYPE=Release

echo ""
echo "⏳ Pasul 2/3: Compilez TapeChord (VST3 + AU + Standalone, Universal Binary arm64 + x86_64)..."
CORES=$(sysctl -n hw.ncpu 2>/dev/null || echo 4)
cmake --build build-mac --config Release --target TapeChord_VST3 TapeChord_AU TapeChord_Standalone -j"$CORES"

echo ""
echo "⏳ Pasul 3/3: Instalez plugin-urile in folderele macOS si aplic semnatura locala (ad-hoc)..."
VST3_DIR="$HOME/Library/Audio/Plug-Ins/VST3"
AU_DIR="$HOME/Library/Audio/Plug-Ins/Components"
APP_DIR="$HOME/Applications"
mkdir -p "$VST3_DIR" "$AU_DIR" "$APP_DIR"

ARTEFACTS="build-mac/TapeChord_artefacts/Release"

if [ -d "$ARTEFACTS/VST3/TapeChord.vst3" ]; then
    rm -rf "$VST3_DIR/TapeChord.vst3"
    cp -R "$ARTEFACTS/VST3/TapeChord.vst3" "$VST3_DIR/"
    xattr -cr "$VST3_DIR/TapeChord.vst3" 2>/dev/null || true
    codesign --force --deep --sign - "$VST3_DIR/TapeChord.vst3" 2>/dev/null || true
    echo "   ✅ Instalat VST3: $VST3_DIR/TapeChord.vst3"
fi

if [ -d "$ARTEFACTS/AU/TapeChord.component" ]; then
    rm -rf "$AU_DIR/TapeChord.component"
    cp -R "$ARTEFACTS/AU/TapeChord.component" "$AU_DIR/"
    xattr -cr "$AU_DIR/TapeChord.component" 2>/dev/null || true
    codesign --force --deep --sign - "$AU_DIR/TapeChord.component" 2>/dev/null || true
    echo "   ✅ Instalat AU:   $AU_DIR/TapeChord.component"
fi

if [ -d "$ARTEFACTS/Standalone/TapeChord.app" ]; then
    rm -rf "$APP_DIR/TapeChord.app"
    cp -R "$ARTEFACTS/Standalone/TapeChord.app" "$APP_DIR/"
    xattr -cr "$APP_DIR/TapeChord.app" 2>/dev/null || true
    codesign --force --deep --sign - "$APP_DIR/TapeChord.app" 2>/dev/null || true
    echo "   ✅ Instalat App:  $APP_DIR/TapeChord.app"
fi

# Refresh cache AudioUnit pe macOS (pentru ca AU sa apara imediat in DAW)
killall -9 AudioComponentRegistrar 2>/dev/null || true

echo ""
echo "============================================================"
echo "   🎉 GATA! TapeChord este instalat pe Mac-ul tau!"
echo "============================================================"
echo ""
echo "👉 In Ableton Live:"
echo "   Settings -> Plug-Ins -> Rescan (daca nu apare imediat)"
echo "   Il gasesti la: Plug-Ins -> VST3 (sau AU) -> Antigravity Audio -> TapeChord"
echo ""
echo "👉 In Studio One:"
echo "   Il gasesti direct la Instruments -> Antigravity Audio -> TapeChord"
echo ""
echo "💡 Sfat Ableton Live: foloseste versiunea VST3 daca vrei si LIVE MIDI OUT"
echo "   catre alte instrumente. Drag & Drop MIDI merge si pe VST3 si pe AU!"
echo ""
read -p "Apasa Enter ca sa inchizi aceasta fereastra..."
