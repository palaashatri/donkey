# Handoff — 2026-12-13 (machine/paused state)

Paused by owner request (machine restart). Everything below is on disk / on
GitHub; nothing depends on a running process. No merge loop is running.

## Truth first

- Donkey is **not** complete and not at parity. `AGENTS.md` says so, as does
  `docs/IDA_GAP_LEDGER.md` (18 PARTIAL/TODO status blocks at pause time).
  `main` tip at pause: `3a309c5` (#227 G24-T6). 33 PRs open.
- **Merge policy correction (owner callout):** earlier merges used a purely
  mechanical rule (`MERGEABLE/CLEAN`, 0 failed, 0 pending) and did **not**
  read CodeRabbit comments. PR #215 merged with 19 unaddressed CodeRabbit
  findings (7 Major). Those fixes are in flight (below). **From now on: read
  CodeRabbit inline findings before merging any PR; fix or explicitly
  disposition each one.** Most other merged PRs showed only the CodeRabbit
  rate-limit summary (1 top-level comment, 0 inline) — but verify per PR
  rather than assuming.

## Immediately actionable on resume

1. **#206** (G05-T1 DWARF types): `MERGEABLE/UNSTABLE`, 2 failed
   `Windows packages (arm64)` jobs; both failed runs were rerun
   (`gh run rerun 48991516281/48991520205 --failed`, exit 0) just before the
   pause. If they now pass and CodeRabbit has no inline findings: merge,
   then rebase the stacked children per `AGENTS.md`.
2. Rebase the main-based CONFLICTING PRs (docs-heavy conflicts; combine both
   sides verbatim, never drop one): #164, #168, #171, #194, #205, #210,
   #211, #213, #221, #223, #224, #228. Hostile-review fixes are already
   pushed for #171 (`88f4cbe`), #224 (`fddd3ed`), #169 (merged, `d950c88`),
   #206 (`cf9d548`); they only need rebasing onto current `main`.
3. Then restart a merge loop (self-updating PR list, squash, **no**
   `--delete-branch`), merging only `MERGEABLE/CLEAN` with fail=0, pend=0,
   after the CodeRabbit check in (1) above. After each stacked parent
   merges: retarget the child to `main` (`gh pr edit <n> --base main`) and
   rebase it `--onto origin/main <old-parent>`.
4. Resume the four in-flight subagents (table below) by sending a follow-up
   to the same sessionID, or by opening the worktree and continuing there.

## In-flight subagents at pause (uncommitted work is on disk)

Worktrees live under `C:\Users\palaa\.local\share\opencode\worktree\220386\`.
A machine restart kills the sessions; the worktrees survive. Resume = send
that session a "continue from where you left off" message, or work in the
worktree directly. Nothing was mid-rebase at pause (scanned).

| Session | Worktree | Branch | Dirty files | Task / next step |
|---|---|---|---|---|
| `ses_d953499a8ffeiZEghacUbBhUCy` | `G14-macos` | `agent/debug/G14-T3-macos` (PR #194) | 1 | Redo the 4 hostile-review fixes (macOS compile errors `:201/:349/:387/:448`, `raw_write` per-page protections, Mach port leak, trap-thread note), rebase onto main, push. CI must prove the macOS build. |
| `ses_d947d7b9fffeLc92jZkcgX0p4a` | `G16-T2-gapslice` | `agent/analysis/G16-T2-gap-slices` | 5 | G16-T2: carry surviving gap-function slices in `analyze_incremental` instead of re-walking; incremental==full tests; benchmark re-measure if possible. |
| `ses_d947d7b95ffeuXEW7xKVasNd0Y` | `G12-register-locals` | `agent/decompiler/G12-register-locals` | 16 | G12 register-resident locals: first check whether a stable key exists now (defining-instruction key, DWARF `DW_OP_reg*`). If none: document evidence in the ledger and stop for an owner decision — do not guess. |
| `ses_d947b96e8ffeHs16P3R10l0xgB` | `G21-T6-coderabbit-fix` | `agent/fixes/G21-T6-coderabbit-findings` | 13 | Fix all 19 CodeRabbit findings on merged #215 (7 Major listed in the PR-API pull comments) against main; each fixed with a fail-before test or marked NOT REPRODUCED with evidence. |

Also recently finished and pushed (no resume needed): restack subagent
`ses_d9dd226a5ffePgQA4IrO4U2vEw` (T6 chain #219/#220/#222 restacked and
MERGEABLE at pause time, heads `9235e1b`/`2e92773`/`7204128` — but main has
since moved, so expect another conflict round).

## Open PR map at pause (33)

- **Main-based, MERGEABLE:** #206 only (see above).
- **Main-based, CONFLICTING (rebase needed):** #164, #168, #171, #194, #205,
  #210, #211, #213, #221, #223, #224, #228.
- **Stacked chains (bottom-up; restack after each parent merges):**
  - G21-T6: #219 → #220 → #222 (S5/S6/S7; S2–S4 merged).
  - G08: #180 → #184 → #187 → #190 → #192 → #202 (bottom #209 merged).
  - G25: #168 → #174 → #177 → #186 → #201; #207 merged; #205 separate.
  - G27: #172 → #178 → #182 → #183 (#164 is its T1, main-based).
  - G28: #191 (on #171's branch). G30: #175 (on #169's branch, now merged —
    retarget/rebase). G31: #196. G14: #195 (on #194's branch).

## Hostile review (2026-12-12) status

Full text recorded in `docs/IDA_GAP_LEDGER.md` (top) and PR #226 (merged).
Blocked-then-fixed: #169 ✓merged, #171 ✓pushed, #206 ✓pushed, #224 ✓pushed,
#194 in flight (above). Mergeable-with-notes (apply notes on rebase): #164
(per-call memory snapshot cost; unwritten registers read 0; `r8w/r8b`
preset widths), #168 (zero-length legacy element; hash-ambiguity claim),
#205 (`cmp wN` index width vs `xN` load), #210 near-clean, #211 (rebase +
clang-format), #213 (type-by-id ambiguity; per-frame copies; selection
persists), #221 (combined fixtures), #223 (merge into current G20 row).

## Environment / commands (Windows x64, MinGW-w64 GCC)

```powershell
$env:PATH = "C:\Program Files\CMake\bin;C:\Users\palaa\AppData\Local\Microsoft\WinGet\Links;C:\Users\palaa\AppData\Local\Microsoft\WinGet\Packages\BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe\mingw64\bin;$env:PATH"
cmake --preset headless-windows "-DFETCHCONTENT_SOURCE_DIR_SQLITE_AMALGAMATION=C:/Users/palaa/code/donkey/build/headless-windows/_deps/sqlite_amalgamation-src" "-DFETCHCONTENT_SOURCE_DIR_CAPSTONE=C:/Users/palaa/code/donkey/build/headless-windows/_deps/capstone-src" "-DFETCHCONTENT_SOURCE_DIR_GOOGLETEST=C:/Users/palaa/code/donkey/build/headless-windows/_deps/googletest-src"
cmake --build --preset headless-windows --parallel 4
ctest --preset headless-windows --parallel 4
```

- Git identity per command only: `git -c user.name="Donkey Agent" -c user.email="agent@donkey.local"`; `GIT_EDITOR=true` for rebases; force-push `--force-with-lease` only; never push to `main`.
- Known pre-existing Windows failures (not regressions): `DecompilerCorpus.JumpTableIsRecoveredWithEvidence`, `DecompilerCorpus.ParameterNamesComeFromTheDebugInformation`.
- Recurring CI infra (not code): R1 zlib SHA-fetch mismatch (`tools/r1/build.cmake`), Launchpad 504s. Rerun failed jobs before treating them as real.
- Server restarts have corrupted `.git/packed-refs` before: if refs look zero-filled, delete it and re-fetch. On resume, first scan worktrees for in-progress rebases (`git rev-parse --git-path rebase-merge`) before touching anything.
- Disk: build directories were bulk-deleted once (37 GB freed); worktrees may rebuild ~1 GB each. Delete `build/` in idle worktrees when space is tight — never delete a worktree with unmerged or uncommitted work.

## Remaining ledger work after the queue drains

G21-T6-S8 (R1 re-measure), G24-T2 prologue patterns + Mach-O chained
fixups/Thumb, G24-T7 remainders, G16-T2 remainders (data edits avoiding
re-decode, fixed linear work), G08 saturating-horizontal + MMX forms,
G05-T4 remainders (panel add/remove types; decompiler reading
`project type apply`), G25-T3/T4 remainders, G27/G28/G30/G31 remainders,
G23-T2/T4/T5 remainders, theme editor, G04 loop recovery, G21-T4 FP/stack
variadic args. G12 register locals: owner decision if the resumed
investigation confirms no stable key.
