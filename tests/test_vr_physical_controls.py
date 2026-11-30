"""Game-free controller regressions for the optional physical controls.

Compiles the actual controller/pose policies against synthetic tracking samples.
No game image, generated game code, assets, GPU or headset is used.
"""
import argparse
import subprocess
import tempfile
from pathlib import Path

RUN_ALL_ARGS = ["--cxx", "{cxx}"]
ROOT = Path(__file__).resolve().parents[1]

CASES = ['hammer', 'gestures', 'swimming', 'climbing', 'native_gear', 'native_movement']

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--cxx", default="clang++")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="vr-physical-") as temp:
        temp = Path(temp)
        for name in CASES:
            cpp = name == "climbing"
            code = (ROOT / "tests/fixtures/vr_physical" / (name + (".cpp" if cpp else ".c"))).read_text()
            src = temp / (name + (".cpp" if cpp else ".c"))
            exe = temp / (name + ".exe")
            src.write_text(code)
            includes = [ROOT / "vr/input", ROOT / "vr/items/hammer", ROOT / "vr/items/gear"]
            command = [args.cxx, "-x", "c++" if cpp else "c", "-std=c++20" if cpp else "-std=c11", "-O2"]
            command += ["-I" + str(p) for p in includes]
            subprocess.run(command + [str(src), "-o", str(exe)], check=True)
            subprocess.run([str(exe)], check=True)

if __name__ == "__main__":
    main()
