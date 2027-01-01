# Build and edit JustMoan

You can use and modify the JustMoan app code. Third-party components retain their own licenses.

Clone the repository with `git clone https://github.com/built-by-dhruv/JustMoan.git`. Run commands from its root. You need Python 3.9 or newer, curl and stable Rust with Cargo. The website and README work without any speech files.

## Windows x64

Install Visual Studio 2022 Community with Desktop development with C++ and the Windows SDK. Use the MSVC Rust toolchain.

```powershell
python scripts/fetch_models.py
.\scripts\build.cmd
.\bin\JustMoan.exe
```

Edit the Windows app in [main.cpp](../windows/main.cpp), its layout in [design.h](../windows/design.h), settings in [controls.h](../windows/controls.h) and updates in [updates.h](../windows/updates.h). Run the build again after changes.

### Build the Windows installer

Install [Inno Setup 6](https://jrsoftware.org/isdl.php) and run `python scripts/package.py win` after building the app. Share **dist/JustMoan-Setup.exe** with users. It includes the speech files and creates desktop and Start Menu shortcuts. The separate JustMoan.exe is the update payload.

## Linux x64

Install Python with Tk and ALSA tools. On Debian or Ubuntu use `sudo apt install python3-tk alsa-utils curl`. Use recent stable Rust supporting edition 2024.

```sh
python3 scripts/fetch_models.py --core
cargo build --release --manifest-path engine/Cargo.toml --bin dictate
cp engine/target/release/dictate linux/JustMoan assets/JustMoan.png bin/
python3 bin/JustMoan
```

Edit [the Linux window](../linux/JustMoan) and [native speech helper](../engine/src/bin/dictate.rs). Repeat the copy step after rebuilding. The helper reads mono 16 kHz signed 16-bit little-endian PCM from standard input.

## Where the gigabytes live

[Original speech files](https://huggingface.co/TelegramMessenger/TinyASR/tree/0b8ad96c026b90e3d47e20fa2b3d7b0c87a68239/models) stay outside Git. [fetch_models.py](../scripts/fetch_models.py) downloads a pinned revision and checks the unpacked files against [models.json](../scripts/models.json). Use `--verify` to check without downloading. The full set takes about 1.64 GB on disk. The core set needs about 82 MB.

The [TinyASR engine](https://github.com/dkaraush/tinyasr/tree/c2e03f26442ab2e4b9e14c3919a85eede2f86d84) and TelegramMessenger models ship with their [engine](../bin/ENGINE-LICENSE.txt) and [model](../bin/MODEL-LICENSE.txt) licenses. [Silero VAD](https://github.com/snakers4/silero-vad) has a [separate license](../bin/VAD-LICENSE.txt).

## Share a build

Keep automatic updates disabled for personal builds. Before distributing a fork, change the GitHub repository ID, download URLs and version numbers in both update clients so an official update cannot overwrite your changes. See [release instructions](RELEASING.md).
