// requested: insn_get_next_qword
// resolved: insn_get_next_qword @ 1000bea60


void insn_get_next_qword(longlong param_1)

{
                    /* 0xbea60  959  insn_get_next_qword */
  FUN_10006e4e0(*(longlong *)(lRam0000000101fddb40 + 0x668),
                *(longlong *)(param_1 + 0x10) + (ulonglong)*(ushort *)(param_1 + 0x1a) &
                *(ulonglong *)
                 (*(longlong *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x18) + 0x10));
  *(short *)(param_1 + 0x1a) = *(short *)(param_1 + 0x1a) + 8;
  return;
}

