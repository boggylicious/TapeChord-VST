@echo off
setlocal EnableExtensions EnableDelayedExpansion
title TapeChord v5.0 Ultra Studio (Lo-Fi & Bossa) — Windows Installer

echo.
echo =======================================================================
echo   TAPECHORD v5.0 ULTRA STUDIO — Windows 64-bit Installer (VST3 + App)
echo   Pure Lo-Fi & Bossa Nova + Lossless 48kHz FLAC Multi-Velocity Library
echo =======================================================================
echo.

set "SRC=%~dp0"
if "%SRC:~-1%"=="\" set "SRC=%SRC:~0,-1%"

if not exist "%SRC%\TapeChord.vst3" (
    echo [ERROR] Nu gasesc folderul TapeChord.vst3 langa acest script!
    echo         Dezarhiveaza TOT ZIP-ul mai intai (Extract All...) si ruleaza
    echo         INSTALL_WINDOWS.bat din folderul dezarhivat, NU din interiorul ZIP-ului!
    echo.
    pause
    exit /b 1
)

:: Check Administrator privileges so we can install into C:\Program Files\Common Files\VST3
net session >nul 2>&1
if %errorlevel% neq 0 (
    echo [INFO] Se cer drepturi de Administrator pentru instalare in:
    echo        C:\Program Files\Common Files\VST3\
    echo        ^(Apasa YES la fereastra Windows UAC^)
    echo.
    powershell -NoProfile -ExecutionPolicy Bypass -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
    if %errorlevel% equ 0 exit /b 0
    echo.
    echo [WARN] Nu s-au primit drepturi de Administrator.
    echo        Se instaleaza in folderul User VST3: %%LOCALAPPDATA%%\Programs\Common\VST3\
    set "VST3_DIR=%LOCALAPPDATA%\Programs\Common\VST3"
    set "IS_ADMIN=0"
) else (
    set "VST3_DIR=C:\Program Files\Common Files\VST3"
    set "IS_ADMIN=1"
)

echo [1/4] Instalare VST3 plugins in "%VST3_DIR%"...
if not exist "%VST3_DIR%" mkdir "%VST3_DIR%"

if exist "%VST3_DIR%\TapeChord.vst3" rmdir /s /q "%VST3_DIR%\TapeChord.vst3"
if exist "%VST3_DIR%\TapeChord FX.vst3" rmdir /s /q "%VST3_DIR%\TapeChord FX.vst3"

xcopy "%SRC%\TapeChord.vst3" "%VST3_DIR%\TapeChord.vst3\" /E /I /Y /Q >nul
if %errorlevel% neq 0 (
    echo [ERROR] Nu s-a putut copia TapeChord.vst3! Inchide Ableton / Studio One / FL Studio si incearca din nou.
    pause
    exit /b 1
)

if exist "%SRC%\TapeChord FX.vst3" (
    xcopy "%SRC%\TapeChord FX.vst3" "%VST3_DIR%\TapeChord FX.vst3\" /E /I /Y /Q >nul
)
echo       OK: TapeChord.vst3 + TapeChord FX.vst3 instalate!

echo [2/4] Instalare Librarie Ultra Studio Lossless 48kHz FLAC...
set "USER_CUSTOM=%APPDATA%\Antigravity Audio\TapeChord\UserLibrary"
if not exist "%USER_CUSTOM%\Drums" mkdir "%USER_CUSTOM%\Drums"
if not exist "%USER_CUSTOM%\Keys" mkdir "%USER_CUSTOM%\Keys"

if "%IS_ADMIN%"=="1" (
    set "SYS_LIB=C:\ProgramData\Antigravity Audio\TapeChord\Library"
    if exist "!SYS_LIB!" rmdir /s /q "!SYS_LIB!"
    xcopy "%SRC%\Library" "!SYS_LIB!\" /E /I /Y /Q >nul
    echo       OK: Librarie instalata in !SYS_LIB!
) else (
    set "USER_LIB=%APPDATA%\Antigravity Audio\TapeChord\Library"
    if exist "!USER_LIB!" rmdir /s /q "!USER_LIB!"
    xcopy "%SRC%\Library" "!USER_LIB!\" /E /I /Y /Q >nul
    echo       OK: Librarie instalata in !USER_LIB!
)

echo [3/4] Instalare aplicatie Standalone (TapeChord.exe)...
set "APP_DIR=%LOCALAPPDATA%\Programs\TapeChord"
if not exist "%APP_DIR%" mkdir "%APP_DIR%"
if exist "%SRC%\TapeChord.exe" (
    copy /Y "%SRC%\TapeChord.exe" "%APP_DIR%\TapeChord.exe" >nul
    echo       OK: %APP_DIR%\TapeChord.exe
)

echo [4/4] Creare scurtatura pe Desktop ("TapeChord Studio")...
powershell -NoProfile -ExecutionPolicy Bypass -Command ^
  "$ws = New-Object -ComObject WScript.Shell; " ^
  "$s = $ws.CreateShortcut([Environment]::GetFolderPath('Desktop') + '\TapeChord Studio.lnk'); " ^
  "$s.TargetPath = '%APP_DIR%\TapeChord.exe'; " ^
  "$s.WorkingDirectory = '%APP_DIR%'; " ^
  "$s.Description = 'TapeChord Studio Suite v4.0'; " ^
  "$s.Save()" >nul 2>&1

echo.
echo =======================================================================
echo   GATA! TapeChord Studio Suite v4.0 a fost instalat cu succes!
echo =======================================================================
echo.
echo   Pluginuri VST3 instalate in:
echo     %VST3_DIR%\TapeChord.vst3
echo     %VST3_DIR%\TapeChord FX.vst3
echo.
echo   PASI IN DAW:
echo     - Ableton Live: Settings -^> Plug-Ins -^> activeaza "Use VST3 Plug-In System Folders"
echo                     si apasa "Rescan" (tine ALT + click pe Rescan pentru full rescan).
echo                     Cauta "TapeChord" (Instrument) si "TapeChord FX" (Audio Effect).
echo     - Studio One:   Options -^> Locations -^> VST Plug-Ins -^> Reset Blacklist / Rescan.
echo     - FL Studio:    Manage Plugins -^> Find installed plugins (VST3).
echo.
pause
exit /b 0
