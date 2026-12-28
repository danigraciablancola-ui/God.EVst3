$ErrorActionPreference = 'Stop'
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target GodE_VST3
Write-Host "Expected VST3: build\GodE_artefacts\Release\VST3\God.E.vst3"
