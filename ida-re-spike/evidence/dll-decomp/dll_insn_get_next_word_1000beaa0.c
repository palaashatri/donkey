// requested: insn_get_next_word
// resolved: insn_get_next_word @ 1000beaa0


void insn_get_next_word(longlong param_1)

{
                    /* 0xbeaa0  960  insn_get_next_word */
  FUN_10006fa30(*(longlong *)(lRam0000000101fddb40 + 0x668),
                *(longlong *)(param_1 + 0x10) + (ulonglong)*(ushort *)(param_1 + 0x1a) &
                *(ulonglong *)
                 (*(longlong *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x18) + 0x10));
  *(short *)(param_1 + 0x1a) = *(short *)(param_1 + 0x1a) + 2;
  return;
}

