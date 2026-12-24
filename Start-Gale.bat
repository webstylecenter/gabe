@echo off
setlocal
set "UE=%ProgramFiles%\Epic Games\UE_5.6"
if not "%~1"=="" set "UE=%~1"
if not exist "%UE%\Engine\Build\BatchFiles\Build.bat" (
    echo Unreal Engine 5.6 niet gevonden. Sleep de UE_5.6-map op dit bestand.
    pause
    exit /b 1
)
call "%UE%\Engine\Build\BatchFiles\Build.bat" GaleEditor Win64 Development -Project="%~dp0Gale.uproject" -WaitMutex
if errorlevel 1 (
    echo Compilatie mislukt. Controleer de eerste foutmelding hierboven.
    pause
    exit /b 1
)
start "" "%UE%\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0Gale.uproject"
