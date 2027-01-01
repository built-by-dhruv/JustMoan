@echo off
setlocal
cd /d "%~dp0.."
if exist ".tools\cargo\bin\cargo.exe" (
set "CARGO_HOME=%cd%\.tools\cargo"
set "RUSTUP_HOME=%cd%\.tools\rustup"
set "PATH=%cd%\.tools\cargo\bin;%PATH%"
)
set CARGO_TARGET_X86_64_UNKNOWN_LINUX_MUSL_LINKER=rust-lld
cargo build --release --manifest-path engine\Cargo.toml --target-dir .tools\target --target x86_64-unknown-linux-musl --bin dictate
