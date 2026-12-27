# syck for Lua

A YAML loader and dumper with libsyck, for Lua.

```lua
require("yaml")                             -- sets the global yaml

local t = yaml.load("a: [1, 2.5, yes, ~]")  -- { a = { 1.0, 2.5, true } }
print(yaml.dump({ 1, 2, "three" }))         -- "--- \n- 1\n- 2\n- three\n"
yaml.dump_file({ x = 1 }, "x.yaml")
local x = yaml.load_file("x.yaml")
```

The C module `syck` provides:

* `syck.load(string)` loads the first document of a YAML string into Lua
  values. Numbers are loaded as floats. It returns `nil` for an empty
  document, and raises an error with a syntax error.
* `syck.dump(value)` returns the YAML of a string, number, boolean or table.
  A table with array elements (`#t > 0`) is dumped as sequence, in its order,
  otherwise as mapping with sorted keys.

The `yaml` module wraps `syck`, and adds the file functions:

* `yaml.load(string)`, `yaml.dump(value [, file])`, with `dump` writing to
  the open `file` if given,
* `yaml.load_file(filename)` and `yaml.dump_file(value, filename)`, which
  return `nil, error` when the file cannot be opened.

Both use the YAML 1.0 types: `yes`, `no`, `on` and `off` are booleans, and
`~` is `nil`.

## Build and test

Build libsyck first, in the root of the source tree with
`./configure && make`, then here:

```sh
make CFLAGS="-O2 -fPIC -I../../lib" LIBS="-L../../lib/.libs -lsyck"
LD_LIBRARY_PATH=../../lib/.libs make test
```

The test needs [luaunit](https://github.com/bluebird75/luaunit).
`make install` installs `syck.so` and `yaml.lua` into the Lua module
directories of `pkg-config lua`.
