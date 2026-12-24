#!/usr/bin/env python3
"""Summarize the output of the bench programs as markdown tables.

  summary.py C=c.tsv python=py.tsv ruby=rb.tsv ...

One table per operation: the MB/s of syck and libyaml per file, the factor
syck/libyaml, and the geometric mean of the factors.
"""
import math
import sys
from collections import OrderedDict


def read(path):
    """{op: {file: {impl: MB/s or text}}}, and the sizes"""
    ops, sizes = OrderedDict(), OrderedDict()
    with open(path) as f:
        for line in f:
            c = line.rstrip("\n").split("\t")
            if len(c) < 5 or c[2] == "verify":
                continue
            name, size, op, impl = c[:4]
            sizes[name] = int(size)
            val = float(c[5]) if len(c) > 5 else "error"
            ops.setdefault(op, OrderedDict()).setdefault(name, {})[impl] = val
    return ops, sizes


def fmt(v):
    return "%.1f" % v if isinstance(v, float) else v


def main(args):
    means = []
    for arg in args:
        lang, path = arg.split("=", 1)
        ops, sizes = read(path)
        for op, files in ops.items():
            impls = []
            for vals in files.values():
                impls.extend(i for i in vals if i not in impls)
            others = [i for i in impls if i != "libyaml"]
            print("\n### %s %s (MB/s)\n" % (lang, op))
            print("| file | KB | %s | libyaml | %s |" % (" | ".join(others), " | ".join("%s / libyaml" % o for o in others)))
            print("|---|--:|%s--:|%s" % ("--:|" * len(others), "--:|" * len(others)))
            logs = {o: [] for o in others}
            for name, vals in files.items():
                ref = vals.get("libyaml", "-")
                ratios = []
                for o in others:
                    v = vals.get(o, "-")
                    if isinstance(v, float) and isinstance(ref, float):
                        ratios.append("%.2f" % (v / ref))
                        logs[o].append(math.log(v / ref))
                    else:
                        ratios.append("-")
                print("| %s | %d | %s | %s | %s |" % (
                    name, round(sizes[name] / 1024), " | ".join(fmt(vals.get(o, "-")) for o in others),
                    fmt(ref), " | ".join(ratios)))
            for o in others:
                if logs[o]:
                    means.append((lang, op, o, math.exp(sum(logs[o]) / len(logs[o])), len(logs[o])))
    print("\n### geometric mean of the factors\n")
    print("| binding | op | impl | syck / libyaml | files |")
    print("|---|---|---|--:|--:|")
    for lang, op, impl, mean, n in means:
        print("| %s | %s | %s | %.2f | %d |" % (lang, op, impl, mean, n))


if __name__ == "__main__":
    main(sys.argv[1:])
