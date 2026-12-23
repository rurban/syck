import math
import sys
import unittest

import syck


class LoadTests(unittest.TestCase):
    def test_yaml12_types(self):
        """YAML 1.2 is the default"""
        self.assertEqual(
            syck.load(
                "- true\n- FALSE\n- ~\n- null\n- 12\n- -0x1F\n- 0o17\n- 017\n"
                "- 1.5\n- .5\n- 1e3\n- yes\n- 1:30\n- 1,000\n- 2001-12-14\n- <<\n"
            ),
            [True, False, None, None, 12, "-0x1F", 15, 17, 1.5, 0.5, 1000.0,
             "yes", "1:30", "1,000", "2001-12-14", "<<"],
        )
        self.assertEqual(syck.load("0x1F"), 31)
        self.assertEqual(syck.load(".inf"), math.inf)
        self.assertEqual(syck.load("-.inf"), -math.inf)
        self.assertTrue(math.isnan(syck.load(".nan")))

    def test_old_types(self):
        yaml = "- yes\n- off\n- 017\n- 0o17\n- 1:30\n- 1:30.5\n- 1,000\n- -0x1F\n"
        old = [True, False, 15, "0o17", 90, 90.5, 1000, -31]
        self.assertEqual(syck.load(yaml, version=(1, 1)), old)
        self.assertEqual(syck.load(yaml, version=(1, 0)), old)
        # the %YAML directive overrides the version
        self.assertEqual(syck.load("%YAML 1.1\n---\n" + yaml), old)
        self.assertEqual(
            syck.load("%YAML 1.2\n---\n- yes\n", version=(1, 0)), ["yes"]
        )

    def test_no_implicit_typing(self):
        self.assertEqual(
            syck.load("- true\n- 12\n- ~\n", implicit_typing=False),
            ["true", "12", "~"],
        )

    def test_big_int(self):
        self.assertEqual(syck.load(str(2**70)), 2**70)
        self.assertEqual(syck.load(str(-(2**70))), -(2**70))

    def test_explicit_tags(self):
        self.assertEqual(syck.load("- !!str 12\n- !!int '12'\n"), ["12", 12])
        self.assertEqual(syck.load("!binary aGVsbG8=\n"), b"hello")
        # not an int
        self.assertEqual(syck.load("!!int abc\n"), "abc")

    def test_bytes(self):
        text = "caf\u00e9: [\u20ac, \U0001d11e]\n"
        expected = {"caf\u00e9": ["\u20ac", "\U0001d11e"]}
        self.assertEqual(syck.load(text), expected)
        self.assertEqual(syck.load(text.encode("utf-8")), expected)
        # with the 5 BOM's
        for encoding in ("utf-8-sig", "utf-16", "utf-32"):
            self.assertEqual(syck.load(text.encode(encoding)), expected)
        for encoding in ("utf-16-le", "utf-16-be", "utf-32-le", "utf-32-be"):
            self.assertEqual(
                syck.load("\ufeff".encode(encoding) + text.encode(encoding)), expected
            )

    def test_documents(self):
        self.assertEqual(syck.load_documents("--- 1\n--- [a]\n--- {b: c}\n"),
                         [1, ["a"], {"b": "c"}])
        self.assertEqual(syck.load("--- 1\n--- 2\n"), 1)
        self.assertEqual(syck.load_documents(""), [])
        self.assertIsNone(syck.load(""))
        self.assertIsNone(syck.load("# only a comment\n"))

    def test_alias(self):
        doc = syck.load("a: &x [1, 2]\nb: *x\n")
        self.assertEqual(doc, {"a": [1, 2], "b": [1, 2]})
        self.assertIs(doc["a"], doc["b"])

    def test_errors(self):
        self.assertTrue(issubclass(syck.error, ValueError))
        with self.assertRaisesRegex(syck.error, r"syntax error at line 2"):
            syck.load("a: 1\n[ b ] ]\n")
        with self.assertRaises(syck.error):
            syck.load_documents("--- 1\n--- [ a\n")
        with self.assertRaises(TypeError):
            syck.load(12)
        with self.assertRaises(TypeError):
            syck.load("a", version=1)
        # a sequence is not hashable
        with self.assertRaises(TypeError):
            syck.load("? [a, b]\n: c\n")


