"""The loader finds the places of the engine in a library that was built again. Needs MinGW-w64, iced-x86 and numpy."""

import random
import runpy
import struct
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools/gtmap"))
from library import Library, engine_find  # noqa: E402

GTMAP = runpy.run_path(str(ROOT / "tools/gtmap/__main__.py"))
DISP, START, write = GTMAP["DISP"], GTMAP["START"], GTMAP["write"]


def source(health, armour, *, extra):
	"""Forty functions that all differ. extra: what a new version of a game brings, and what it leaves out."""
	dice, out = random.Random(1), ["#define AT( o ) ( *(int*)( (char*)p + ( o ) ) )", "int g( int );"]
	if extra:
		out.append("__declspec( dllexport ) int added( char* p, int a ) { return g( a * 31 ) ^ AT( 0x88 ); }")
	for i in range(40):
		steps = []
		for _ in range(14):
			n, at = dice.randrange(2, 30), dice.randrange(8, 60) * 4
			step = ("a ^= AT( {at} );", "a = g( a + {n} );", "if ( a > {n} ) a -= AT( {at} );", "AT( {at} ) = a * {n};", "while ( a & {n} ) a = g( a >> 1 );")
			steps.append(dice.choice(step).format(n=n, at=at))
		if i % 8 == 3:
			steps.insert(7, f"AT( {health} ) -= g( a );")
		if i in (5, 6):  # the new version contradicts itself
			steps.insert(7, f"a += AT( {armour + 64 * (extra and i == 6)} );")
		if i != 20 or not extra:
			steps.insert(3, "a += AT( 0x3000 );" if i == 20 else "")
			out.append(f"__declspec( dllexport ) int f{i}( char* p, int a ) {{ {' '.join(steps)} return a; }}")
	return "\n".join([*out, "__declspec( dllexport ) int g( int a ) { return a * 7 + 1; }"])


def compiled(folder, stamp, *numbers, extra):
	folder.mkdir()
	(folder / "a.c").write_text(source(*numbers, extra=extra))
	file = folder / "adv_game.codelib"
	command = ["x86_64-w64-mingw32-gcc", "-O2", "-fno-inline", "-shared", "-nostdlib", "-Wl,--entry=0", "-o", file, folder / "a.c"]
	subprocess.run(command, check=True, capture_output=True)
	raw = bytearray(file.read_bytes())
	struct.pack_into("<I", raw, struct.unpack_from("<I", raw, 60)[0] + 8, stamp)
	file.write_bytes(raw)
	return folder


def users(lib, offset):
	"""(function, instruction in it) of each use of a field"""
	return [
		(f, k)
		for f, (first, count) in enumerate(lib.functions)
		for k in range(count)
		if lib.all["disp_size"][first + k] == 4
		and offset == struct.unpack_from("<i", lib.image, int(lib.all["place"][first + k]) + int(lib.all["disp"][first + k]))[0]
	]


class Locate(unittest.TestCase):
	@classmethod
	def setUpClass(cls):
		cls.folder = tempfile.TemporaryDirectory()
		base = Path(cls.folder.name)
		cls.old = compiled(base / "old", 1, 0x1234, 0x2000, extra=False)
		cls.new = compiled(base / "new", 2, 0x1254, 0x2000, extra=True)
		lib, cls.lib = Library(cls.old / "adv_game.codelib"), Library(cls.new / "adv_game.codelib")
		uses = {name: users(lib, at) for name, at in {"health": 0x1234, "armour": 0x2000, "gone": 0x3000}.items()}
		functions = sorted({f for found in uses.values() for f, _ in found})
		tokens = [(0, lib.tokens(f).tobytes()) for f in functions]
		places = [
			(name, {"health": 0x1234, "armour": 0x2000, "gone": 0x3000}[name], [(functions.index(f), DISP, at, 0) for f, at in found])
			for name, found in uses.items()
		]
		cls.first = uses["health"][0][0]
		places.append(("attack", int(lib.all["place"][lib.functions["first"][cls.first]]), [(functions.index(cls.first), START, 0, 0)]))
		cls.map = write([(lib.name, lib.stamp, len(lib.image))], tokens, places)

	@classmethod
	def tearDownClass(cls):
		cls.folder.cleanup()

	def test_same_build(self):
		found = engine_find(self.map, self.old)
		self.assertTrue(all(value == reference for reference, value, *_ in found.values()), found)

	def test_new_build(self):
		found = engine_find(self.map, self.new)
		self.assertEqual(found["health"][1], 0x1254)
		self.assertGreaterEqual(found["health"][2], 5)
		self.assertIsNone(found["gone"][1], "its only function is not there")
		self.assertIsNone(found["armour"][1], "one function says this, one says that")
		starts = {int(self.lib.all["place"][self.lib.functions["first"][f]]) for f, _ in users(self.lib, 0x1254)}
		self.assertIn(found["attack"][1], starts)
		self.assertNotEqual(found["attack"][1], found["attack"][0])

	def test_damaged_library(self):
		"""Any file may be there: the loader must say "not found" and go on."""
		whole, dice = (self.new / "adv_game.codelib").read_bytes(), random.Random(2)
		for turn in range(60):
			raw = bytearray(whole[: dice.randrange(len(whole))] if turn % 2 else whole)
			for _ in range(turn * 4):
				raw and raw.__setitem__(dice.randrange(min(len(raw), 1024 if turn % 3 else len(raw))), dice.randrange(256))
			with tempfile.TemporaryDirectory() as folder:
				Path(folder, "adv_game.codelib").write_bytes(raw)
				try:
					engine_find(self.map, folder)
				except SystemExit as error:
					self.assertIn("error", str(error))

	def test_damaged_map(self):
		for size in range(0, len(self.map), 97):
			with self.subTest(size=size):
				self.assertRaises(SystemExit, engine_find, self.map[:size], self.new)


if __name__ == "__main__":
	unittest.main()
