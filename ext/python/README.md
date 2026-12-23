# syck for Python 3

A YAML loader and dumper with libsyck.

```python
import syck

syck.load("a: [1, 2.5, true, ~]")         # {'a': [1, 2.5, True, None]}
syck.load_documents("--- 1\n--- 2\n")     # [1, 2]
syck.dump({"a": [1, "1"]})                # '--- \na:\n  - 1\n  - "1"\n'
```

* `load(source, *, implicit_typing=True, version=(1, 2))` loads the first
  document of a `str` or `bytes`. `bytes` may be UTF-8, or UTF-16 and UTF-32
  with a BOM.
* `load_documents(source, ...)` loads all documents as list.
* `dump(object, *, headless=False, sort_keys=False, version=(1, 2))` dumps
  `None`, `bool`, `int`, `float`, `str`, `bytes`, `list`, `tuple` and `dict`.
  Collections which are used more than once are dumped as anchor and aliases.
* `syck.error`, a `ValueError`, is raised with a syntax error.

The `version` is the YAML version of a document without a `%YAML` directive.
YAML 1.2 is the default. With `(1, 1)` or `(1, 0)` you get the old implicit
types: `yes`, `no`, `on` and `off` as bools, octals without the `0o` prefix,
and ints and floats with base 60 or commas.
Timestamps and unknown tags are loaded as `str`.

## Build and test

Build libsyck first, in the root of the source tree with
`./configure && make`, or install it. Then

    python3 setup.py build_ext --inplace
    python3 -m unittest discover -s tests
