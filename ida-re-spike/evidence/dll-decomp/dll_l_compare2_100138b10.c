// requested: l_compare2
// resolved: l_compare2 @ 100138b10


ulonglong l_compare2(longlong *param_1,longlong param_2)

{
  ulonglong uVar1;
  
                    /* 0x138b10  1045  l_compare2 */
  if (param_1 == (longlong *)0x0) {
    return 0xffffffff;
  }
  if (param_2 != 0) {
    uVar1 = (**(code **)(*param_1 + 0xa0))();
    if ((int)uVar1 != 0) {
      return uVar1;
    }
    if ((int)param_1[1] <= *(int *)(param_2 + 8)) {
      uVar1 = uVar1 & 0xffffffff;
      if ((int)param_1[1] < *(int *)(param_2 + 8)) {
        uVar1 = 0xffffffff;
      }
      return uVar1;
    }
  }
  return 1;
}

