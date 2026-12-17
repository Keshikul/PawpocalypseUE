"""Keep, and put back, the Data files an uncommitted economy change replaced (D49, the night of 2026-12-16/17).

Data/ carries days of uncommitted work, so `git checkout` is no way back: this keeps its own copies.

  py tools/econ_revert.py --save NAME FILE.csv ...   # before a change: Data/FILE.csv -> build/econ/<NAME>/before/ (+ manifest)
  py tools/econ_revert.py --status NAME              # each kept file: changed since, or the same as before
  py tools/econ_revert.py --revert NAME              # put the kept files back in Data/ (then: py tools/import_data.py --run,
                                                     # editor closed, so the game's DataTables follow)
  py tools/econ_revert.py --self-test
A file is never overwritten by --save once kept (the first copy is the "before"); --revert refuses a manifest that does
not match its copies.
"""
import argparse
import hashlib
import json
import shutil
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DATA = ROOT / "Data"
STORE = ROOT.parent / "build" / "econ"


def sha(p):
    return hashlib.sha256(Path(p).read_bytes()).hexdigest()


def keep_dir(name, store):
    return store / name / "before"


def save(name, files, data=DATA, store=STORE):
    d = keep_dir(name, store)
    d.mkdir(parents=True, exist_ok=True)
    man_path = d / "manifest.json"
    man = json.loads(man_path.read_text(encoding="utf-8")) if man_path.exists() else {}
    for f in files:
        src = data / f
        if not src.exists():
            sys.exit("econ_revert: no %s" % src)
        if f in man:
            print("kept already (the first copy stays the before): %s" % f)
            continue
        shutil.copy2(src, d / f)
        man[f] = sha(src)
        print("kept %s (%s)" % (f, man[f][:12]))
    man_path.write_text(json.dumps(man, indent=1), encoding="utf-8")
    return man


def status(name, data=DATA, store=STORE):
    d = keep_dir(name, store)
    man = json.loads((d / "manifest.json").read_text(encoding="utf-8"))
    out = {}
    for f, h in sorted(man.items()):
        out[f] = "the same as before" if sha(data / f) == h else "changed since"
        print("%-28s %s" % (f, out[f]))
    return out


def revert(name, data=DATA, store=STORE):
    d = keep_dir(name, store)
    man = json.loads((d / "manifest.json").read_text(encoding="utf-8"))
    for f, h in man.items():
        if sha(d / f) != h:
            sys.exit("econ_revert: the kept %s does not match its manifest; nothing put back" % f)
    for f in sorted(man):
        shutil.copy2(d / f, data / f)
        print("put back %s" % f)
    print("Now, with the editor closed: py tools/import_data.py --run")
    return sorted(man)


def self_test():
    fails = []

    def check(what, ok):
        print("%-6s %s" % ("ok" if ok else "FAIL", what))
        if not ok:
            fails.append(what)

    with tempfile.TemporaryDirectory() as tmp:
        data, store = Path(tmp) / "Data", Path(tmp) / "build"
        data.mkdir()
        (data / "A.csv").write_bytes(b"id,x\na,1\n")
        (data / "B.csv").write_bytes(b"id,y\nb,2\n")
        save("t", ["A.csv", "B.csv"], data, store)
        (data / "A.csv").write_bytes(b"id,x\na,99\n")
        save("t", ["A.csv"], data, store)  # a second save keeps the FIRST copy
        st = status("t", data, store)
        check("a changed file reads changed", st["A.csv"] == "changed since")
        check("an unchanged file reads the same", st["B.csv"] == "the same as before")
        revert("t", data, store)
        check("revert puts the before back", (data / "A.csv").read_bytes() == b"id,x\na,1\n")
        check("everything the same after", set(status("t", data, store).values()) == {"the same as before"})
        (keep_dir("t", store) / "A.csv").write_bytes(b"damaged")
        (data / "A.csv").write_bytes(b"id,x\na,5\n")
        try:
            revert("t", data, store)
            check("a damaged copy is refused", False)
        except SystemExit:
            check("a damaged copy is refused, nothing put back", (data / "A.csv").read_bytes() == b"id,x\na,5\n")
    print("econ_revert self-test: %s" % ("PASS" if not fails else "FAIL"))
    return 1 if fails else 0


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--save", nargs="+", metavar=("NAME", "FILE"))
    ap.add_argument("--status")
    ap.add_argument("--revert")
    ap.add_argument("--self-test", action="store_true")
    a = ap.parse_args()
    if a.self_test:
        return self_test()
    if a.save:
        save(a.save[0], a.save[1:])
    elif a.status:
        status(a.status)
    elif a.revert:
        revert(a.revert)
    else:
        ap.print_help()
    return 0


if __name__ == "__main__":
    sys.exit(main())
