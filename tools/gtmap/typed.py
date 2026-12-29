"""Finds which object each instruction of an engine library works on, from the class names the engine registers itself."""

import collections
import re
import struct

import iced_x86 as ix
from engine import PARENT
from library import u64

R, M, OP, FC = ix.Register, ix.Mnemonic, ix.OpKind, ix.FlowControl
GPR = {}
for i, names in enumerate(
	['RAX EAX AX AL', 'RCX ECX CX CL', 'RDX EDX DX DL', 'RBX EBX BX BL', 'RSP ESP SP SPL', 'RBP EBP BP BPL', 'RSI ESI SI SIL', 'RDI EDI DI DIL']
):
	for n in names.split():
		GPR[getattr(R, n)] = i
for i in range(8, 16):
	for s in ('', 'D', 'W', 'L'):
		GPR[getattr(R, f'R{i}{s}')] = i
FULL = {getattr(R, n): i for i, n in enumerate(['RAX', 'RCX', 'RDX', 'RBX', 'RSP', 'RBP', 'RSI', 'RDI', 'R8', 'R9', 'R10', 'R11', 'R12', 'R13', 'R14', 'R15'])}
IMM = {OP.IMMEDIATE8, OP.IMMEDIATE32, OP.IMMEDIATE8TO32, OP.IMMEDIATE8TO64, OP.IMMEDIATE32TO64, OP.IMMEDIATE16, OP.IMMEDIATE64, OP.IMMEDIATE8TO16}
VOLATILE = (0, 1, 2, 8, 9, 10, 11)
ARG = (1, 2, 8, 9)
NULL = ('null', 0)  # agrees with every type
PLAIN = ('null', 'size', 'rdata', 'code', 'data', 'frame', 'const')  # no object


def chain(c):
	out = [c]
	while c in PARENT:
		c = PARENT[c]
		out.append(c)
	if out[-1].startswith('i_'):
		out.append('object')
	if out[-1].startswith('h_mes_'):
		out.append('h_message')
	return out


def is_a(c, base):
	if c.startswith('vt:') or base.startswith('vt:'):
		return c[:3] == base[:3] == 'vt:' and base[3:] in chain(c[3:])
	return base in chain(c)


def meet(a, b):
	if a == b or b == NULL:
		return a
	if a == NULL:
		return b
	if not a or not b or a[1] != b[1]:
		return None
	va, vb = a[0].startswith('vt:'), b[0].startswith('vt:')
	if va != vb or '*' in a[0] + b[0] or a[0] in PLAIN or b[0] in PLAIN:
		return None
	ca, cb = (a[0][3:], b[0][3:]) if va else (a[0], b[0])
	cb = chain(cb)
	for c in chain(ca):
		if c in cb:
			return ('vt:' + c if va else c, a[1])
	return None


