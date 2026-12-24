#!/usr/bin/env python3
"""syck against PyYAML with libyaml (CSafeLoader, CSafeDumper).

  PYTHONPATH=ext/python python3 bench/bench.py [-t seconds] file.yaml ...

Prints tab separated: file, bytes, op, impl, ms, MB/s. The best of 5.
"dump" writes the data which the same module did load.
"""
import os
import sys
import time

import syck
import yaml

MIN_TIME = 0.3
REPEATS = 5

IMPLS = (
    ("syck", syck.load, syck.dump),
    (
        "libyaml",
        lambda s: yaml.load(s, Loader=yaml.CSafeLoader),
        lambda d: yaml.dump(d, Dumper=yaml.CSafeDumper),
    ),
)


def bench(fn, arg):
    n = 1
    while True:
        t0 = time.perf_counter()
        for _ in range(n):
            fn(arg)
        t = time.perf_counter() - t0
        if t >= MIN_TIME / 4:
            break
        n *= 2
    n = int(n * MIN_TIME / t) + 1
    best = None
    for _ in range(REPEATS):
        t0 = time.perf_counter()
        for _ in range(n):
            fn(arg)
        t = (time.perf_counter() - t0) / n
        if best is None or t < best:
            best = t
    return best


def main(args):
    global MIN_TIME
    if args and args[0] == "-t":
        MIN_TIME = float(args[1])
        args = args[2:]
    for path in args:
        name = os.path.basename(path)
        with open(path, encoding="utf-8") as f:
            text = f.read()
        size = len(text.encode("utf-8"))
        data = {}
        for impl, load, dump in IMPLS:
            try:
                data[impl] = load(text)
            except Exception as e:
                print("%s\t%d\tload\t%s\tERROR %s" % (name, size, impl, str(e).split("\n")[0][:60]))
        same = len(data) == 2 and data["syck"] == data["libyaml"]
        print("%s\t%d\tverify\t%s" % (name, size, "same data" if same else "data differs"))
        for impl, load, dump in IMPLS:
            if impl not in data:
                continue
            t = bench(load, text)
            print("%s\t%d\tload\t%s\t%.4f\t%.1f" % (name, size, impl, t * 1e3, size / t / 1e6))
            try:
                dump(data[impl])
            except Exception as e:
                print("%s\t%d\tdump\t%s\tERROR %s" % (name, size, impl, str(e).split("\n")[0][:60]))
                continue
            t = bench(dump, data[impl])
            print("%s\t%d\tdump\t%s\t%.4f\t%.1f" % (name, size, impl, t * 1e3, size / t / 1e6))
            sys.stdout.flush()


if __name__ == "__main__":
    main(sys.argv[1:])
