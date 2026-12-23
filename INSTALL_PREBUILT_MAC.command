#!/bin/bash
set -e

cd "$(dirname "$0")"

echo "============================================================"
echo "   TAPECHORD — Installer macOS (Ableton Live & Studio One)"
echo "============================================================"
echo ""

# 1. Curata atributul de carantina Apple de pe fisierele descarcate
xattr -cr . 2>/dev/null || true

# 2. Instaleaza in folderul USER (fara parola)
USER_VST3="$HOME/Library/Audio/Plug-Ins/VST3"
USER_AU="$HOME/Library/Audio/Plug-Ins/Components"
APP_DIR="$HOME/Applications"
mkdir -p "$USER_VST3" "$USER_AU" "$APP_DIR"

if [ -d "TapeChord.vst3" ]; then
    rm -rf "$USER_VST3/TapeChord.vst3"
    cp -R "TapeChord.vst3" "$USER_VST3/"
    xattr -cr "$USER_VST3/TapeChord.vst3" 2>/dev/null || true
    codesign --force --deep --sign - "$USER_VST3/TapeChord.vst3" 2>/dev/null || true
    echo "✅ User VST3: $USER_VST3/TapeChord.vst3"
fi

if [ -d "TapeChord.component" ]; then
    rm -rf "$USER_AU/TapeChord.component"
    cp -R "TapeChord.component" "$USER_AU/"
    xattr -cr "$USER_AU/TapeChord.component" 2>/dev/null || true
    codesign --force --deep --sign - "$USER_AU/TapeChord.component" 2>/dev/null || true
    echo "✅ User AU:   $USER_AU/TapeChord.component"
fi

if [ -d "TapeChord.app" ]; then
    rm -rf "$APP_DIR/TapeChord.app"
    cp -R "TapeChord.app" "$APP_DIR/"
    xattr -cr "$APP_DIR/TapeChord.app" 2>/dev/null || true
    codesign --force --deep --sign - "$APP_DIR/TapeChord.app" 2>/dev/null || true
    echo "✅ App:       $APP_DIR/TapeChord.app"
fi

# 3. Instaleaza SI in folderul SYSTEM (/Library/Audio/Plug-Ins/) pe care Ableton il scaneaza MEREU!
echo ""
echo "🔐 Pentru ca Ableton Live scaneaza garantat folderul de sistem (/Library/Audio/Plug-Ins/),"
echo "   introdu parola de Mac (nu apar stelute cand tastezi) sau apasa Ctrl+C sa sari peste:"
if sudo -v; then
    sudo mkdir -p "/Library/Audio/Plug-Ins/VST3" "/Library/Audio/Plug-Ins/Components"
    if [ -d "TapeChord.vst3" ]; then
        sudo rm -rf "/Library/Audio/Plug-Ins/VST3/TapeChord.vst3"
        sudo cp -R "TapeChord.vst3" "/Library/Audio/Plug-Ins/VST3/"
        sudo xattr -cr "/Library/Audio/Plug-Ins/VST3/TapeChord.vst3" 2>/dev/null || true
        sudo codesign --force --deep --sign - "/Library/Audio/Plug-Ins/VST3/TapeChord.vst3" 2>/dev/null || true
        echo "✅ System VST3: /Library/Audio/Plug-Ins/VST3/TapeChord.vst3"
    fi
    if [ -d "TapeChord.component" ]; then
        sudo rm -rf "/Library/Audio/Plug-Ins/Components/TapeChord.component"
        sudo cp -R "TapeChord.component" "/Library/Audio/Plug-Ins/Components/"
        sudo xattr -cr "/Library/Audio/Plug-Ins/Components/TapeChord.component" 2>/dev/null || true
        sudo codesign --force --deep --sign - "/Library/Audio/Plug-Ins/Components/TapeChord.component" 2>/dev/null || true
        echo "✅ System AU:   /Library/Audio/Plug-Ins/Components/TapeChord.component"
    fi
fi

# 4. Refresh cache AudioUnit macOS si verificare oficiala auval
killall -9 AudioComponentRegistrar 2>/dev/null || true
sleep 1
echo ""
echo "🔎 Verific inregistrarea AudioUnit pe macOS (auval):"
auval -a 2>/dev/null | grep -i "TapeChord" || echo "   (Nota: AU cache se actualizeaza dupa redeschiderea Ableton)"

echo ""
echo "============================================================"
echo "   🎉 INSTALARE COMPLETA!"
echo "============================================================"
echo ""
echo "👉 IMPORTANT IN ABLETON LIVE:"
echo "   1. Deschide Ableton Live -> Settings -> Plug-Ins"
echo "   2. Asigura-te ca 'Use VST3 Plug-In System Folders' = ON si 'Use Audio Units' = ON"
echo "   3. Tine apasata tasta OPTION (⌥) si da click pe [Rescan] (Force Deep Rescan!)"
echo "   4. Cauta 'TapeChord' in Browser -> Plug-Ins -> VST3 (sau AU) -> Antigravity Audio"
echo ""
read -p "Apasa Enter ca sa inchizi..."
