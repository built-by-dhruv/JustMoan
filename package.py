from pathlib import Path
import zipfile,sys,tarfile,shutil
out=Path('dist')
out.mkdir(exist_ok=True)
root=Path('bin')
shared=[*root.glob('*-LICENSE.txt'),*root.glob('*.bin')]
if 'models' in sys.argv:
    with zipfile.ZipFile(out/'base.zip','w',8,compresslevel=1) as z:
        for f in shared+list(root.glob('languages/*.bin')):
            z.write(f,f.relative_to(root))
if 'win' in sys.argv:
    archive=out/'JustMoan-Windows-x64.zip'
    shutil.copyfile(out/'base.zip',archive)
    with zipfile.ZipFile(archive,'a',8) as z:
        z.write('README.md')
        z.write('download.png')
        z.write('bin/JustMoan.exe','JustMoan.exe')
    shutil.copyfile('bin/JustMoan.exe',out/'JustMoan.exe')
    with zipfile.ZipFile(archive) as z: assert z.testzip() is None
if 'linux' in sys.argv:
    with tarfile.open(out/'JustMoan-Linux-x64.tar.gz','w:gz',compresslevel=1) as t:
        for f in shared+[Path('download.png'),Path('JustMoan.png'),Path('README.md'),Path('linux/JustMoan'),Path('.tools/target/x86_64-unknown-linux-musl/release/dictate')]:
            info=t.gettarinfo(str(f),'JustMoan/'+f.name)
            info.mode=0o755 if f.name in ('JustMoan','dictate') else 0o644
            with f.open('rb') as src:t.addfile(info,src)
