## Update: findings F593-F594 and the full evidence uploaded

### New findings
- **F593** (swarm procs-body-w42) - six deeper processor callees: ARM register-index bound check (`interr(0x27c3)`), MIPS operand helper reaching `interr(0x27bb)`, AVR's bare `swi(3)` on a bad phrase number, and trap-free z80/PPC/78k0 callees. The 0x27xx assertion map keeps filling.
- **F594** (correction to F518) - the first z80 sub-table pair is {deleting destructor, data}, not {handler, data argument}: `FUN_1300059a0` has the standard deleting-destructor signature (0x60-byte free on flag bit 0) and does not consume the paired qword. The alternating code/data structure stands; only that interpretation is retracted. Likely the same for AVR's pair list (F568).

### Evidence uploaded
The complete evidence set is now in the repository on the branch **`agent/evidence/ida93-spike`** (pushed, not merged to main):

- `ida-re-spike/report/ida-pro-reverse-engineering.md` - the full F1-F594 report (606 KB, every finding, corrections kept in place)
- `ida-re-spike/evidence/` - 2,843 files / ~34 MB: every decompilation, table dump, log and worker findings file the report cites (covering ida.dll, ida32.dll, all 39 loaders, all 69 processor modules, the 7 hex*.dll modules, the plugin set, the .i64 format work and the dbverify/i64trace notes)
- `ida-re-spike/tools/` - the Ghidra helper scripts that produced the evidence (including DumpQwords.java, the memory dumper with symbol resolution)

Browse: https://github.com/palaashatri/donkey/tree/agent/evidence/ida93-spike/ida-re-spike

With this, the issue's record is complete through F594 and every finding is backed by a file in the repository. The report's own coverage status block (as of F532) still names the remaining depth work: the ida32 long tail (~1,300 of ~1,896 exports uncompared), per-function depth inside large processor modules, and the third-party/Qt runtime DLLs that are inventory-only by scope.
