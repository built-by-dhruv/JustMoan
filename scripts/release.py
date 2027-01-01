"""Build a versioned draft. Publishing remains a separate step."""
import hashlib, json, re, subprocess, sys, tarfile
from pathlib import Path

repo = "built-by-dhruv/JustMoan"

def run(*args):
    subprocess.run(args, check=True)

def digest(path):
    sha = hashlib.sha256()
    with path.open("rb") as src:
        while block := src.read(1024 * 1024):
            sha.update(block)
    return "sha256:" + sha.hexdigest()

def verify(assets, paths):
    remote = {a["name"]: a["digest"] for a in assets if a["state"] == "uploaded"}
    for path in paths:
        if remote.get(path.name) != digest(path):
            raise RuntimeError("Missing or different GitHub asset " + path.name)
        print("Verified", path.name)

def main(version):
    if not re.fullmatch(r"(?:0|[1-9][0-9]*)(?:\.(?:0|[1-9][0-9]*)){2}", version):
        raise SystemExit("Enter a version like 1.0.1")
    latest = json.loads(subprocess.check_output(["gh","api",f"repos/{repo}/releases/latest"]))
    if tuple(map(int, version.split("."))) <= tuple(map(int, latest["tag_name"][1:].split("."))):
        raise SystemExit("Choose a version higher than the latest release")
    for file, prefix in [("windows/updates.h",'constexpr wchar_t version[]=L"'),("linux/JustMoan",'VERSION = "')]:
        p = Path(file)
        text, count = re.subn(re.escape(prefix)+r'[0-9.]+",?',prefix+version+'"',p.read_text(encoding="utf8"))
        if count != 1:
            raise RuntimeError("Version marker missing in "+file)
        p.write_bytes(text.encode())
    run("cmd.exe","/c",r"scripts\build.cmd")
    run("cmd.exe","/c",r"scripts\build-linux.cmd")
    run(sys.executable,"scripts/package.py","win","linux")
    paths = [Path("dist") / n for n in ("JustMoan.exe","JustMoan-Setup.exe","JustMoan-Linux-x64.tar.gz")]
    with tarfile.open(paths[2]) as archive:
        for name in ("JustMoan","dictate","JustMoan.png","model.bin","hindi.bin","vad.bin"):
            archive.getmember("JustMoan/"+name)
    run("gh","release","create","v"+version,*map(str,paths),"-R",repo,"--draft","--title","JustMoan "+version,
        "--notes","Windows users should open JustMoan-Setup.exe and click Install. Linux users should extract the Linux archive. JustMoan.exe is for automatic updates only.")
    drafts = json.loads(subprocess.check_output(["gh","api",f"repos/{repo}/releases"]))
    verify(next(r["assets"] for r in drafts if r["tag_name"]=="v"+version),paths)

if __name__ == "__main__":
    main(sys.argv[1])
