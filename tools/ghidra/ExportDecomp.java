// Write the decompiled C of every function to OUTDIR/<program>.c
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.app.decompiler.parallel.*;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.*;
import ghidra.program.model.mem.*;
import ghidra.util.task.TaskMonitor;
import java.io.*;
import java.util.*;

public class ExportDecomp extends GhidraScript {
	// Makes functions of the code that only a table of pointers names: virtual functions without type information.
	private void functionsInTables() throws Exception {
		Memory memory = currentProgram.getMemory();
		int size = currentProgram.getDefaultPointerSize();
		for (MemoryBlock block : memory.getBlocks()) {
			if (block.isExecute() || !block.isInitialized()) continue;
			for (long i = 0; i + size <= block.getSize(); i += size) {
				Address at = block.getStart().add(i);
				Address to = toAddr(size == 8 ? memory.getLong(at) : Integer.toUnsignedLong(memory.getInt(at)));
				MemoryBlock code = to == null ? null : memory.getBlock(to);
				if (code == null || !code.isExecute() || getFunctionContaining(to) != null) continue;
				if (getInstructionAt(to) == null) disassemble(to);
				if (getInstructionAt(to) != null) createFunction(to, null);
			}
		}
	}

	@Override
	public void run() throws Exception {
		functionsInTables();
		File out = new File(getScriptArgs()[0], currentProgram.getName() + ".c");
		long base = currentProgram.getImageBase().getOffset();
		DecompilerCallback<String> cb = new DecompilerCallback<String>(currentProgram, d -> {
			d.toggleCCode(true);
			d.toggleSyntaxTree(false);
			d.setSimplificationStyle("decompile");
		}) {
			@Override
			public String process(DecompileResults r, TaskMonitor m) {
				Function f = r.getFunction();
				DecompiledFunction df = r.getDecompiledFunction();
				return "// FUN rva " + Long.toHexString(f.getEntryPoint().getOffset() - base) + " " + f.getName() + " size "
					+ f.getBody().getNumAddresses() + "\n" + (df == null ? "// decompile failed\n" : df.getC());
			}
		};
		List<Function> fns = new ArrayList<>();
		for (Function f : currentProgram.getFunctionManager().getFunctions(true))
			if (!f.isThunk() && !f.isExternal()) fns.add(f);
		List<String> res = ParallelDecompiler.decompileFunctions(cb, fns, monitor);
		try (PrintWriter w = new PrintWriter(out)) {
			for (String s : res) w.println(s);
		}
		cb.dispose();
		println("exported " + res.size() + " functions to " + out);
	}
}
