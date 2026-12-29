#!/usr/bin/env python3
"""Make the map that finds the places of the engine in a new build of the game.

gtmap show FOLDER                    what the map finds in the build in FOLDER (bin/rel/x64), and how sure it is
gtmap move FOLDER                    write the numbers of that build into the header
gtmap build FOLDER [--older FOLDER]  make the map from that build. The header must have its numbers.
                                     --older: prefer code that is the same in these builds. Can be given many times.

A mod with places of its own gives --header, --map and --spec; the names in --spec are those of engine.py.
Run it with: uv run --with iced-x86 --with numpy tools/gtmap
"""

import argparse
import collections
import re
import struct
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

import engine
import numpy as np
from library import LOADER, Library, engine_find
from typed import Typed, is_a

DISP, IMM, START, SITE, SLOT, SAME, TYPE = range(1, 8)  # as in loader/locate.cpp
PLACE = re.compile(r"PLACE\( (\w+), (0x[0-9a-f]+)")  # a mod for two engines can have more numbers behind it
ENOUGH = 5  # functions for each place
Witness = collections.namedtuple("Witness", "place library function at kind add")


def numbers(header):
	return {name: int(value, 16) for name, value in PLACE.findall(Path(header).read_text())}


def hash_of(text):
	h = 0x811C9DC5
	for c in text.encode():
		h = (h ^ c) * 0x01000193 & 0xFFFFFFFF
	return h


def understand(lib, places):
	"""Which object each instruction works on. The places that are known already say what the fields point to."""
	tables, seen = {}, set()
	for at, (whole, offset) in lib.class_tables().items():
		name = whole.split("@")[0]
		if name == "h_colobj" and "i_" in whole:
			tables[at] = "body"
		elif offset == 0 and name not in seen and (name.startswith(("i_", "h_mes_")) or name in ("h_text", "h_message")):
			tables[at] = name
		seen.add(name)
	return Typed(
		lib,
		pointee={(c, places.get(n, n)): t for (c, n), t in engine.POINTEE.items() if n in places or isinstance(n, int)},
		returns={(engine.class_of(n), places[n]): c for n, c in engine.RETURNS.items() if n in places},
		outputs={(engine.class_of(n), places[n]): o for n, o in engine.OUTPUTS.items() if n in places},
		params={places[n]: a for n, a in engine.PARAMS.items() if n in places and engine.ADDRESS.get(n) == lib.name},
		slots={(engine.class_of(n), places[n]): a for n, a in engine.PARAMS.items() if n in places and n not in engine.ADDRESS},
		sizes={c: places[n] for n, c in engine.SIZES.items() if n in places},
		tables=tables,
	).run()


def field_witnesses(lib, typed, places):
	fields, sizes = collections.defaultdict(list), collections.defaultdict(list)
	for name, value in places.items():
		cls = engine.SIZES.get(name) or engine.class_of(name)
		if cls and name not in engine.ADDRESS:
			(sizes if name in engine.SIZES else fields)[value].append((name, cls))
	out, uses = [], collections.defaultdict(lambda: collections.defaultdict(list))  # class -> offset -> (function, instruction)
	for function, at, cls, offset, size, bias in typed.uses:
		if offset is None:
			value, where, exact = size
			out += [Witness(n, lib.name, function, where, IMM if exact else SAME, 0) for n, c in sizes.get(value, ()) if is_a(cls, c)]
		elif bias == 0:
			uses[cls][offset].append((function, at))
			out += [Witness(n, lib.name, function, at, DISP, 0) for n, c in fields.get(offset, ()) if is_a(cls, c)]
	# A field that few functions use also gets the fields around it: when all of them moved by one distance, it did too.
	direct = collections.defaultdict(set)
	for w in out:
		direct[w.place].add(w.function)
	for value, names in fields.items():
		for name, cls in names:
			if len(direct[name]) >= 3 or cls.startswith("vt:"):
				continue
			near = collections.defaultdict(list)
			for c, offsets in uses.items():
				if is_a(c, cls):
					for offset, where in offsets.items():
						near[offset] += where
			around = sorted((o for o in near if 0 < o < value), reverse=True)[:3] + sorted(o for o in near if o > value)[:3]
			out += [Witness(name, lib.name, f, at, DISP, value - o) for o in around for f, at in near[o][:4]]
	return out


