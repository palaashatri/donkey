// requested: tiplace_t__compare2
// resolved: tiplace_t__compare2 @ 100127100


int tiplace_t__compare2(longlong param_1,longlong param_2,longlong *param_3)

{
  uint uVar1;
  int iVar2;
  uint uVar3;
  int iVar4;
  ulonglong uVar5;
  ulonglong uVar6;
  bool bVar7;
  
                    /* 0x127100  1783  tiplace_t__compare2 */
  uVar1 = *(uint *)(param_1 + 0x10);
  uVar6 = (ulonglong)uVar1;
  if (uVar1 == *(uint *)(param_2 + 0x10)) {
    uVar6 = *(ulonglong *)(param_1 + 0x18);
    iVar4 = 0;
    if (uVar6 == 0xfffffffffffffffe) {
      iVar2 = 0;
    }
    else {
      iVar2 = 2 - (uint)(uVar6 < 0xfffffffffffffffe);
    }
    uVar5 = *(ulonglong *)(param_2 + 0x18);
    if (uVar5 != 0xfffffffffffffffe) {
      iVar4 = 2 - (uint)(uVar5 < 0xfffffffffffffffe);
    }
    if (iVar2 != iVar4) {
      return iVar2 - iVar4;
    }
    if ((0xfffffffffffffffd < uVar6) || (bVar7 = uVar6 < uVar5, uVar6 == uVar5)) {
      return 0;
    }
  }
  else {
    if (param_3[2] == 0) {
      uVar3 = (**(code **)(*param_3 + 0x18))(param_3);
      if (uVar3 < uVar1) {
        uVar6 = 0xffffffffffffffff;
      }
      else {
        uVar6 = uVar6 - 1;
      }
    }
    else if (uVar6 < (ulonglong)param_3[5]) {
      uVar6 = (ulonglong)*(int *)(param_3[4] + uVar6 * 4);
    }
    else {
      uVar6 = 0xffffffffffffffff;
    }
    uVar1 = *(uint *)(param_2 + 0x10);
    uVar5 = (ulonglong)uVar1;
    if (param_3[2] == 0) {
      uVar3 = (**(code **)(*param_3 + 0x18))(param_3);
      uVar5 = uVar5 - 1;
      if (uVar3 < uVar1) {
        uVar5 = 0xffffffffffffffff;
      }
    }
    else if (uVar5 < (ulonglong)param_3[5]) {
      uVar5 = (ulonglong)*(int *)(param_3[4] + uVar5 * 4);
    }
    else {
      uVar5 = 0xffffffffffffffff;
    }
    bVar7 = uVar6 < uVar5;
  }
  iVar4 = 1;
  if (bVar7) {
    iVar4 = -1;
  }
  return iVar4;
}

