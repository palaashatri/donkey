// requested: tiplace_t__ending
// resolved: tiplace_t__ending @ 1001272b0


undefined8 tiplace_t__ending(longlong param_1,longlong *param_2)

{
  uint uVar1;
  int iVar2;
  uint uVar3;
  ulonglong uVar4;
  longlong lVar5;
  
                    /* 0x1272b0  1786  tiplace_t__ending */
  if (*(int *)(param_1 + 0x10) == 0) {
    return 1;
  }
  if (*(longlong *)(param_1 + 0x18) != -1) {
    return 0;
  }
  lVar5 = param_2[2];
  if (lVar5 == 0) {
    iVar2 = (**(code **)(*param_2 + 0x18))(param_2);
    lVar5 = (longlong)iVar2;
    if (iVar2 == 0) {
      return 1;
    }
  }
  uVar1 = *(uint *)(param_1 + 0x10);
  uVar4 = (ulonglong)uVar1;
  if (param_2[2] == 0) {
    uVar3 = (**(code **)(*param_2 + 0x18))(param_2);
    uVar4 = uVar4 - 1;
    if (uVar3 < uVar1) {
      uVar4 = 0xffffffffffffffff;
    }
  }
  else if (uVar4 < (ulonglong)param_2[5]) {
    uVar4 = (ulonglong)*(int *)(param_2[4] + uVar4 * 4);
  }
  else {
    uVar4 = 0xffffffffffffffff;
  }
  if (uVar4 < lVar5 - 1U) {
    return 0;
  }
  return 1;
}

