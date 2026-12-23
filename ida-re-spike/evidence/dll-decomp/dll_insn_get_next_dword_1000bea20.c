// requested: insn_get_next_dword
// resolved: insn_get_next_dword @ 1000bea20


void insn_get_next_dword(longlong param_1)

{
                    /* 0xbea20  958  insn_get_next_dword */
  FUN_10006d330(*(longlong *)(lRam0000000101fddb40 + 0x668),
                *(longlong *)(param_1 + 0x10) + (ulonglong)*(ushort *)(param_1 + 0x1a) &
                *(ulonglong *)
                 (*(longlong *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x18) + 0x10));
  *(short *)(param_1 + 0x1a) = *(short *)(param_1 + 0x1a) + 4;
  return;
}

