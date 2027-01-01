from pathlib import Path
import sys,tarfile,shutil
out=Path('dist')
out.mkdir(exist_ok=True)
root=Path('bin')
shared=[*root.glob('*-LICENSE.txt'),*root.glob('*.bin')]
if 'win' in sys.argv:
    import os, re, subprocess
    subprocess.run([sys.executable,'scripts/fetch_models.py','--verify'],check=True)
    version = re.search(r'version\[\]=L"([0-9.]+)"',Path('windows/updates.h').read_text()).group(1)
    candidates = [Path('.tools/inno/ISCC.exe'),
                  Path(os.environ.get('LOCALAPPDATA','.'))/'Programs/Inno Setup 6/ISCC.exe',
                  Path(os.environ.get('ProgramFiles(x86)','.'))/'Inno Setup 6/ISCC.exe']
    compiler = shutil.which('ISCC.exe') or next((str(p.resolve()) for p in candidates if p.is_file()),None)
    if not compiler:
        raise SystemExit('Install Inno Setup 6 or add ISCC.exe to PATH.')
    subprocess.run([compiler,'/Q',f'/DAppVersion={version}','windows/installer.iss'],check=True)
    shutil.copyfile(root/'JustMoan.exe',out/'JustMoan.exe')
if 'linux' in sys.argv:
    with tarfile.open(out/'JustMoan-Linux-x64.tar.gz','w:gz',compresslevel=1) as t:
        for f in shared+[Path('assets/download.png'),Path('assets/JustMoan.png'),Path('README.md'),Path('linux/JustMoan'),Path('.tools/target/x86_64-unknown-linux-musl/release/dictate')]:
            info=t.gettarinfo(str(f),'JustMoan/'+f.name)
            info.mode=0o755 if f.name in ('JustMoan','dictate') else 0o644
            with f.open('rb') as src:t.addfile(info,src)
