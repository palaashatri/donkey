// requested: has_insn_feature
// resolved: has_insn_feature @ 1000be750


ulonglong has_insn_feature(uint param_1,uint param_2)

{
  ulonglong uVar1;
  
                    /* 0xbe750  866  has_insn_feature */
  param_1 = param_1 & 0xffff;
  uVar1 = get_ph();
  if (((int)param_1 < *(int *)(uVar1 + 0x68)) || (*(int *)(uVar1 + 0x6c) <= (int)param_1)) {
    return uVar1 & 0xffffffffffffff00;
  }
  return CONCAT71((int7)((ulonglong)*(longlong *)(uVar1 + 0x70) >> 8),
                  (*(uint *)(*(longlong *)(uVar1 + 0x70) + 8 +
                            (longlong)(int)(param_1 - *(int *)(uVar1 + 0x68)) * 0x10) & param_2) !=
                  0);
}

