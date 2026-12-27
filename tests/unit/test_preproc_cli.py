import pathlib
import subprocess
import sys
import tempfile

binp = sys.argv[1]
with tempfile.TemporaryDirectory() as d:
    p = pathlib.Path(d)
    inp = p / "a.f90"
    outp = p / "b.f90"
    empty = p / "e.f90"
    inp.write_text("i=winio@()\n", encoding="utf-8")
    empty.write_text("", encoding="utf-8")

    assert subprocess.run([binp], capture_output=True).returncode == 2
    assert subprocess.run([binp, str(p / "missing.f90")], capture_output=True).returncode == 1
    assert subprocess.run([binp, "-o", str(p / "nodir" / "x.f90"), str(inp)], capture_output=True).returncode == 1

    r1 = subprocess.run([binp, str(inp)], capture_output=True, text=True)
    assert r1.returncode == 0 and r1.stdout == "i=winio$()\n"

    r2 = subprocess.run([binp, "--fixed", "-o", str(outp), str(inp)], capture_output=True)
    assert r2.returncode == 0 and outp.read_text(encoding="utf-8") == "i=winio$()\n"

    r3 = subprocess.run([binp, str(empty)], capture_output=True)
    assert r3.returncode == 0
