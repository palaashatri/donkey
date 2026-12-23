// Dump qwords from memory at an address, resolving each to a symbol/function name.
// Usage: -postScript DumpQwords.java <address> <count>
//@category REA
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.mem.Memory;
import ghidra.program.model.symbol.SymbolTable;

public class DumpQwords extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length < 2) {
            println("usage: <address> <count>");
            return;
        }
        String spec = args[0];
        Address addr;
        if (spec.startsWith("0x") || spec.matches("[0-9a-fA-F]+")) {
            String hex = spec.toLowerCase().startsWith("0x") ? spec.substring(2) : spec;
            addr = currentProgram.getAddressFactory().getDefaultAddressSpace()
                    .getAddress(Long.parseUnsignedLong(hex, 16));
        } else {
            var it = currentProgram.getSymbolTable().getSymbols(spec);
            if (it == null || !it.hasNext()) {
                println("NOT FOUND: " + spec);
                return;
            }
            addr = it.next().getAddress();
        }
        int count = Integer.decode(args[1]);
        Memory mem = currentProgram.getMemory();
        SymbolTable st = currentProgram.getSymbolTable();
        for (int i = 0; i < count; i++) {
            Address a = addr.add((long) i * 8);
            long v = mem.getLong(a);
            StringBuilder sb = new StringBuilder();
            sb.append(String.format("[%2d] %s = 0x%016x", i, a, v));
            try {
                Address target = currentProgram.getAddressFactory().getDefaultAddressSpace()
                        .getAddress(v & 0xffffffffffffL);
                if (mem.contains(target)) {
                    ghidra.program.model.symbol.Symbol[] syms = st.getSymbols(target);
                    if (syms != null && syms.length > 0) {
                        sb.append("  -> ").append(syms[0].getName());
                    } else {
                        var fm = currentProgram.getFunctionManager();
                        var f = fm.getFunctionContaining(target);
                        sb.append(f != null ? ("  -> FUN " + f.getName()) : "  -> (data)");
                    }
                }
            } catch (Exception e) {
                // not an address
            }
            println(sb.toString());
        }
    }
}
