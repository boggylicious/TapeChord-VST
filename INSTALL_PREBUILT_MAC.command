#!/bin/bash
set -e

cd "$(dirname "$0")"

echo "============================================================"
echo "   TAPECHORD v5.0 ULTRA STUDIO (Lo-Fi & Bossa) — macOS"
echo "============================================================"
echo ""

# 1. Curata atributul de carantina Apple de pe fisierele descarcate
xattr -cr . 2>/dev/null || true

# 2. Instaleaza Libraria Ultra Studio Lossless FLAC (48kHz) + Plugin-uri in folderul USER
USER_VST3="$HOME/Library/Audio/Plug-Ins/VST3"
USER_AU="$HOME/Library/Audio/Plug-Ins/Components"
USER_LIB="$HOME/Library/Application Support/Antigravity Audio/TapeChord"
APP_DIR="$HOME/Applications"
mkdir -p "$USER_VST3" "$USER_AU" "$USER_LIB" "$USER_LIB/UserLibrary/Drums" "$USER_LIB/UserLibrary/Keys" "$APP_DIR"

if [ -d "Library" ]; then
    rm -rf "$USER_LIB/Library"
    cp -cR "Library" "$USER_LIB/" 2>/dev/null || cp -R "Library" "$USER_LIB/"
    echo "✅ User Ultra Studio Library: $USER_LIB/Library"
fi

install_user_bundle() {
    local src="$1"
    local dst_dir="$2"
    local label="$3"
    if [ -d "$src" ]; then
        rm -rf "$dst_dir/$src"
        cp -R "$src" "$dst_dir/"
        xattr -cr "$dst_dir/$src" 2>/dev/null || true
        codesign --force --deep --sign - "$dst_dir/$src" 2>/dev/null || true
        echo "✅ $label: $dst_dir/$src"
    fi
}

install_user_bundle "TapeChord.vst3"         "$USER_VST3" "User VST3 (Instrument)"
install_user_bundle "TapeChord.component"    "$USER_AU"   "User AU   (Instrument)"
install_user_bundle "TapeChord FX.vst3"      "$USER_VST3" "User VST3 (Multi-FX)  "
install_user_bundle "TapeChord FX.component" "$USER_AU"   "User AU   (Multi-FX)  "
install_user_bundle "TapeChord.app"          "$APP_DIR"   "Standalone App        "

# 3. Instaleaza SI in folderul SYSTEM (/Library/...) pe care Ableton Live il scaneaza MEREU!
echo ""
echo "🔐 Introdu parola de Mac ca sa instalam si in /Library/Audio/Plug-Ins/ (garantat vizibil in Ableton)"
echo "   (nu apar stelute cand tastezi; apasa Ctrl+C doar daca vrei sa sari peste):"
if sudo -v; then
    SYS_VST3="/Library/Audio/Plug-Ins/VST3"
    SYS_AU="/Library/Audio/Plug-Ins/Components"
    SYS_LIB="/Library/Application Support/Antigravity Audio/TapeChord"
    sudo mkdir -p "$SYS_VST3" "$SYS_AU" "$SYS_LIB"

    if [ -d "Library" ]; then
        sudo rm -rf "$SYS_LIB/Library"
        sudo cp -cR "Library" "$SYS_LIB/" 2>/dev/null || sudo cp -R "Library" "$SYS_LIB/"
        echo "✅ System Ultra Studio Library: $SYS_LIB/Library"
    fi

    install_sys_bundle() {
        local src="$1"
        local dst_dir="$2"
        local label="$3"
        if [ -d "$src" ]; then
            sudo rm -rf "$dst_dir/$src"
            sudo cp -R "$src" "$dst_dir/"
            sudo xattr -cr "$dst_dir/$src" 2>/dev/null || true
            sudo codesign --force --deep --sign - "$dst_dir/$src" 2>/dev/null || true
            echo "✅ $label: $dst_dir/$src"
        fi
    }

    install_sys_bundle "TapeChord.vst3"         "$SYS_VST3" "System VST3 (Instrument)"
    install_sys_bundle "TapeChord.component"    "$SYS_AU"   "System AU   (Instrument)"
    install_sys_bundle "TapeChord FX.vst3"      "$SYS_VST3" "System VST3 (Multi-FX)  "
    install_sys_bundle "TapeChord FX.component" "$SYS_AU"   "System AU   (Multi-FX)  "
fi

# 4. Refresh rapid cache AudioUnit (fara blocaj auval -a!)
killall -9 AudioComponentRegistrar 2>/dev/null || true

echo ""
echo "============================================================"
echo "   🎉 INSTALARE COMPLETA IN 2 SECUNDE!"
echo "============================================================"
echo ""
echo "👉 IN ABLETON LIVE / STUDIO ONE:"
echo "   1. Deschide Ableton Live -> Settings -> Plug-Ins"
echo "   2. Tine apasata tasta OPTION (⌥) + click [Rescan] (Force Rescan)"
echo "   3. Cauta sub 'Antigravity Audio':"
echo "      • TapeChord     (Instrument: MIDI + 24-bit WAV Drag & Drop)"
echo "      • TapeChord FX  (Audio Effect: 10 Tape FX + Plate Reverb + Ambience)"
echo ""
read -p "Apasa Enter ca sa inchizi..."
