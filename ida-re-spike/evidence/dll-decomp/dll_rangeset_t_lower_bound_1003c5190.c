// requested: rangeset_t_lower_bound
// resolved: rangeset_t_lower_bound @ 1003c5190


longlong rangeset_t_lower_bound(longlong *param_1,ulonglong param_2)

{
  ulonglong uVar1;
  ulonglong uVar2;
  longlong lVar3;
  
                    /* 0x3c5190  1481  rangeset_t_lower_bound */
  lVar3 = *param_1;
  uVar2 = (param_1[1] << 4) >> 4;
  while (uVar1 = uVar2, 0 < (longlong)uVar1) {
    uVar2 = uVar1 >> 1;
    if (*(ulonglong *)(lVar3 + 8 + uVar2 * 0x10) <= param_2) {
      lVar3 = lVar3 + uVar2 * 0x10 + 0x10;
      uVar2 = uVar1 + (-1 - uVar2);
    }
  }
  return lVar3;
}

