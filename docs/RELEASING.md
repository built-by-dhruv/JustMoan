# Publishing a JustMoan release

The public repository is built-by-dhruv/JustMoan. Its main branch serves the README, icon and GitHub Pages site. This repository also includes the source. Speech files stay outside Git.

## Publish a new version

1. Make the changes and close any copy of the app running from bin. Keep all models, licenses and the languages folder in bin.
2. From PowerShell at the repository root, run `python scripts/release.py 1.0.1` with a higher three-part version each time. It updates both version strings, builds both platforms, verifies speech files and uploads a **draft**. It needs Inno Setup 6, Visual Studio 2022 Community with desktop C++, the local Rust toolchain with x86_64-unknown-linux-musl, Python 3.9+ and a signed-in GitHub CLI. To install the Rust target with this workspace's toolchain, set CARGO_HOME and RUSTUP_HOME as in scripts/build-linux.cmd and run `rustup target add x86_64-unknown-linux-musl`.
3. Test the Windows installer and extracted Linux download. Add release notes on [GitHub Releases](https://github.com/built-by-dhruv/JustMoan/releases). Keep all three filenames unchanged. Mark the release as latest and publish it. Do not mark it as a prerelease.
4. Check both buttons on [the download page](https://built-by-dhruv.github.io/JustMoan/). They follow the latest published release automatically. Test automatic updates from an older installation.

A commit or a draft alone will not trigger updates. Both apps use the numeric vMAJOR.MINOR.PATCH tag and the GitHub API asset digest. Windows updates JustMoan.exe in place, retaining a .previous copy. Linux downloads the archive and replaces JustMoan and dictate. Keep the engine and launcher compatible. Models and other resources stay in place. If those change, ask Windows users to rerun JustMoan-Setup.exe and Linux users to extract the new archive.

Protect the GitHub account with two-factor authentication. The updater trusts this repository and GitHub's digest. It does not check a separate publisher signature.

## Edit the site

Edit index.html, assets/JustMoan.png, assets/download.png or README.md and push to main. GitHub Pages deploys the root of main.
