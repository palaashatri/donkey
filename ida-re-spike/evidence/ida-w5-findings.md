# ida-w5 findings - ida.dll export lines 300-360

Slice: lines 300-360 of `ida-dll-exports.txt` (61 names, `del_segment_translations` .. `dirtree_mkdir`).

Coverage check (case-sensitive): 60 of the 61 names already have a decompilation file in
`dll-decomp/` and/or a mention in the report. The only name with no dedicated evidence file was
`dirtree_get_nodename`, which the report (line 927) only mentioned as an alias of `dirtree_get_id`
@ `0x10033bd90`. That alias claim is what I decompiled and wrote up.

Private workspace: `C:\Users\palaa\code\zerg-work\ida-w5\` (own Ghidra 12.2 project `ida-w5`,
ida.dll imported once with `-noanalysis`, 8 GB heap).

## Chosen name

### `dirtree_get_nodename` (alias of `dirtree_get_id`) @ `0x10033bd90`

Both export names resolve to the same function at `0x10033bd90` (Ghidra symbol lookup resolves
`dirtree_get_nodename` to function `dirtree_get_id` @ `0x10033bd90`; the decompiler header annotates
both labels at that address), so the report's alias claim is CONFIRMED. Behavior: the function takes
a dirtree cursor/entry object pointer, follows it to the current directory-entry structure at
`[param_1+0x28]`, and returns the entry's name string from `[entry+0x10]`; if the name length at
`[entry+0x18]` is zero it returns a shared empty-string constant (`UNK_10198c24b`) instead. Despite
the `get_id` spelling, the function returns the node's *name*, not a numeric id - `get_nodename`
is the semantically accurate export name and `get_id` is a legacy misnomer for the same code. Key
callees: none, it is a leaf function. db_info/structure offsets: dirtree object `+0x28` -> current
entry; entry `+0x10` -> name pointer; entry `+0x18` -> name length (tested against 0). Trap paths:
only the zero-length case is guarded; there is no null check on `[param_1+0x28]`, so an unset
cursor entry would fault. Evidence: `dll-decomp/dll_dirtree_get_nodename_10033bd90.c`.
