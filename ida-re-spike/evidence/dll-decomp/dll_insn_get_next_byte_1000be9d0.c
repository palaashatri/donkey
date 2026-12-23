// requested: insn_get_next_byte
// resolved: insn_get_next_byte @ 1000be9d0


undefined1 insn_get_next_byte(longlong param_1)

{
  undefined1 auStackX_8 [32];
  
                    /* 0xbe9d0  957  insn_get_next_byte */
  FUN_10006cba0(*(longlong *)(lRam0000000101fddb40 + 0x668),auStackX_8,
                *(longlong *)(param_1 + 0x10) + (ulonglong)*(ushort *)(param_1 + 0x1a) &
                *(ulonglong *)
                 (*(longlong *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x18) + 0x10));
  *(short *)(param_1 + 0x1a) = *(short *)(param_1 + 0x1a) + 1;
  return auStackX_8[0];
}

