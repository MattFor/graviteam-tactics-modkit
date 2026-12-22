"""Checks gtdata and gtre on files made here. It needs no game. Usage: python3 -m unittest discover -s tests"""

import os
import struct
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parent.parent / "tools"


def run(tool, *args, **env):
	done = subprocess.run([sys.executable, TOOLS / tool, *args], capture_output=True, text=True, env={**os.environ, **env}, check=False)
	return done.stdout + done.stderr


def name(text):
	return text.encode().ljust(0x20, b"\0")


class Tools(unittest.TestCase):
	def setUp(self):
		folder = tempfile.TemporaryDirectory()
		self.addCleanup(folder.cleanup)
		self.tmp = Path(folder.name)

	def test_pack(self):
		tmp = self.tmp

		# one file "hello" of type "text" at 0x20, the table after it
		entry = struct.pack("<IIQQ", 9, 0, 0x20, 5).ljust(0x20, b"\0") + name("greeting") + name("text") + name("loc_def")
		pack = (b"AZP3" + struct.pack("<I", 1)).ljust(0x10, b"\0") + struct.pack("<Q", 0xC0).ljust(0x10, b"\0")
		(tmp / "demo.flatdata").write_bytes(pack + b"hello".ljust(0x20, b"\0") + entry)
		assert run("gtdata", "ls", tmp / "demo.flatdata").split() == ["5", "text", "loc_def", "greeting"]
		run("gtdata", "unpack", tmp / "demo.flatdata", tmp / "out")
		assert (tmp / "out/text/greeting").read_bytes() == b"hello"

	def test_pack_stays_in_the_folder(self):
		tmp = self.tmp
		for n, kind in enumerate(["../../escaped", "..", str(tmp / "abs")[-31:], "C:\\x"]):
			entry = struct.pack("<IIQQ", 9, 0, 0x20, 5).ljust(0x20, b"\0") + name("greeting") + name(kind) + name("loc_def")
			pack = (b"AZP3" + struct.pack("<I", 1)).ljust(0x10, b"\0") + struct.pack("<Q", 0xC0).ljust(0x10, b"\0")
			(tmp / "bad.flatdata").write_bytes(pack + b"hello".ljust(0x20, b"\0") + entry)
			out = tmp / "a" / str(n) / "out"
			run("gtdata", "unpack", tmp / "bad.flatdata", out)
			assert [p for p in tmp.rglob("greeting") if not p.is_relative_to(tmp / "a")] == []
			assert len([p for p in out.rglob("greeting") if p.parent.parent == out]) == 1

	def test_config(self):
		tmp = self.tmp
		# one section "main" with the float value speed = 1.5
		section = name("main") + struct.pack("<9I", 0, 1, 1, 0xC0, 0x100, 0, 0, 0, 0).ljust(0x60, b"\0")
		field = struct.pack("<f", 1.5).ljust(0x20, b"\0") + name("speed")
		head = (b"AZCF" + struct.pack("<II", 1, 0x40)).ljust(0x20, b"\0") + name("demo")
		(tmp / "demo.cfgpack").write_bytes(head + section + b"f".ljust(0x40, b"\0") + field)
		assert run("gtdata", "config", tmp / "demo.cfgpack") == "// demo\nmain  // 1 items, columns 'f'\n  speed = 1.5;\n"
		assert "does not start with AZCF" in run("gtdata", "config", TOOLS / "gtdata")

	def test_sandbox(self):
		game, copy = self.tmp / "game", self.tmp / "copy"
		for file in ("starter_x64.exe", "data/big.flatdata", "data/paths.cfgpack", "users/profiles/cloud/user.tcsprofile", "out/common_engine.log"):
			(game / file).parent.mkdir(parents=True, exist_ok=True)
			(game / file).write_text(file)
		run("gtctl", "sandbox", copy, GT_GAME_DIR=str(game))
		assert (copy / "data/big.flatdata").samefile(game / "data/big.flatdata")
		for file in ("data/paths.cfgpack", "users/profiles/cloud/user.tcsprofile", "out/common_engine.log"):
			assert (copy / file).read_text() == file
			assert not (copy / file).samefile(game / file)
		assert "sandbox only" in run("gtctl", "run", "--menu", GT_GAME_DIR=str(game), XDG_RUNTIME_DIR=str(self.tmp))
		assert "exists" in run("gtctl", "sandbox", copy, GT_GAME_DIR=str(game))

	def test_listing(self):
		tmp = self.tmp
		listing = "// FUN rva 1000 one size 3\nint one(void)\n{\n  return 1;\n}\n// FUN rva 2000 two size 3\nint two(void)\n{\n  return 2;\n}\n"
		(tmp / "demo.codelib.c").write_text(listing)
		assert run("gtre", "fn", "demo", "0x2000", GT_RE_DIR=str(tmp)).split("\n")[:2] == ["// FUN rva 2000 two size 3", "int two(void)"]
		assert run("gtre", "fn", "demo", "/return 1", GT_RE_DIR=str(tmp)).startswith("FUN rva 1000 one")
		assert run("gtre", "fn", "demo", "@8", GT_RE_DIR=str(tmp)).startswith("// FUN rva 2000")
		assert "no function starts at 3000" in run("gtre", "fn", "demo", "3000", GT_RE_DIR=str(tmp))
