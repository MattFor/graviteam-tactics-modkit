// Write the decompiled C of every function to OUTDIR/<program>.c
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.app.decompiler.parallel.*;
import ghidra.program.model.listing.*;
import ghidra.util.task.TaskMonitor;
import java.io.*;
import java.util.*;

public class ExportDecomp extends GhidraScript {
	@Override
	public void run() throws Exception {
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
