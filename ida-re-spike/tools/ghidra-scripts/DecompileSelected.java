// Decompile selected functions from a PE by export/symbol name or address.
// Usage: -postScript DecompileSelected.java <outputDir> <nameOrAddress>...
//@category REA
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.app.cmd.function.CreateFunctionCmd;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.FunctionManager;
import ghidra.program.model.symbol.Symbol;
import ghidra.program.model.symbol.SymbolIterator;
import ghidra.program.model.symbol.SymbolTable;
import java.io.File;
import java.io.FileWriter;

public class DecompileSelected extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length < 2) {
            println("usage: <outputDir> <nameOrAddress>...");
            return;
        }
        File outDir = new File(args[0]);
        outDir.mkdirs();

        DecompInterface ifc = new DecompInterface();
        ifc.openProgram(currentProgram);

        SymbolTable st = currentProgram.getSymbolTable();
        FunctionManager fm = currentProgram.getFunctionManager();

        for (int i = 1; i < args.length; i++) {
            String spec = args[i];
            Address entry = null;
            SymbolIterator it = st.getSymbols(spec);
            while (it.hasNext()) {
                Symbol s = it.next();
                if (s.isExternal()) {
                    continue;
                }
                entry = s.getAddress();
                break;
            }
            if (entry == null) {
                String hex = spec.toLowerCase().startsWith("0x") ? spec.substring(2) : spec;
                try {
                    entry = currentProgram.getAddressFactory().getDefaultAddressSpace()
                            .getAddress(Long.parseUnsignedLong(hex, 16));
                } catch (Exception e) {
                    println("NOT FOUND: " + spec);
                    continue;
                }
            }
            Function f = fm.getFunctionContaining(entry);
            if (f == null) {
                CreateFunctionCmd cmd = new CreateFunctionCmd(entry);
                cmd.applyTo(currentProgram, monitor);
                f = fm.getFunctionContaining(entry);
            }
            if (f == null) {
                println("NO FUNCTION: " + spec + " at " + entry);
                continue;
            }
            DecompileResults res = ifc.decompileFunction(f, 120, monitor);
            String code;
            if (res.decompileCompleted()) {
                code = res.getDecompiledFunction().getC();
            } else {
                code = "// DECOMPILE FAILED: " + res.getErrorMessage();
            }
            String header = "// requested: " + spec + "\n// resolved: " + f.getName() +
                    " @ " + f.getEntryPoint() + "\n\n";
            FileWriter w = new FileWriter(new File(outDir, "dll_" + spec + "_" + f.getEntryPoint()
                    + "_" + currentProgram.getName() + ".c"));
            w.write(header + code);
            w.close();
            println("OK " + spec + " -> " + f.getName() + " @ " + f.getEntryPoint() +
                    (res.decompileCompleted() ? "" : " (DECOMP FAILED)"));
        }
        ifc.dispose();
    }
}