class Typed:
	"""pointee: (class, offset) -> class there; returns: (class, slot) -> class; params: function place -> {argument: class}"""

	def __init__(self, lib, pointee, returns, params, slots, sizes, tables, outputs):
		self.slots = slots  # the same for virtual functions: (class, slot) -> {argument: class}
		self.outputs = outputs  # (class, slot) -> (register, offset, class): what a function writes for its caller
		self.lib = lib
		self.pointee, self.vreturns, self.sizes = pointee, returns, sizes
		self.reach = collections.defaultdict(dict)  # function -> {argument: type}
		self.ret = {}
		self.handlers = {}
		self.learnt = set()
		self.reret = False
		self.dirty = set()
		self.globals = {}
		self.classes = {}  # name -> (size, vtable)
		self.vtables = {}  # place -> name
		self.uses = []
		self.ops = {}
		self.create = {}  # function -> the class that it makes
		for place, args in ((p, a) for p, a in params.items() if p in lib.start):
			for a, c in args.items():
				self.reach[lib.start[place]][ARG[a]] = (c, 0)
		self.links()
		self.factories()
		for place, c in tables.items():
			self.own(c, place)

	def own(self, c, place):
		"""Each function of a class table works on that class."""
		self.classes[c] = [(self.classes.get(c) or [0])[0], place, None]
		self.vtables[place] = c
		for s in range(self.table(place)):
			fn = self.lib.start.get(u64(self.lib.image, place + s * 8) - self.lib.base)
			if fn is not None:
				self.offer(fn, 1, (c, 0))
				for a, other in self.slots.get(('vt:' + c, s * 8), {}).items():
					self.offer(fn, ARG[a], (other, 0))

	def links(self):
		va, n = self.lib.sections['.data']
		for at in range(va, va + n - 0x30, 8):
			c, _i, slot = struct.unpack_from('<3Q', self.lib.image, at)
			c, slot = c - self.lib.base, slot - self.lib.base
			if 0 < c < len(self.lib.image) and va <= slot < va + n and self.lib.image[c : c + 2] == b'i_':
				self.globals[slot] = self.lib.text(c)

	def decode(self, f):
		if f in self.ops:
			return self.ops[f]
		a, n = map(int, self.lib.functions[f])
		out = []
		img = self.lib.image
		for k in range(a, a + n):
			p = int(self.lib.all['place'][k])
			out.append(next(iter(ix.Decoder(64, img[p : p + int(self.lib.all['size'][k])], ip=p))))
		self.ops[f] = out
		return out

	def factories(self):
		for f in range(len(self.lib.functions)):
			if self.lib.functions['count'][f] > 40:
				continue
			fn = text = None
			for x in self.decode(f):
				if x.mnemonic == M.LEA and x.is_ip_rel_memory_operand:
					t = x.ip_rel_memory_address
					if x.op0_register == R.R8 and t in self.lib.start:
						fn = t
					if x.op0_register == R.RDX and self.lib.image[t : t + 2] == b'i_':
						text = self.lib.text(t)
			if fn and text and text not in self.classes:
				size = [x.immediate(1) for x in self.decode(self.lib.start[fn])[:12] if x.mnemonic == M.MOV and x.op1_kind in IMM and x.op0_register == R.ECX]
				self.classes[text] = [size[0] if size else 0, None, fn]
				self.create[self.lib.start[fn]] = text

	def blocks(self, f):
		ops = self.decode(f)
		index = {x.ip: i for i, x in enumerate(ops)}
		starts = {0}
		for i, x in enumerate(ops):
			fc = x.flow_control
			if fc in (FC.CONDITIONAL_BRANCH, FC.UNCONDITIONAL_BRANCH) and x.near_branch_target in index:
				starts.add(index[x.near_branch_target])
			if fc not in (FC.NEXT, FC.CALL, FC.INDIRECT_CALL):
				starts.add(i + 1)
		starts = sorted(s for s in starts if s < len(ops))
		succ, pred_indirect = {}, []
		for s, e in zip(starts, [*starts[1:], len(ops)], strict=False):
			x = ops[e - 1]
			fc = x.flow_control
			to = []
			if fc in (FC.CONDITIONAL_BRANCH, FC.UNCONDITIONAL_BRANCH) and x.near_branch_target in index:
				to.append(index[x.near_branch_target])
			if fc in (FC.NEXT, FC.CALL, FC.INDIRECT_CALL, FC.CONDITIONAL_BRANCH) and e < len(ops):
				to.append(e)
			if fc == FC.INDIRECT_BRANCH:
				pred_indirect.append(s)
			succ[s] = (e, to)
		has = {t for e, to in succ.values() for t in to} | {0}
		orphans = [s for s in starts if s not in has]
		for s in pred_indirect:
			succ[s][1].extend(orphans)
		return ops, succ

	def step(self, f, i, x, st, use):
		"""Changes the state by one instruction; use( instruction, class, offset, access ) hears of each typed operand."""
		lib = self.lib
		m = x.mnemonic
		mem = None
		k0, k1 = x.op0_kind, x.op1_kind
		if OP.MEMORY in (k0, k1, x.op2_kind if x.op_count > 2 else k0):
			d = x.memory_displacement
			d = d - (1 << 64) if d >> 63 else d
			b, n = st.get(FULL.get(x.memory_base)), st.get(FULL.get(x.memory_index))
			if x.is_ip_rel_memory_operand:
				mem = ('global', x.ip_rel_memory_address)
			elif b and b[0] == 'frame':
				mem = ('stack', b[1] + d) if x.memory_index == R.NONE else None
			else:
				t = b if b and b[0] not in PLAIN else n if n and n[0] not in PLAIN and x.memory_index_scale == 1 else None
				if t:
					mem = (t[0], t[1] + d)
					if use:
						use(f, i, t[0], t[1] + d, d, t[1])
					if use and t is b and x.memory_index != R.NONE:
						v, at, exact = n[1] if n and n[0] == 'size' else (1, i, False)
						use(f, i, t[0], None, (v * x.memory_index_scale, at, exact and x.memory_index_scale == 1), None)
		if m == M.PUSH:
			sp = st[4][1] - 8 if 4 in st else 0
			st[4] = ('frame', sp)
			v = st.get(FULL.get(x.op0_register)) if k0 == OP.REGISTER else None
			if v:
				st['s', sp] = v
			else:
				st.pop(('s', sp), None)
			return
		if m == M.POP:
			if 4 in st:
				v = st.get(('s', st[4][1]))
				st[4] = ('frame', st[4][1] + 8)
				if v:
					st[FULL[x.op0_register]] = v
				else:
					st.pop(FULL.get(x.op0_register), None)
			return
		if m in (M.SUB, M.ADD) and k0 == OP.REGISTER and st.get(FULL.get(x.op0_register), ' ')[0] == 'frame':
			r = FULL[x.op0_register]
			o = st.get(FULL.get(x.op1_register)) if k1 == OP.REGISTER else None
			v = x.immediate(1) if k1 in IMM else o[1] if o and o[0] == 'const' else None
			if v is None:
				st.pop(r)
			else:
				v = v - (1 << 64) if v >> 63 else v
				st[r] = ('frame', st[r][1] + (v if m == M.ADD else -v))
			return

		def loaded():
			if not mem:
				return None
			if mem[0] == 'global':
				c = self.globals.get(mem[1])
				return (c, 0) if c else None
			if mem[0] == 'stack':
				return st.get(('s', mem[1]))
			c, off = mem
			if c.startswith('vt:'):
				return None
			if c.startswith('*'):
				return (c[1:], 0)
			if off == 0 and (c == 'object' or c == 'unit' or c.startswith(('i_', 'h_'))):
				return ('vt:' + c, 0)
			for b in chain(c):
				if (b, off) in self.pointee:
					return (self.pointee[b, off], 0)
			return None

		fc = x.flow_control
		if fc in (FC.CALL, FC.INDIRECT_CALL) or (fc in (FC.UNCONDITIONAL_BRANCH, FC.INDIRECT_BRANCH) and i + 1 == len(self.ops[f])):
			out = None
			to = None
			if x.is_call_near or x.is_jmp_short_or_near:
				to = lib.start.get(x.near_branch_target)
			elif mem and mem[0].startswith('vt:'):
				out = self.vreturns.get(mem)
				if not out:
					for b in chain(mem[0][3:]):
						out = out or self.vreturns.get(('vt:' + b, mem[1]))
				out = (out, 0) if out else None
				v = self.classes.get(mem[0][3:])
				if v and v[1]:
					p = u64(lib.image, v[1] + mem[1]) - lib.base
					to = lib.start.get(p)
			if mem and mem in self.outputs and st.get(self.outputs[mem][0], ' ')[0] == 'frame':
				r, off, c = self.outputs[mem]
				filled = ('s', st[r][1] + off), (c, 0)
			else:
				filled = None
			if to is not None and use:
				for r in ARG:
					t = st.get(r)
					if t:
						self.offer(to, r, t)
			if to is not None:
				out = out or self.ret.get(to)
			if st.get(0, ' ')[0] == 'const' and i + 1 < len(self.ops[f]) and self.ops[f][i + 1].mnemonic == M.SUB and self.ops[f][i + 1].op0_register == R.RSP:
				return  # the check of a large stack
			for r in VOLATILE:
				st.pop(r, None)
			if filled:
				st[filled[0]] = filled[1]
			st[0] = out or (f'?{x.ip:x}', 0)
			if f in self.create and not out:
				st[0] = (self.create[f], 0)  # operator new, then the constructor
			return
		d = FULL.get(x.op0_register) if k0 == OP.REGISTER else None
		if m == M.MOV:
			if k0 == OP.REGISTER and x.op0_register in FULL:
				if k1 == OP.REGISTER:
					v = st.get(FULL.get(x.op1_register))
				elif k1 == OP.MEMORY:
					v = loaded()
				else:
					v = None
				if v:
					st[d] = v
				else:
					st.pop(d, None)
				return
			if k0 == OP.REGISTER and x.op0_register == R.EAX and k1 in IMM:
				st[0] = ('const', x.immediate(1))
				return
			if k0 == OP.MEMORY and k1 == OP.REGISTER and mem:
				v = st.get(FULL.get(x.op1_register))
				c = self.vtables.get(v[1]) if v and v[0] == 'rdata' and mem[1] == 0 else None
				if c and (mem[0][0] == '?' or (mem[0] != c and is_a(c, mem[0]))):  # a constructor: now it is known what it works on
					for r, t in list(st.items()):
						if t[0] == mem[0]:
							st[r] = (c, t[1])
					if mem[0][:4] == '?arg' and use:
						self.offer(f, int(mem[0][4:]), (c, 0))
				if mem[0] == 'global':  # { class, instance, address of the pointer }: the engine fills in the object
					st['g', mem[1]] = v or NULL
					name = st.get(('g', mem[1] - 16))
					name = self.lib.text(name[1]) if name and name[0] == 'rdata' else ''
					if v and re.fullmatch('i_[a-z_0-9]+', name):
						if v[0] == 'data':
							self.globals[v[1]] = name
						elif v[0] not in PLAIN and v[0][0] != '?':
							self.learn(v, name)
				if mem[0] == 'stack':
					if v and v[0] == 'code' and use:
						name = st.get(('s', mem[1] - 8))
						me = self.reach[f].get(1)
						name = self.lib.text(name[1]) if name and name[0] == 'rdata' else ''
						if me and me[1] == 0 and re.fullmatch('[a-z_0-9]{2,30}', name):
							self.handlers[me[0], name] = v[1]
							self.offer(lib.start[v[1]], 1, me)
							self.offer(lib.start[v[1]], 2, ('h_mes_' + name, 0))
					if v:
						st['s', mem[1]] = v
					else:
						st.pop(('s', mem[1]), None)
				elif mem[1] == 0 and v and v[0] == 'rdata' and use and mem[0].startswith('i_'):
					c = self.classes.get(mem[0])
					if c:
						self.newvt[mem[0]].append((f, i, v[1]))
				return
		if m == M.LEA and d is not None:
			v = None
			if x.is_ip_rel_memory_operand:
				t = x.ip_rel_memory_address
				a, n = lib.sections['.rdata']
				b, k = lib.sections['.data']
				v = ('rdata', t) if a <= t < a + n else ('code', t) if t in lib.start else ('data', t) if b <= t < b + k else None
			elif mem and mem[0] == 'stack':
				v = ('frame', mem[1])
			elif mem and mem[0] != 'global':
				v = mem
			b, n = st.get(FULL.get(x.memory_base)), st.get(FULL.get(x.memory_index))
			if (
				not v
				and x.memory_index in FULL
				and x.memory_displacement == 0
				and x.memory_base in (R.NONE, x.memory_index)
				and (n is None or n[0] == 'size' or n[0][0] == '?')
			):
				v = ('size', ((n[1][0] if n and n[0] == 'size' else 1) * (x.memory_index_scale + (x.memory_base != R.NONE)), i, False))
			if v:
				st[d] = v
			else:
				st.pop(d, None)
			return
		if m == M.SHL and k1 in IMM and x.op0_register in FULL:
			t = st.get(d)
			st[d] = ('size', ((t[1][0] if t and t[0] == 'size' else 1) << x.immediate(1), i, False))
			return
		if m == M.XOR and k1 == OP.REGISTER and x.op0_register == x.op1_register and x.op0_register in GPR:
			st[GPR[x.op0_register]] = NULL
			return
		if m == M.IMUL and x.op_count == 3 and x.op2_kind in IMM and x.op0_register in GPR:
			st[GPR[x.op0_register]] = ('size', (x.immediate(2), i, True))
			return
		if m == M.ADD and d is not None:
			t = st.get(d)
			if k1 == OP.REGISTER:
				o = st.get(FULL.get(x.op1_register))
				if o and t and t[0] == 'size':
					t, o = o, t
				if t and t[0] not in PLAIN:
					if o and o[0] == 'size' and use:
						use(f, i, t[0], None, o[1], None)
					st[d] = t
				elif o and o[0] not in PLAIN:
					st[d] = o
				else:
					st.pop(d, None)
				return
			if k1 in IMM:
				v = x.immediate(1)
				v = v - (1 << 64) if v >> 63 else v
				if t and t[0] not in PLAIN:
					if v == self.sizes.get(t[0]):
						if use:
							use(f, i, t[0], None, (v, i, True), None)
					else:
						st[d] = (t[0], t[1] + v)
				else:
					st.pop(d, None)
				return
			if k1 == OP.MEMORY and mem:
				v = loaded()
				if v and v[0] != 'null':
					st[d] = v
				else:
					st.pop(d, None)
				return
		if x.is_jcc_short_or_near:
			return
		if k0 == OP.REGISTER and x.op_count and x.op0_register in GPR:
			g = GPR[x.op0_register]
			if m in (M.CMP, M.TEST, M.PUSH, M.BT) or (x.op_count == 1 and m == M.CALL):
				return
			if 'CMOV' in MN.get(m, ''):
				v = loaded() if k1 == OP.MEMORY else st.get(FULL.get(x.op1_register))
				v = meet(st.get(g), v) if st.get(g) and v else None
				if v:
					st[g] = v
				else:
					st.pop(g, None)
				return
			st.pop(g, None)
		if m in (M.CDQ, M.CQO, M.DIV, M.IDIV, M.MUL) or (m == M.IMUL and x.op_count == 1):
			st.pop(0, None)
			st.pop(2, None)
		if m == M.XCHG and k1 == OP.REGISTER:
			st.pop(GPR.get(x.op1_register), None)

	def learn(self, field, c):
		if self.pointee.setdefault(field, c) == c and field not in self.learnt:
			self.learnt.add(field)
			self.reret = True

	def offer(self, f, r, t):
		if t[0] in PLAIN or t[0][0] == '?':
			return
		had = self.reach[f].get(r, 'no')
		if had == 'no':
			new = t
		elif had is None:
			return
		else:
			new = meet(had, t)
		if new != had:
			self.reach[f][r] = new
			self.dirty.add(f)

	def flow(self, f, use):
		ops, succ = self.blocks(f)
		if not ops:
			return
		entry = {r: t for r, t in self.reach[f].items() if t}
		entry[4] = ('frame', 0)
		for r in ARG:
			entry.setdefault(r, (f'?arg{r}', 0))
		inn = {0: entry}
		work = [0]
		turns = 0
		rets = []
		while work and turns < 40 * len(succ) + 50:
			turns += 1
			s = work.pop()
			st = dict(inn[s])
			e, to = succ[s]
			for i in range(s, e):
				self.step(f, i, ops[i], st, None)
			for t in to:
				if t not in inn:
					inn[t] = dict(st)
					work.append(t)
				else:
					old = inn[t]
					new = {k: v for k, v in ((k, meet(old[k], st[k])) for k in old if k in st) if v}
					if new != old:
						inn[t] = new
						work.append(t)
		for s, st in inn.items():
			now = dict(st)
			e = succ[s][0]
			for i in range(s, e):
				if ops[i].mnemonic == M.RET:
					rets.append(now.get(0))
				self.step(f, i, ops[i], now, use)
		r = None
		if rets:
			r = rets[0]
			for o in rets[1:]:
				r = meet(r, o) if r and o else None
		if r and r[0] not in PLAIN and r[0][0] != '?' and self.ret.get(f) != r:
			self.ret[f] = r
			self.reret = True

	def run(self, rounds=12):
		every = range(len(self.lib.functions))
		self.newvt = collections.defaultdict(list)
		self.dirty |= set(self.create) | set(self.reach)
		self.dirty |= set(every)

		def nothing(*_):
			return None

		for _ in range(rounds):
			todo, self.dirty, self.reret = sorted(self.dirty), set(), False
			for f in todo:
				self.flow(f, nothing)
			# the last class whose table a constructor stores is the object's own
			for c, stores in list(self.newvt.items()):
				cls = self.classes[c]
				want = stores[-1][2]
				if cls[1] is None and self.table(want) > 3:
					self.own(c, want)
			if self.reret:
				self.dirty |= set(every)
			if not self.dirty:
				break
		self.uses = []

		def rec(f, i, c, off, d, bias):
			return self.uses.append((f, i, c, off, d, bias))

		for f in every:
			self.flow(f, rec)
		return self

	def table(self, at):
		n = 0
		a, size = self.lib.sections['.text']
		while at + n * 8 + 8 <= len(self.lib.image) and a <= u64(self.lib.image, at + n * 8) - self.lib.base < a + size:
			n += 1
		return n


MN = {getattr(M, n): n for n in dir(M) if n.isupper()}