def address_witnesses(lib, typed, places):
	"""Also returns the places in this library, with those of the class tables that the slots need."""
	here = {places[n]: n for n, where in engine.ADDRESS.items() if where == lib.name and n in places and n not in engine.SITES}
	sites = {places[n]: n for n in engine.SITES if engine.ADDRESS[n] == lib.name and n in places}
	out = []
	for cls, (_, table, _) in typed.classes.items():
		slots = {n: v for n, v in places.items() if engine.class_of(n) == "vt:" + cls or (engine.class_of(n) == "vt:unit" and cls in ("i_techn", "i_human"))}
		if not table or not slots:
			continue
		name = here.setdefault(table, "vt." + cls)
		functions = [lib.start.get(lib.pointer(table + 8 * s)) for s in range(300)]
		for slot, offset in slots.items():
			# the function in the slot, or one beside it
			for d in range(-4, 5):
				s = offset // 8 + d
				if 0 <= s < len(functions) and functions[s] is not None and functions.count(functions[s]) == 1:
					out.append(Witness(slot, lib.name, functions[s], name, SLOT, -d * 8))
	counts = lib.functions["count"]
	function = np.repeat(np.arange(len(counts)), counts)
	first = lib.functions["first"]
	for k in np.flatnonzero(lib.all["relative"] | np.isin(lib.all["place"], list(sites))):
		i, f = lib.all[k], int(function[k])
		at = int(k - first[f])
		if int(i["place"]) in sites:
			out.append(Witness(sites[int(i["place"])], lib.name, f, at, SITE, 0))
		kind, where, size = (DISP, i["disp"], i["disp_size"]) if i["relative"] == 1 else (IMM, i["imm"], i["imm_size"])
		if i["relative"] and size == 4:
			target = int(i["place"]) + int(i["size"]) + struct.unpack_from("<i", lib.image, int(i["place"]) + int(where))[0]
			if target in here:
				out.append(Witness(here[target], lib.name, f, at, kind, 0))
	out += [Witness(n, lib.name, lib.start[p], 0, START, 0) for p, n in here.items() if p in lib.start]
	return out, here | sites


def gather(path, places, older):
	"""Everything that the code of one library says about the places."""
	lib = Library(path)
	typed = understand(lib, places)
	found, here = address_witnesses(lib, typed, places)
	found += field_witnesses(lib, typed, places)
	# only functions that no other one is like
	wanted = sorted({w.function for w in found if lib.functions["count"][w.function] >= 8})
	alone = lib.find([lib.tokens(f) for f in wanted])
	tokens = {f: lib.tokens(f) for f, (same, _, second) in zip(wanted, alone, strict=True) if f == same and second < 0.85}
	steady = dict.fromkeys(tokens, 1.0)
	for folder in older:
		if (folder / path.name).exists():
			matches = Library(folder / path.name).find(list(tokens.values()))
			for f, (_, like, second) in zip(tokens, matches, strict=True):
				steady[f] = min(steady[f], like if second < like - 0.05 else 0)
	types = {here[at]: hash_of(".?AV" + cls) for at, (cls, offset) in lib.class_tables().items() if at in here and offset == 0}
	return (
		(lib.name, lib.stamp, len(lib.image)),
		[w for w in found if w.function in tokens],
		{(lib.name, f): t.tobytes() for f, t in tokens.items()},
		{(lib.name, f): s for f, s in steady.items()},
		{n: at for at, n in here.items()},
		types,
	)


def pick(witnesses, tokens, steady):
	"""The fewest tokens that give each place enough functions, those first that stayed the same in the older builds."""
	by, need = collections.defaultdict(set), collections.defaultdict(set)
	for w in witnesses:
		by[w.library, w.function].add(w.place)
		need[w.place].add((w.library, w.function))
	need = {n: min(ENOUGH, len(fs)) for n, fs in need.items()}
	chosen = set()
	while any(need.values()):
		best = max((f for f in by if f not in chosen), key=lambda f: sum(need[n] > 0 for n in by[f]) * (0.02 + steady[f] ** 2) / (150 + len(tokens[f]) / 2))
		chosen.add(best)
		for n in by[best]:
			need[n] = max(0, need[n] - 1)
	return sorted(chosen)


