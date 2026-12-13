# Call fixtures

## `stack_argument-x86_64`

`stack_argument.c` is written for this repository: a callee with seven integer arguments (the
seventh on the stack) and a caller that passes six in registers and reads nothing from the stack.
It is built with GCC 13.3.0 (Ubuntu 13.3.0-6ubuntu2~24.04.1) on x86-64 Linux, with this command:

    gcc -O1 -fno-inline -o stack_argument-x86_64 stack_argument.c

Rebuilt from the same source and command on the same toolchain, the output is byte-identical
(SHA-256 `0aef1864c8e411632e6ec38d0a4cee57a482a40c6040d67eafd17b013c6a98f3`). It is used by
`cli.decompile_stack_argument_caller_passes_it`: the seventh argument of `seven` is read from the
stack, so `caller` must print the call with it, `seven(rdi, rsi, rdx, rcx, r8, r9, *(u64 *)(rsp))`,
never a call that omits it (G21-T3).

## `lea_stack_argument-x86_64`

`lea_stack_argument.s` is written for this repository (AT&T syntax, x86-64, no C library). `callee`
takes the address of its first stack argument with `lea 8(%rsp), %rax` and reads through it at entry
rsp + 16, an incoming argument; `caller` pushes one argument and calls it. Built with GNU as and ld
2.42 (GNU Binutils for Ubuntu 2.42) on x86-64 Linux:

    as --64 -o lea_stack_argument.o lea_stack_argument.s
    ld -e caller -o lea_stack_argument-x86_64 lea_stack_argument.o

SHA-256 `bd27debdbd1a340ccf89c14918670066980562deeea7e1597864525256fe02d4`. Used by
`cli.decompile_lea_stack_argument_caller_is_partial`: `caller` must be Partial with the call note.

## `indirect_dispatch-x86_64`

`make_indirect_dispatch.py` is written for this repository and lays the ELF64 out byte by byte: no
toolchain, no linker, no C library, and no host data, so every run gives the same file. The caller
at 0x1000 dispatches through the four-entry read-only table at 0x1080, with two bounds checks, to
`target_a` (0x1040) and `target_b` (0x1050), both named by local function symbols and both
`mov eax, edi; ret`. Generated with:

    python make_indirect_dispatch.py indirect_dispatch-x86_64

SHA-256 `1366fe8b282695244705dc2acee5e93e1f9ab4894876012a8cf60dabc7ba6995`. Used by the G21-T6-S5
CLI tests (`cli.decompile_prints_an_indirect_call_with_proven_targets`,
`cli.decompile_json_records_indirect_targets`, `cli.functions_shows_a_resolved_indirect_call`,
`cli.functions_json_shows_a_resolved_indirect_call`): the target record is complete, so the call
prints the bounded target comment and the JSON records its targets.
