@echo off
setlocal
cd /d "%~dp0"
where cl.exe >nul 2>nul
if errorlevel 1 (
    echo Open een x64 Native Tools Command Prompt for VS 2022 en voer dit script daar uit.
    exit /b 1
)
if not exist "Intermediate\Checks" mkdir "Intermediate\Checks"
cl /nologo /std:c++20 /EHsc /O2 /FoIntermediate\Checks\Run.obj /FeIntermediate\Checks\Run.exe Tests\Run.cpp || exit /b 1
cl /nologo /std:c++20 /EHsc /O2 /FoIntermediate\Checks\Mesh.obj /FeIntermediate\Checks\Mesh.exe Tests\Mesh.cpp || exit /b 1
Intermediate\Checks\Mesh.exe || exit /b 1
if exist Source\Gale\HillData.inl (
    cl /nologo /std:c++20 /EHsc /O2 /FoIntermediate\Checks\Hill.obj /FeIntermediate\Checks\Hill.exe Tests\Hill.cpp || exit /b 1
    Intermediate\Checks\Hill.exe || exit /b 1
)
cl /nologo /std:c++20 /EHsc /O2 /FoIntermediate\Checks\Jungle.obj /FeIntermediate\Checks\Jungle.exe Tests\Jungle.cpp || exit /b 1
Intermediate\Checks\Jungle.exe || exit /b 1
where node.exe >nul 2>nul
if errorlevel 1 (
    echo Node.js ontbreekt. De editortest wordt overgeslagen.
    Intermediate\Checks\Run.exe
) else (
    node Tests\Atelier.cjs || exit /b 1
    cl /nologo /std:c++20 /EHsc /O2 /FoIntermediate\Checks\Atelier.obj /FeIntermediate\Checks\Atelier.exe Tests\Atelier.cpp || exit /b 1
    Intermediate\Checks\Atelier.exe || exit /b 1
    node Tests\Editor.cjs > Intermediate\Checks\Trial.gale || exit /b 1
    Intermediate\Checks\Run.exe Intermediate\Checks\Trial.gale
)
