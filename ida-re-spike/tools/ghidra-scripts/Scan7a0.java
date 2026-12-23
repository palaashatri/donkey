// Scan all analyzed functions for instructions whose operands contain the
// displacements 0x7a0 or 0x7a8 (candidate db_info identity fields).
//@category REA
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.FunctionManager;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.listing.InstructionIterator;
import ghidra.program.model.listing.Listing;
import ghidra.program.model.scalar.Scalar;

public class Scan7a0 extends GhidraScript {
    @Override
    public void run() throws Exception {
        long[] targets = {0x7a0, 0x7a8};
        Listing listing = currentProgram.getListing();
        FunctionManager fm = currentProgram.getFunctionManager();
        int hits = 0;
        for (Function f : fm.getFunctions(true)) {
            InstructionIterator it = listing.getInstructions(f.getBody(), true);
            while (it.hasNext() && !monitor.isCancelled()) {
                Instruction ins = it.next();
                for (int op = 0; op < ins.getNumOperands(); op++) {
                    for (Object o : ins.getOpObjects(op)) {
                        if (!(o instanceof Scalar)) {
                            continue;
                        }
                        long v = ((Scalar) o).getSignedValue();
                        for (long t : targets) {
                            if (v == t) {
                                hits++;
                                println(String.format("HIT %s %s insn=%s :: %s",
                                        f.getEntryPoint(), f.getName(), ins.getAddress(), ins));
                            }
                        }
                    }
                }
            }
        }
        println("TOTAL HITS " + hits);
    }
}
