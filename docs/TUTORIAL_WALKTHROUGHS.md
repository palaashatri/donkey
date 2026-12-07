# Tutorial walkthroughs: what a beginner IDA tutorial needs, tried in Donkey

This file records what happens when the steps of public reverse-engineering tutorials are done in Donkey.
It is a measurement, not a capability list. Donkey's state is in [`DESIGN.md` §17.2](DESIGN.md) and
[`SUPPORT_MATRIX.md`](SUPPORT_MATRIX.md); the plan for each finding is in
[`IDA_GAP_LEDGER.md`](IDA_GAP_LEDGER.md).

## Method and limits

- The workflow of each tutorial was taken from the public tutorials listed under Sources, from the summaries
  a web search returned. They were **not read in full**, and no IDA output is used or compared. A step here
  is the task the tutorial teaches (for example "follow a string back to the code that uses it"), done with
  Donkey's own commands.
- The programs are small C and C++ programs written for this repository (`tests/walkthroughs/src`), built with
  Ubuntu GCC 13.3.0 on Linux x86-64 at `-O0 -g`, stripped, and at `-O2` (PIE, stack protector and fortify on, as
  the distribution defaults). Results depend on that compiler output.
- Everything ran headless with `donkey-cli` at the commit named below. **The desktop app was not run**, so
  graph view, the Xrefs window, renaming with a key, structure editing and the Debugger panel are untested here.
- Seven programs is a small sample. A step marked FAIL is a defect found, not a rate.

Commit tested: `cc6ed14` (`main`), Release build, headless Linux preset.

## Results by tutorial

PASS: the step works. PARTIAL: it works with a stated limit. FAIL: it does not. Finding numbers (F1 to F10)
are explained in the next section.

### Tutorial 1: a crackme (strings, xrefs, compare, rename, patch, debug)

| Step | Result | Detail |
|---|---|---|
| Identify format, architecture, entry | PASS | `info` |
| Strings window: find "Access granted" and "Access denied" | PASS | `strings` lists both |
| Follow a string to the code that uses it | PASS | `xrefs --address 0x2025` gives `0x1257`, inside `main` |
| Read the code around the comparison | PASS | `disasm`, `cfg` show the `strcmp` call and the two branches |
| Decompile the check | PARTIAL | `main` is `[partial]`: calls print as `strcmp();` and `puts();` with no arguments, values are raw registers, strings print as `(u64)(0x201e)` (F1). `check_serial` is Complete and correct |
| Rename a function and add a comment | PARTIAL | `project rename` and `project comment` are stored and listed, but the pseudocode still says `check_serial` (F2) |
| Patch the jump, export, run | PASS | `patch apply` turned `je` into `jmp`; the patched copy grants access to a wrong password and the original still denies it |
| Debug: stop at the comparison, read the arguments | FAIL | `--break strcmp` fails (F3); a breakpoint at the call address is reported, but the CLI shows registers only at the entry stop (F4). The Debugger panel was not tried |

### Tutorial 2: malware triage (imports, strings, xrefs to a dangerous API, call graph)

| Step | Result | Detail |
|---|---|---|
| List imports | PASS | `info` lists them, with their versions |
| Find "http://..." and a file path in strings | PASS | listed |
| Who calls `system`? | PASS | `xrefs` on `system@plt` gives the one call, in `run_cmd` |
| Where is the URL used? | FAIL | no xref to the string (F5): the program reaches it through a pointer variable, and Donkey does not follow the relocation that fills it |
| Call graph of `main` | PASS | callees listed; the indirect call shows as `<indirect>` |
| Decompile the payload functions | PARTIAL | all four are `[partial]` (F1, F7) |

### Tutorial 3: vulnerable code (dangerous calls, switch, function pointers)

| Step | Result | Detail |
|---|---|---|
| Find the callers of `strcpy` | PASS | one xref, in `copy_name` |
| Recover a `switch` | PASS | `dispatch` decompiles Complete with all six cases and the default |
| Resolve a function-pointer table | FAIL | `h0` has no xrefs; the indirect call in `main` shows `<indirect>` with no targets (F5) |
| Find the `printf` format strings | FAIL | `strings` omits `hello %s\n` and `%d %d\n`, which GNU `strings` finds (F6) |
| Same program at `-O2` | PASS | fortified names (`__strcpy_chk`, `__printf_chk`) appear; `h0` to `h2` are Complete |

### Tutorial 4: stack strings and a decode loop

| Step | Result | Detail |
|---|---|---|
| Recover the string built byte by byte | PARTIAL | the byte stores are visible (`0x63 0x6d 0x64 ...`) but not folded into `"cmd.exe"` (F8) |
| Follow the XOR decode loop | PARTIAL | the `for` loop and the `^ 0x73` are shown. The function is Partial because of the stack canary (F7) |

### Tutorial 5: C++ classes

Demangled names work (`Shape::~Shape()`, `typeinfo for Circle`, `operator new(unsigned long)`). The Classes
window, vtable views and virtual-call resolution were **not tested** (they need the desktop app).

