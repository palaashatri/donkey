// requested: rangeset_t_prev_addr
// resolved: rangeset_t_prev_addr @ 1003c5380


ulonglong rangeset_t_prev_addr(longlong *param_1,longlong param_2)

{
  ulonglong *puVar1;
  ulonglong uVar2;
  ulonglong uVar3;
  ulonglong uVar4;
  ulonglong *puVar5;
  
                    /* 0x3c5380  1484  rangeset_t_prev_addr */
  uVar3 = param_2 - 1;
  if ((uVar3 != 0xffffffffffffffff) &&
     (((puVar5 = (ulonglong *)param_1[3], puVar5 == (ulonglong *)0x0 || (uVar3 < *puVar5)) ||
      (puVar5[1] <= uVar3)))) {
    puVar1 = (ulonglong *)*param_1;
    puVar5 = puVar1;
    uVar4 = param_1[1] * 0x10 >> 4;
    while (uVar2 = uVar4, 0 < (longlong)uVar2) {
      uVar4 = uVar2 >> 1;
      if (puVar5[uVar4 * 2 + 1] <= uVar3) {
        puVar5 = puVar5 + uVar4 * 2 + 2;
        uVar4 = uVar2 + (-1 - uVar4);
      }
    }
    if (((puVar5 == puVar1 + param_1[1] * 2) || (uVar3 < *puVar5)) || (puVar5[1] <= uVar3)) {
      if (puVar5 == puVar1) {
        return 0xffffffffffffffff;
      }
      puVar1 = puVar5 + -1;
      puVar5 = puVar5 + -2;
      if (*puVar1 <= uVar3) {
        uVar3 = *puVar1 - 1;
      }
    }
    param_1[3] = (longlong)puVar5;
  }
  return uVar3;
}

