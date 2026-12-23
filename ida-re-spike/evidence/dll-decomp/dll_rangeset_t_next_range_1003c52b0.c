// requested: rangeset_t_next_range
// resolved: rangeset_t_next_range @ 1003c52b0


ulonglong rangeset_t_next_range(longlong *param_1,ulonglong param_2)

{
  ulonglong uVar1;
  ulonglong uVar2;
  ulonglong *puVar3;
  
                    /* 0x3c52b0  1483  rangeset_t_next_range */
  puVar3 = (ulonglong *)param_1[3];
  if (((puVar3 == (ulonglong *)0x0) || (param_2 < *puVar3)) || (puVar3[1] <= param_2)) {
    puVar3 = (ulonglong *)*param_1;
    uVar2 = param_1[1] * 0x10 >> 4;
    while (uVar1 = uVar2, 0 < (longlong)uVar1) {
      uVar2 = uVar1 >> 1;
      if (puVar3[uVar2 * 2] <= param_2) {
        puVar3 = puVar3 + uVar2 * 2 + 2;
        uVar2 = uVar1 + (-1 - uVar2);
      }
    }
    if (puVar3 != (ulonglong *)*param_1 + param_1[1] * 2) {
      uVar2 = *puVar3;
      param_1[3] = (longlong)puVar3;
      return uVar2;
    }
  }
  else if (puVar3 != (ulonglong *)(param_1[1] * 0x10 + *param_1 + -0x10)) {
    param_1[3] = (longlong)(puVar3 + 2);
    return puVar3[2];
  }
  return 0xffffffffffffffff;
}

