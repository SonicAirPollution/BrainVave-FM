#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
import os, pathlib, shutil, subprocess, tempfile
root=pathlib.Path(__file__).resolve().parents[1]
cc=os.environ.get("CC", "cc")
if not shutil.which(cc): raise SystemExit("Set CC to a C99 compiler, for example gcc or clang.")
with tempfile.TemporaryDirectory(prefix="brainvave-tests-") as temp:
    for test in sorted((root/"tests").glob("*_test.c")):
        exe=pathlib.Path(temp)/(test.stem+(".exe" if os.name=="nt" else ""))
        subprocess.run([cc,"-std=c99","-O0","-I",str(root/"module"),str(test),"-o",str(exe)],check=True)
        result=subprocess.run([str(exe)],capture_output=True,text=True)
        print(test.name, result.stdout.strip(), flush=True)
        if result.returncode:
            print(result.stderr, flush=True)
            raise SystemExit(result.returncode)
