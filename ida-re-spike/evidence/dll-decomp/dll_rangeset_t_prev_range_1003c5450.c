// requested: rangeset_t_prev_range
// resolved: rangeset_t_prev_range @ 1003c5450


longlong rangeset_t_prev_range(longlong *param_1,ulonglong param_2)

{
  ulonglong *puVar1;
  ulonglong uVar2;
  ulonglong uVar3;
  longlong lVar4;
  
                    /* 0x3c5450  1485  rangeset_t_prev_range */
  puVar1 = (ulonglong *)param_1[3];
  if (((puVar1 == (ulonglong *)0x0) || (param_2 < *puVar1)) || (puVar1[1] <= param_2)) {
    lVar4 = *param_1;
    uVar2 = (param_1[1] << 4) >> 4;
    if (0 < (longlong)uVar2) {
      do {
        uVar3 = uVar2 >> 1;
        if (*(ulonglong *)(lVar4 + 8 + uVar3 * 0x10) <= param_2) {
          lVar4 = lVar4 + uVar3 * 0x10 + 0x10;
          uVar3 = uVar2 + (-1 - uVar3);
        }
        uVar2 = uVar3;
      } while (0 < (longlong)uVar3);
      if (lVar4 != *param_1) {
        param_1[3] = lVar4 + -0x10;
        return *(longlong *)(lVar4 + -8) + -1;
      }
    }
  }
  else if (puVar1 != (ulonglong *)*param_1) {
    param_1[3] = (longlong)(puVar1 + -2);
    return puVar1[-1] - 1;
  }
  return -1;
}