class DumpTests(unittest.TestCase):
    def roundtrip(self, obj, **kwargs):
        yaml = syck.dump(obj, **kwargs)
        loaded = syck.load(yaml, **{k: v for k, v in kwargs.items() if k == "version"})
        self.assertEqual(obj, loaded, yaml)
        return yaml

    def test_scalars(self):
        for obj in (None, True, False, 0, 12, -12, 2**70, 1.5, -0.25, 1e22, 1.5e-7,
                    math.inf, -math.inf, "", "a", "a b", "true", "null", "~", "12",
                    "1.5", "0o17", "yes", "a: b", "- a", "#a", " a ", "a\nb\n",
                    "caf\u00e9 \u20ac \U0001d11e", "'", '"', "[a]", "{a}", "*a", "&a",
                    "!a", "%a", "@a", "a,b", "2001-12-14", "1:30", "<<"):
            with self.subTest(obj=obj):
                self.roundtrip(obj)
                self.roundtrip(obj, version=(1, 0))
                self.roundtrip([obj, {"key": obj}])
        self.assertTrue(math.isnan(syck.load(syck.dump(math.nan))))

    def test_types_stay(self):
        """no int from a str, and no str from an int"""
        yaml = self.roundtrip(["1", 1, "true", True, "~", None])
        self.assertEqual(yaml, '--- \n- "1"\n- 1\n- "true"\n- true\n- "~"\n- ~\n')

    def test_version(self):
        self.assertEqual(syck.dump("yes"), "--- yes\n")
        self.assertEqual(syck.dump("yes", version=(1, 1)), '--- "yes"\n')
        self.assertEqual(syck.dump("0o17", version=(1, 1)), "--- 0o17\n")
        self.assertEqual(syck.dump("0o17"), '--- "0o17"\n')

    def test_collections(self):
        obj = {"seq": [1, [2, [3, []]], {}], "map": {"a": {"b": {"c": None}}}, "": [""]}
        self.roundtrip(obj)
        self.assertEqual(syck.load(syck.dump((1, (2, 3)))), [1, [2, 3]])
        self.roundtrip({1: "int", 1.5: "float", True: "bool", None: "null", "s": "str"})
        self.roundtrip(list(range(1000)))

    def test_bytes(self):
        self.roundtrip(b"hello")
        self.roundtrip({"data": bytes(range(256)) * 4})

    def test_options(self):
        self.assertEqual(syck.dump({"a": 1}, headless=True), "a: 1\n")
        self.assertEqual(syck.dump({"b": 1, "a": 2, "c": 3}, sort_keys=True, headless=True),
                         "a: 2\nb: 1\nc: 3\n")
        self.assertEqual(syck.dump({"b": 1, "a": 2}, headless=True), "b: 1\na: 2\n")

    def test_shared(self):
        shared = [1, 2]
        yaml = syck.dump({"a": shared, "b": shared, "c": [1, 2], "d": shared})
        self.assertEqual(yaml.count("&"), 1, yaml)
        self.assertEqual(yaml.count("*"), 2, yaml)
        doc = syck.load(yaml)
        self.assertIs(doc["a"], doc["b"])
        self.assertIs(doc["a"], doc["d"])
        self.assertIsNot(doc["a"], doc["c"])
        # equal scalars are no aliases
        self.assertNotIn("&", syck.dump(["same", "same", 1000, 1000]))

    def test_recursive(self):
        seq = [1]
        seq.append(seq)
        yaml = syck.dump(seq)
        self.assertIn("&", yaml)
        self.assertIn("*", yaml)

    def test_errors(self):
        with self.assertRaisesRegex(TypeError, "cannot dump object objects"):
            syck.dump([1, object()])
        with self.assertRaises(TypeError):
            syck.dump()
        with self.assertRaises(UnicodeEncodeError):
            syck.dump("\udc80")


class LeakTests(unittest.TestCase):
    @unittest.skipUnless(hasattr(sys, "getallocatedblocks"), "CPython only")
    def test_no_leaks(self):
        yaml = "a: &x [1, 2.5, true, ~, str]\nb: *x\nc: {d: [e, f]}\n--- 2\n"
        obj = syck.load(yaml)

        def run():
            for _ in range(200):
                syck.load(yaml)
                syck.load_documents(yaml)
                syck.dump(obj)
                for bad in ("[ a ] ]\n", "? [a]\n: b\n"):
                    try:
                        syck.load(bad)
                    except (syck.error, TypeError):
                        pass
                try:
                    syck.dump([obj, object()])
                except TypeError:
                    pass

        run()
        before = sys.getallocatedblocks()
        run()
        self.assertLess(sys.getallocatedblocks() - before, 50)


if __name__ == "__main__":
    unittest.main()
