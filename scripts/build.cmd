@echo off
setlocal
cd /d "%~dp0.."
if exist ".tools\cargo\bin\cargo.exe" (
  set "CARGO_HOME=%cd%\.tools\cargo"
  set "RUSTUP_HOME=%cd%\.tools\rustup"
  set "PATH=%cd%\.tools\cargo\bin;%PATH%"
)
if not exist .tools mkdir .tools
if not exist engine\Cargo.toml exit /b 1
call "%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" || exit /b 1
cargo build --lib --target-dir .tools\target --manifest-path engine\Cargo.toml --release --features c-api || exit /b 1
rc /nologo /fo .tools\icon.res windows\app.rc || exit /b 1
cl /nologo .tools\icon.res /O2 /std:c++20 /EHsc /utf-8 /DUNICODE /D_UNICODE /Iengine\include /Fo.tools\main.obj windows\main.cpp .tools\target\release\tinyasr.lib /Febin\JustMoan.exe /link /SUBSYSTEM:WINDOWS /OPT:REF /OPT:ICF user32.lib gdi32.lib shell32.lib winmm.lib windowsapp.lib ntdll.lib ws2_32.lib bcrypt.lib userenv.lib advapi32.lib ole32.lib


