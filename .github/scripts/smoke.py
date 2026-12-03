"""Linux pseudo-terminal smoke test (requires python3-pexpect)."""
import os
from pathlib import Path
import sys
import tempfile
import pexpect

exe = Path(sys.argv[1]).resolve(strict=True)
variant = sys.argv[2]
assert variant in ("ja", "en", "original")
env = dict(os.environ, TERM="xterm-256color", LC_ALL="C.UTF-8",
           ROGUEOPTS="name=検証🍎,fruit=こけもも")

def start(cwd, *args):
    return pexpect.spawn(str(exe), list(args), cwd=cwd, env=env, encoding="utf-8",
                         codec_errors="replace", dimensions=(24, 80), timeout=10)

def finish(p):
    p.expect(pexpect.EOF)
    p.close()
    assert p.exitstatus == 0, (p.exitstatus, p.signalstatus, p.before)

with tempfile.TemporaryDirectory() as cwd:
    save = Path(cwd) / (exe.name + ".save")
    scores = Path(cwd) / (exe.name + ".scores")
    # Synchronize with the welcome message or the original-style status row.
    with start(cwd) as p:
        if variant == "ja":
            p.expect_exact("検証🍎")
        elif variant == "en":
            p.expect_exact("検証🍎")
        else:
            p.expect_exact("Level: 1")
        p.send("S")
        p.expect_exact("セーブするファイル名は？" if variant == "ja" else "File name?")
        p.send("\r")
        finish(p)
    assert save.stat().st_size > 0, "Save not created"
    with start(cwd, save.name if variant == "original" else "-r") as p:
        p.expect_exact(save.name)
        p.send("Q")
        p.expect_exact("ゲームを終了してよいのですか？" if variant == "ja" else "Really quit?")
        p.send("y")
        # Death/score screens can contain a space confirmation prompt.
        for _ in range(8):
            result = p.expect([pexpect.EOF, pexpect.TIMEOUT], timeout=0.5)
            if result == 0:
                break
            p.send(" ")
        finish(p)
    assert not save.exists(), "Restored save was not consumed"
    assert scores.stat().st_size > 0, "Score not created"
    before = scores.read_bytes()
    with start(cwd, "-s") as p:
        finish(p)
    assert scores.read_bytes() == before, "Score-only mode modified the score file"
print(f"PASS: {variant}: save, restore, quit, scores")
