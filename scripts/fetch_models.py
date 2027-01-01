"""Restore the pinned speech files without storing weights in Git."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import gzip
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parent.parent
BIN = ROOT / "bin"
BASE = "https://huggingface.co/TelegramMessenger/TinyASR/resolve/0b8ad96c026b90e3d47e20fa2b3d7b0c87a68239/models/"
CORE = {"en-es-it-pt.tzf.gz": "model.bin", "hi-mr-ur.tzf.gz": "hindi.bin", "silero_vad.onnx.gz": "vad.bin"}
HASHES = json.loads((ROOT/"scripts/models.json").read_text())


def valid(path, expected):
    return path.is_file() and hashlib.sha256(path.read_bytes()).hexdigest() == expected


def restore(name):
    expected = HASHES[name]
    paths = []
    if name in CORE:
        paths.append(BIN/CORE[name])
    if name.endswith(".tzf.gz") and not args.core:
        paths.append(BIN/"languages"/(name.split(".")[0]+".bin"))
    if not paths:
        return
    with tempfile.TemporaryDirectory(dir=BIN) as folder:
        source = next((p for p in paths if valid(p,expected)), None)
        if source is None:
            if args.verify:
                raise ValueError(f"Missing or incorrect file for {name}")
            archive = Path(folder)/name
            print("Downloading",name,flush=True)
            subprocess.run(["curl","-fLsS","--retry","3","--max-time","300",BASE+name,"-o",str(archive)],check=True)
            source = Path(folder)/"model"
            with gzip.open(archive,"rb") as src, source.open("wb") as out:
                shutil.copyfileobj(src,out)
            if not valid(source,expected):
                raise ValueError(f"Unexpected contents for {name}")
        for path in paths:
            if path == source or valid(path,expected):
                continue
            if args.verify:
                raise ValueError(f"Missing or incorrect file {path}")
            temp = Path(folder)/"copy"
            shutil.copyfile(source,temp)
            temp.replace(path)


if __name__ == "__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--core",action="store_true",help="Only the three files needed by Linux")
    parser.add_argument("--verify",action="store_true",help="Check local files without downloading")
    args=parser.parse_args()
    (BIN/"languages").mkdir(parents=True,exist_ok=True)
    with ThreadPoolExecutor(4) as pool:
        list(pool.map(restore,HASHES))
    print("Speech files verified.")
