#!/usr/bin/env python3
"""Generate the synthetic benchmark corpus. Usage: gen-data.py <dir>

Deterministic, ASCII only, and without scalars whose type depends on the
YAML version (no yes/no, octals, timestamps), so that every binding loads
the same data.
"""
import os
import random
import sys

WORDS = """lorem ipsum dolor sit amet consectetur adipiscing elit sed do eiusmod
tempor incididunt ut labore et dolore magna aliqua enim ad minim veniam quis
nostrud exercitation ullamco laboris nisi aliquip ex ea commodo consequat duis
aute irure in reprehenderit voluptate velit esse cillum fugiat nulla pariatur
excepteur sint occaecat cupidatat non proident sunt culpa qui officia deserunt
mollit anim id est laborum""".split()

rnd = random.Random(42)


def words(lo, hi):
    return " ".join(rnd.choice(WORDS) for _ in range(rnd.randint(lo, hi)))


def flt():
    # exact in binary and canonical in all bindings
    return "%d.%s" % (rnd.randint(1, 999), rnd.choice(["25", "5", "75", "125"]))


def record(i):
    return {
        "id": i,
        "name": words(2, 3),
        "email": "%s.%s@example.com" % (rnd.choice(WORDS), rnd.choice(WORDS)),
        "active": rnd.choice(["true", "false"]),
        "score": flt(),
        "tags": [rnd.choice(WORDS) for _ in range(rnd.randint(1, 5))],
        "address": {
            "street": "%d %s street" % (rnd.randint(1, 9999), rnd.choice(WORDS)),
            "city": rnd.choice(WORDS),
            "zip": rnd.randint(10000, 99999),
        },
        "notes": "~",
    }


def records(n):
    """block style, the usual data dump"""
    out = ["---"]
    for i in range(n):
        r = record(i)
        out.append("- id: %d" % r["id"])
        out.append("  name: %s" % r["name"])
        out.append("  email: %s" % r["email"])
        out.append("  active: %s" % r["active"])
        out.append("  score: %s" % r["score"])
        out.append("  tags:")
        out.extend("    - %s" % t for t in r["tags"])
        out.append("  address:")
        out.append("    street: %s" % r["address"]["street"])
        out.append("    city: %s" % r["address"]["city"])
        out.append("    zip: %d" % r["address"]["zip"])
        out.append("  notes: ~")
    return "\n".join(out) + "\n"


def flow(n):
    """flow style with quoted strings, as a JSON writer with spaces does it"""
    out = []
    for i in range(n):
        r = record(i)
        out.append(
            '{"id": %d, "name": "%s", "email": "%s", "active": %s, "score": %s, '
            '"tags": [%s], "address": {"street": "%s", "city": "%s", "zip": %d}, '
            '"notes": null}'
            % (
                r["id"], r["name"], r["email"], r["active"], r["score"],
                ", ".join('"%s"' % t for t in r["tags"]),
                r["address"]["street"], r["address"]["city"], r["address"]["zip"],
            )
        )
    return "[" + ",\n".join(out) + "]\n"


def strings(n):
    """long scalars in all five styles"""
    out = ["---"]
    for i in range(n):
        out.append("- plain: %s" % words(8, 14))
        out.append('  double: "%s\\n\\t%s \\"%s\\" \\\\"' % (words(4, 8), words(2, 4), words(1, 2)))
        out.append("  single: '%s it''s %s'" % (words(4, 8), words(2, 4)))
        out.append("  literal: |")
        out.extend("    %s" % words(6, 12) for _ in range(rnd.randint(2, 5)))
        out.append("  folded: >")
        out.extend("    %s" % words(6, 12) for _ in range(rnd.randint(2, 5)))
    return "\n".join(out) + "\n"


def anchors(n):
    """anchored mappings and sequences, and many aliases to them"""
    out = ["---", "defaults:"]
    for i in range(20):
        out.append("  - &d%d" % i)
        out.append("    adapter: %s" % rnd.choice(WORDS))
        out.append("    host: %s.example.com" % rnd.choice(WORDS))
        out.append("    port: %d" % rnd.randint(1024, 65535))
        out.append("    options: &o%d [%s]" % (i, ", ".join(rnd.choice(WORDS) for _ in range(4))))
    out.append("services:")
    for i in range(n):
        out.append("  - name: %s-%d" % (rnd.choice(WORDS), i))
        out.append("    database: *d%d" % rnd.randint(0, 19))
        out.append("    cache: *d%d" % rnd.randint(0, 19))
        out.append("    options: *o%d" % rnd.randint(0, 19))
    return "\n".join(out) + "\n"


def config():
    """a small configuration file: the per-call overhead"""
    return """---
version: 3
name: example-app
services:
  web:
    image: nginx:1.27
    ports:
      - 80:80
      - 443:443
    environment:
      LOG_LEVEL: info
      WORKERS: 4
      TIMEOUT: 30.5
    depends_on: [api, cache]
    restart: always
  api:
    image: "example/api:2.4.1"
    command: ["serve", "--port", "8080"]
    environment:
      DATABASE_URL: postgres://db:5432/app
      DEBUG: false
    healthcheck:
      test: curl -f http://localhost:8080/health
      interval: 10
      retries: 3
  cache:
    image: redis:7
    volumes:
      - cache-data:/data
volumes:
  cache-data: ~
description: |
  An example application,
  with three services.
"""


def main():
    d = sys.argv[1]
    os.makedirs(d, exist_ok=True)
    for name, text in (
        ("config.yaml", config()),
        ("records.yaml", records(2500)),
        ("flow.yaml", flow(2500)),
        ("strings.yaml", strings(900)),
        ("anchors.yaml", anchors(6000)),
    ):
        with open(os.path.join(d, name), "w") as f:
            f.write(text)


if __name__ == "__main__":
    main()
