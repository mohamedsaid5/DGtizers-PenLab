"""Compile the new C++17 header with g++ and verify the data byte for byte."""
import json
import os
from pathlib import Path
import subprocess
import tempfile

from generate_header import HERE, generate


def fixture():
    data = HERE / "data"

    def read(name):
        return json.loads((data / name).read_text(encoding="utf-8"))

    for m in read("v18-labels.json"):
        yield from (m["context"], m["en"], m["ar"])
    for t in read("v18-tests.json"):
        for part in ("label", "hint"):
            for lang in ("en", "ar"):
                yield t[part][lang]
    for group, elements in read("v18-constants.json").items():
        for el in elements:
            yield from (group, el["text"])


def main():
    if generate(HERE / "data") != (HERE / "penlab18_text.h").read_bytes():
        raise ValueError("Regenerate the C++17 header first")
    with tempfile.TemporaryDirectory() as workdir:
        exe = Path(workdir) / ("ui_test.exe" if os.name == "nt" else "ui_test")
        subprocess.run([os.environ.get("CXX", "g++"), "-std=c++17", "-Wall", "-Wextra", "-Werror",
                        "-pedantic", str(HERE / "test_header.cpp"), "-o", str(exe)], check=True)
        subprocess.run([str(exe)], check=True)
        actual = subprocess.check_output([str(exe), "--dump"])
        expected = b"".join(s.encode("utf-8") + b"\0" for s in fixture())
        if actual != expected:
            raise ValueError("Compiled literals do not match the recovered text")
        print(f"Verified {len(expected)} bytes from the compiled UI fixture.")


if __name__ == "__main__":
    main()