### Tutorial 6: the same tutorials on stripped builds

| Step | Result | Detail |
|---|---|---|
| Find the functions | PASS | all 13 functions of the stripped crackme are found, including `main` and the helper |
| Name `main` and `_start` | FAIL | `main` stays `sub_11f0` although `_start` loads its address into `rdi` just before `__libc_start_main` (F9) |
| Calls to libc keep their names | PASS | the PLT names survive (`strcmp`, `puts`) |
| Name the C runtime helpers | FAIL | `__do_global_dtors_aux`, `register_tm_clones` and the rest are `sub_xxxx` (F9) |

### How much decompiles Complete

Counting only the functions a reader would open (the program's own functions, not the C++ program): **8 of 19
are Complete** (42%). The other 11 are Partial for two reasons only:

| Cause (first reason Donkey gives) | Functions |
|---|---|
| a call of an import with no modelled ABI | 6 |
| `fs:0x28`, the stack-protector canary load | 5 |

(Update, 2026-12-07: G21-T8 models the canary. It no longer blocks any of these functions, but each of the five also
calls an import, so all 11 now stay Partial because of calls, and the count remains 8 of 19.)

## Findings

Each finding has the evidence above, a size guess, and the gap that plans it. "Proposed" means the ledger has
no row yet.

| # | Finding | Evidence | Size | Gap |
|---|---|---|---|---|
| F1 | Pseudocode is hard to read even when honest: no arguments on libc calls, raw registers, string addresses instead of text | Tutorial 1 step 5 | large (glibc type library; string literals in output; register-to-variable recovery) | G22, G04 |
| F2 | A renamed function does not appear in the pseudocode | Tutorial 1 step 6 | small | G12 |
| F3 | A breakpoint cannot be set on an imported function by name | Tutorial 1 step 8 | small | G14 |
| F4 | `debug launch` shows registers only at the entry stop, not at a breakpoint | Tutorial 1 step 8 | medium | G14 |
| F5 | Pointers filled by relocations are not followed, so strings and functions reached through a data pointer or a table show no xrefs | Tutorial 2 and 3 | medium, high value | G24, G15 |
| F6 | Strings that end in a newline are missing from `strings` (other control characters were not tested) | Tutorial 3 | small, high value | proposed G41 |
| F7 | Every function with a stack canary stays Partial | 5 of the 11 Partial functions | done in G21-T8 (2026-12-07): the canary is modelled, and the count stays 8 of 19 because each of those functions also calls an import | G21 |
| F8 | Byte-by-byte string construction is not folded into a string | Tutorial 4 | medium | G04 |
| F9 | `main`, `_start` and the C runtime helpers are not named in stripped binaries | Tutorial 6 | small (from the `__libc_start_main` argument) and medium (C runtime signatures) | G24, G09 |
| F10 | A function that calls `printf` or `puts` can never be Complete under today's rule, because the import is not executed. 6 of 11 here | Tutorials 1 to 3 | needs a design decision | proposed G42 |

**F10 needs care.** `Complete` means the lifted code was executed and compared with the compiled code, and
that cannot be done through a call to `puts`. Weakening it is not an option. A separate, honestly named
status for "the function's own computation is verified, calls to imports are opaque" could show most `main`
functions as better than Partial, but it needs a definition and an oracle first. G42 is a research task to
define it, not a decision.

## Proposed gaps (not yet in the ledger)

- **G41. Strings with control characters.** List strings that end in a newline, as GNU `strings` does, with the
  escaped form shown, and test tabs and other control characters.
- **G42. A verified-except-calls status**, if a sound definition exists. Needs a plan that says what is
  compared and what is assumed about each import.

## What to do next

1. Call prototypes for glibc imports (F1), measured on R1 and on these programs (the canary task, F7, is done).
2. The small, high-value fixes: F6 (strings), F5 (relocated pointers), F2 (renames in pseudocode), F9 (`main`
   in stripped binaries), F3 (breakpoint on an import).
3. Run the desktop-only steps under Xvfb: graph view, the Xrefs window, rename and comment from the keyboard,
   structure definition, the Debugger panel, the Classes window.
4. Add tutorials for the other user groups (firmware, game and app reversing) and for ARM binaries.

## Sources (public tutorials the steps come from)

Read as search-result summaries, not in full:

- [Patching Binaries (crackme: strings, xrefs, rename, patch a jump)](https://quickbrownfox319.github.io/Patching-Binaries/)
- [How to solve the Malwarebytes CrackMe: a step-by-step tutorial](https://www.malwarebytes.com/blog/news/2017/11/how-to-solve-the-malwarebytes-crackme-a-step-by-step-tutorial)
- [Bratalarm Crackme, part I](https://sraboy.github.io/posts/bratalarm_crackme_part_i)
- [IDA Pro cheat sheet](https://web.cecs.pdx.edu/~dmcgrath/courses/Su26/malware/ida_cheatsheet.html)
- [samsclass.info lab PMA 303c](https://samsclass.info/126/proj/PMA303c.htm)
