// requested: rangeset_t_next_addr
// resolved: rangeset_t_next_addr @ 1003c51f0


ulonglong rangeset_t_next_addr(longlong *param_1,ulonglong param_2)

{
  ulonglong uVar1;
  ulonglong uVar2;
  ulonglong *puVar3;
  
                    /* 0x3c51f0  1482  rangeset_t_next_addr */
  if (param_2 != 0xffffffffffffffff) {
    puVar3 = (ulonglong *)param_1[3];
    param_2 = param_2 + 1;
    if (((puVar3 == (ulonglong *)0x0) || (param_2 < *puVar3)) || (puVar3[1] <= param_2)) {
      puVar3 = (ulonglong *)*param_1;
      uVar2 = param_1[1] * 0x10 >> 4;
      while (uVar1 = uVar2, 0 < (longlong)uVar1) {
        uVar2 = uVar1 >> 1;
        if (puVar3[uVar2 * 2 + 1] <= param_2) {
          puVar3 = puVar3 + uVar2 * 2 + 2;
          uVar2 = uVar1 + (-1 - uVar2);
        }
      }
      if (puVar3 == (ulonglong *)*param_1 + param_1[1] * 2) {
        return 0xffffffffffffffff;
      }
      param_1[3] = (longlong)puVar3;
      if (param_2 < *puVar3) {
        param_2 = *puVar3;
      }
    }
  }
  return param_2;
}

