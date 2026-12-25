"""Update only program files of a locally configured existing CloudLive installation."""
import hashlib
import os
from pathlib import Path
import shutil
import tempfile


ROOT = Path(__file__).resolve().parents[1]
VC_FILES = ('msvcp140.dll','msvcp140_1.dll','vcruntime140.dll','vcruntime140_1.dll')


def sync(source, dest=None):
    if dest is None:
        config = ROOT / ".local-install"
        if not config.exists():
            return
        dest = Path(config.read_text(encoding="utf-8-sig").strip())
    elif not (dest / "CloudLive.exe").is_file():
        return
    if not dest.is_absolute() or not (dest / "CloudLive.exe").is_file():
        raise RuntimeError("Check .local-install before packaging")
    dest = dest.resolve()
    for name in (*VC_FILES, "README.md", "使用说明.md", "CloudLive.exe"):
        src = source / name
        expected = hashlib.sha256(src.read_bytes()).digest()
        target = dest / name
        if target.is_symlink():
            raise RuntimeError("Refusing a symbolic link in the installation")
        if target.is_file() and hashlib.sha256(target.read_bytes()).digest() == expected:
            continue
        with tempfile.NamedTemporaryFile(dir=dest, delete=False) as tmp:
            temp = Path(tmp.name)
        try:
            shutil.copyfile(src, temp)
            if hashlib.sha256(temp.read_bytes()).digest() != expected:
                raise IOError("Installation copy failed verification")
            os.replace(temp, target)
        finally:
            temp.unlink(missing_ok=True)
    print("Local installation verified")


if __name__ == "__main__":
    sync(ROOT / "build" / "bundle")
