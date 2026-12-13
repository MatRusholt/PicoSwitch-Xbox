"""Set up pinned dependencies in .deps. No edits to existing user SDKs."""
from pathlib import Path
import subprocess

root = Path(__file__).resolve().parents[1]
deps = root / ".deps"


def git(path, *args, check=True):
    return subprocess.run(["git", "-C", path, "-c", "core.autocrlf=false", *args],
                          check=check, stdout=subprocess.PIPE, stderr=None if check else subprocess.PIPE, text=True)


def checkout(name, repo, revision):
    path = deps / name
    path.mkdir(parents=True, exist_ok=True)
    if not (path / ".git").exists():
        git(path, "init", "-q")
        git(path, "fetch", "--depth=1", "https://github.com/" + repo + ".git", revision)
        git(path, "checkout", "--detach", "FETCH_HEAD")
    if git(path, "rev-parse", "HEAD").stdout.strip() != revision:
        raise RuntimeError(f"Unexpected revision in {path}")
    return path


def patch(path, patch_file):
    file = root / patch_file
    if git(path, "apply", "--check", "-R", file, check=False).returncode:
        git(path, "apply", file)


sdk = checkout("sdk", "raspberrypi/pico-sdk", "6a7db34ff63345a7badec79ebea3aaef1712f374")
git(sdk, "submodule", "update", "--init", "--depth", "1",
    "lib/tinyusb", "lib/cyw43-driver", "lib/lwip", "lib/btstack")
blue = checkout("bluepad32", "ricardoquesada/bluepad32", "d69cfcb59aad3836e07ba024b4b75c5a7a095d9c")
bt = checkout("bluepad32/external/btstack", "bluekitchen/btstack", "1808b31c638a4bb9941efb675570cb24a5266d47")
patch(blue, "firmware/bluepad32.patch")
patch(bt, "Kilde/BTstack.patch")
print("Set PICO_SDK_PATH to", sdk)
