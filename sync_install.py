"""Update only program files of a locally configured existing CloudLive installation."""
import hashlib
import os
from pathlib import Path
import shutil
import tempfile


def sync(source):
    config = Path(__file__).with_name(".local-install")
    if not config.exists():
        return
    dest = Path(config.read_text(encoding="utf-8-sig").strip())
    if not dest.is_absolute() or not (dest / "CloudLive.exe").is_file():
        raise RuntimeError("Check .local-install before packaging")
    dest = dest.resolve()
    for name in ("README.md", "使用说明.md", "CloudLive.exe"):
        src = (source if name == 'CloudLive.exe' else Path(__file__).parent) / name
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
    sync(Path(__file__).resolve().parent / "build" / "player")
