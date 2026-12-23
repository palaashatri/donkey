// requested: is_indirect_jump_insn
// resolved: is_indirect_jump_insn @ 100224220


ulonglong is_indirect_jump_insn(longlong param_1)

{
  ulonglong uVar1;
  longlong lVar2;
  uint uVar3;
  
                    /* 0x224220  1003  is_indirect_jump_insn */
  lVar2 = FUN_10004bce0(0x26,param_1);
  if (lVar2 == 1) {
    return 0;
  }
  if (lVar2 == 2) {
    return 1;
  }
  uVar3 = (uint)*(ushort *)(param_1 + 0x18);
  uVar1 = get_ph();
  if (((int)uVar3 < *(int *)(uVar1 + 0x68)) || (*(int *)(uVar1 + 0x6c) <= (int)uVar3)) {
    return uVar1 & 0xffffffffffffff00;
  }
  return CONCAT71((int7)((ulonglong)*(longlong *)(uVar1 + 0x70) >> 8),
                  (*(uint *)(*(longlong *)(uVar1 + 0x70) + 8 +
                            (longlong)(int)(uVar3 - *(int *)(uVar1 + 0x68)) * 0x10) & 0x4000) != 0);
}