def write(libraries, functions, places):
	"""The bytes of a map. functions: (library number, tokens as bytes); places: (name, number, [(function, kind, at, add)])."""
	fs, ts, ps, ws = b"", b"", b"", b""
	for library, tokens in functions:
		fs += struct.pack("<III", len(ts) // 2, len(tokens) // 2, library)
		ts += tokens
	for name, number, witnesses in places:
		ps += struct.pack("<32sIII", name.encode(), number, len(ws) // 12, len(witnesses))
		ws += b"".join(struct.pack("<HHIi", *w) for w in witnesses)
	ls = b"".join(struct.pack("<16sII", name.encode(), stamp, size) for name, stamp, size in libraries)
	return struct.pack("<8s5I4x", b"GTMAP1", len(libraries), len(functions), len(places), len(ws) // 12, len(ts) // 2) + ls + fs + ps + ws + ts


def build(args):
	wanted = numbers(args.header)
	places = {**numbers(LOADER / "build.h"), **wanted}
	libraries, witnesses, tokens, steady, address, types = [], [], {}, {}, {}, {}
	paths = [args.folder / f"{name}.codelib" for name in engine.LIBRARIES]
	with ProcessPoolExecutor() as pool:
		for lib, ws, ts, st, here, ty in pool.map(gather, paths, [places] * len(paths), [args.older] * len(paths)):
			types |= {n: (len(libraries), h) for n, h in ty.items()}
			libraries.append(lib)
			witnesses += ws
			tokens |= ts
			steady |= st
			address |= here
	# a slot is worth nothing without the place of its table, which has no line in the header
	tables = {w.place for w in witnesses if w.kind != SLOT} | set(types)
	witnesses = [w for w in witnesses if w.kind != SLOT or w.at in tables]
	slots = {w.at for w in witnesses if w.kind == SLOT and w.place in wanted}
	witnesses = [w for w in witnesses if w.place in wanted or w.place in slots]
	chosen = pick(witnesses, tokens, steady)
	number = {f: i for i, f in enumerate(chosen)}
	names = sorted(slots | set(wanted), key=lambda n: (n not in slots, n))  # the tables first: a slot is asked after its table
	order = {n: i for i, n in enumerate(names)}
	by = collections.defaultdict(list)
	for w in witnesses:
		if (w.library, w.function) in number:
			by[w.place, number[w.library, w.function]].append(w)
	said = collections.defaultdict(list)
	for (name, function), ws in sorted(by.items()):
		for w in ws[:: max(1, len(ws) // 3)][:3]:
			said[name].append((function, w.kind, order[w.at] if w.kind == SLOT else w.at, w.add))
	for name, (library, h) in types.items():
		if name in order:
			said[name] += [(library, TYPE, h, 0)] * 2
	index = {lib[0]: i for i, lib in enumerate(libraries)}
	data = write(libraries, [(index[f[0]], tokens[f]) for f in chosen], [(n, address.get(n, wanted.get(n)), said[n]) for n in names])
	args.map.write_bytes(data)
	print(f"{args.map}: {len(data)} bytes, {len(chosen)} functions, {len(names)} places")
	if silent := [n for n in names if not said[n]]:
		print("no code says where these are:", *silent)


def show(args):
	for name, (reference, value, votes, against) in engine_find(args.map.read_bytes(), args.folder).items():
		print(f"{name:32} {reference:#10x} {'not found' if value is None else hex(value):>10} {votes:3}:{against}")


def move(args):
	found = engine_find(args.map.read_bytes(), args.folder)
	lost = [n for n in numbers(args.header) if n not in found or found[n][1] is None]
	if lost:
		raise SystemExit("not found, so nothing is written: " + " ".join(lost))

	def line(m):
		value = found[m[1]][1]
		return m[0] if value == int(m[2], 16) else f"PLACE( {m[1]}, {value:#x}"

	args.header.write_text(PLACE.sub(line, args.header.read_text()))


def main():
	parser = argparse.ArgumentParser(prog="gtmap", description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
	parser.add_argument("verb", choices=("show", "move", "build"))
	parser.add_argument("folder", type=Path)
	parser.add_argument("--older", type=Path, action="append", default=[])
	parser.add_argument("--header", type=Path, default=LOADER / "build.h")
	parser.add_argument("--map", type=Path, default=LOADER / "engine.map")
	parser.add_argument("--spec", type=Path)
	args = parser.parse_args()
	if args.spec:
		engine.extend(args.spec)
	{"show": show, "move": move, "build": build}[args.verb](args)


if __name__ == "__main__":
	main()
