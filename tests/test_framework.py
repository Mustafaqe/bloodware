import hashlib
import json
import re
import struct
import unittest
from pathlib import Path

from tools.device import ORIGINAL, EXPANDED, layout


def table(rows):
    entries = b"".join(struct.pack("<HBBII16sI", 0x50aa, *row, b"test", 0) for row in rows)
    return entries + b"\xeb\xeb" + 14*b"\xff" + hashlib.md5(entries).digest()


class FrameworkTests(unittest.TestCase):
    def test_known_factory_layouts(self):
        for rows in (ORIGINAL, EXPANDED):
            self.assertEqual(layout(table(rows)), rows)

    def test_refuse_corrupt_or_changed_partition_table(self):
        other = ORIGINAL.copy()
        other[1] = (0, 0, 0x20000, 0x100000)
        for data in [table(other), b"", table(ORIGINAL)[:-1], table(EXPANDED)[::-1]]:
            with self.assertRaises(ValueError):
                layout(data)

    def test_bindings_match_native_abi(self):
        service = Path("app/board.blood").read_text()
        sources = "\n".join(path.read_text() for path in Path("firmware").glob("*.cpp"))
        declared = {}
        for params, result, symbol in re.findall(r'fn \w+\(([^)]*)\)(.*?) = "(bw_\w+)"', service):
            # Each slice lowers to an i32 pointer and an i32 size.
            self.assertNotIn(symbol, declared)
            declared[symbol] = (params.count(":") + params.count("[u8]"), bool(result))
        bound = {}
        for result, symbol, params in re.findall(r'(void|u32) w2c_env_(bw_\w+)\(([^)]*)\)', sources):
            self.assertNotIn(symbol, bound)
            self.assertIn("w2c_env", params)
            bound[symbol] = (params.count(","), result != "void")
        self.assertEqual(declared, bound)
        self.assertGreater(len(bound), 60)

    def test_editor_commands_match(self):
        vs = json.loads(Path(".vscode/tasks.json").read_text())["tasks"]
        zed = json.loads(Path(".zed/tasks.json").read_text())
        self.assertEqual([t["args"] for t in vs], [t["args"] for t in zed])
        for task in vs:
            self.assertNotIn("--expand", task["args"])
            if len(task["args"]) > 1:
                self.assertTrue(Path("examples", task["args"][1] + ".blood").exists())
        json.loads(Path(".vscode/bloodware.code-snippets").read_text())

    def test_selftest_rejects_incomplete_output(self):
        import contextlib
        import io
        from tools.selftest import CHECKS, verify
        lines = ["PASS " + check for check in CHECKS]
        with contextlib.redirect_stdout(io.StringIO()):
            verify(lines + ["Self-test complete"])
            with self.assertRaises(RuntimeError):
                verify(lines)
            with self.assertRaises(RuntimeError):
                verify(lines[1:] + ["Self-test complete"])
