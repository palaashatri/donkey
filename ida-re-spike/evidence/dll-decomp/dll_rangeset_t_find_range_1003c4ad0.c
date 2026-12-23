// requested: rangeset_t_find_range
// resolved: rangeset_t_find_range @ 1003c4ad0


ulonglong * rangeset_t_find_range(undefined8 *param_1,ulonglong param_2)

{
  ulonglong uVar1;
  ulonglong uVar2;
  ulonglong *puVar3;
  
                    /* 0x3c4ad0  1477  rangeset_t_find_range */
  puVar3 = (ulonglong *)param_1[3];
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
    if (((puVar3 == (ulonglong *)*param_1 + param_1[1] * 2) || (param_2 < *puVar3)) ||
       (puVar3[1] <= param_2)) {
      return (ulonglong *)0x0;
    }
    param_1[3] = puVar3;
  }
  return puVar3;
}

