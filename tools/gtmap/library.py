"""The code of an engine library as the loader sees it: loader/code.cpp and loader/locate.cpp through core.cpp."""

import ctypes
import os
import re
import struct
import subprocess
from pathlib import Path

import numpy as np

HERE = Path(__file__).resolve().parent
LOADER = HERE.parent.parent / "loader"
WORK = Path(os.environ.get("GT_RE_DIR") or Path(os.environ.get("XDG_CACHE_HOME") or Path.home() / ".cache", "graviteam-tactics-modkit"))
INSTRUCTION = np.dtype(
	[("place", "<u4"), ("token", "<u2"), ("size", "u1"), ("disp", "u1"), ("disp_size", "u1"), ("imm", "u1"), ("imm_size", "u1"), ("relative", "u1")]
)
FUNCTION = np.dtype([("first", "<u4"), ("count", "<u4")])


def core():
	sources = [HERE / "core.cpp", LOADER / "code.cpp", LOADER / "locate.cpp"]
	out = WORK / "gtmap.so"
	if not out.exists() or out.stat().st_mtime < max(p.stat().st_mtime for p in [*sources, LOADER / "code.h", LOADER / "locate.h"]):
		WORK.mkdir(parents=True, exist_ok=True)
		new = WORK / f"gtmap-{os.getpid()}.so"
		subprocess.run(["g++", "-std=c++20", "-O2", "-shared", "-fPIC", "-o", new, *sources], check=True)
		new.replace(out)
	c = ctypes.CDLL(str(out))
	c.lib_open.restype = ctypes.c_void_p
	c.lib_open.argtypes = [ctypes.c_char_p, ctypes.c_size_t]
	for f in (c.lib_image, c.lib_all, c.lib_functions):
		f.restype = ctypes.c_size_t
		f.argtypes = [ctypes.c_void_p, ctypes.c_void_p]
	c.lib_find.restype = None
	c.engine_find.restype = ctypes.c_char_p
	c.engine_find.argtypes = [ctypes.c_char_p, ctypes.c_size_t, ctypes.c_char_p]
	return c


C = core()


def u32(data, at):
	return struct.unpack_from("<I", data, at)[0]


def u64(data, at):
	return struct.unpack_from("<Q", data, at)[0]


def engine_find(map_bytes, folder):
	"""name -> (number in the map, number in the build in folder or None, votes, votes against)"""
	text = C.engine_find(map_bytes, len(map_bytes), str(folder).encode()).decode()
	if text.startswith("error"):
		raise SystemExit(f"{folder}: {text}")
	out = {}
	for line in text.splitlines():
		name, reference, value, found, votes, against = line.split()
		out[name] = (int(reference), int(value) if int(found) else None, int(votes), int(against))
	return out


class Library:
	def __init__(self, path):
		raw = Path(path).read_bytes()
		self.name = Path(path).stem
		pe = u32(raw, 0x3C)
		self.stamp, self.base = u32(raw, pe + 8), u64(raw, pe + 24 + 24)
		self.sections = {}
		first = pe + 24 + (u32(raw, pe + 20) & 0xFFFF)
		for s in range(first, first + (u32(raw, pe + 6) & 0xFFFF) * 40, 40):
			size, place = struct.unpack_from("<2I", raw, s + 8)
			self.sections[raw[s : s + 8].rstrip(b"\0").decode()] = (place, size)
		self.handle = ctypes.c_void_p(C.lib_open(raw, len(raw)))
		if not self.handle:
			raise SystemExit(f"{path} is no 64-bit library")
		self.image = self._take(C.lib_image, 1)
		self.all = np.frombuffer(self._take(C.lib_all, INSTRUCTION.itemsize), INSTRUCTION)
		self.functions = np.frombuffer(self._take(C.lib_functions, FUNCTION.itemsize), FUNCTION)
		self.start = {int(self.all["place"][first]): i for i, (first, count) in enumerate(self.functions) if count}

	def _take(self, function, size):
		at = ctypes.c_void_p()
		count = function(self.handle, ctypes.byref(at))
		return ctypes.string_at(at, count * size)

	def pointer(self, at):
		"""A pointer in the image as an offset in it."""
		return u64(self.image, at) - self.base

	def text(self, at):
		end = self.image.find(b"\0", at, at + 80)
		return self.image[at:end].decode("latin1") if end > 0 else ""

	def tokens(self, function):
		first, count = self.functions[function]
		return self.all["token"][first : first + count]

	def find(self, wanted):
		"""The function that is most like each list of tokens: (number or -1, likeness, likeness of the next one)."""
		wanted = [np.ascontiguousarray(t, "<u2") for t in wanted]
		n = len(wanted)
		at = (ctypes.c_void_p * n)(*[t.ctypes.data for t in wanted])
		sizes = np.array([len(t) for t in wanted], "<u4")
		out = np.zeros(n, "<i4"), np.zeros(n, "<f4"), np.zeros(n, "<f4")
		C.lib_find(self.handle, at, sizes.ctypes.data_as(ctypes.c_void_p), n, *[x.ctypes.data_as(ctypes.c_void_p) for x in out])
		return list(zip(*(x.tolist() for x in out), strict=True))

	def class_tables(self):
		"""Place of each table of virtual functions -> (class, offset of the base in the object), from the compiler's type information."""
		at, size = self.sections[".rdata"]
		names = {m.start() - 16: m[0][4:-1].decode("latin1") for m in re.finditer(rb"\.\?A[VU][^\0]{2,200}\0", self.image)}
		out = {}
		for locator in range(at, at + size - 24, 4):
			if u32(self.image, locator) != 1 or u32(self.image, locator + 20) != locator or u32(self.image, locator + 12) not in names:
				continue
			pointer = struct.pack("<Q", self.base + locator)
			p = self.image.find(pointer, at, at + size)
			while p >= 0:
				if p % 8 == 0:
					out[p + 8] = (names[u32(self.image, locator + 12)], u32(self.image, locator + 4))
				p = self.image.find(pointer, p + 8, at + size)
		return out
