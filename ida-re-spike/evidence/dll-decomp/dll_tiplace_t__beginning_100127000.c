// requested: tiplace_t__beginning
// resolved: tiplace_t__beginning @ 100127000


undefined8 tiplace_t__beginning(longlong param_1,longlong *param_2)

{
  uint uVar1;
  int iVar2;
  uint uVar3;
  longlong lVar4;
  ulonglong uVar5;
  
                    /* 0x127000  1780  tiplace_t__beginning */
  if (*(int *)(param_1 + 0x10) == 0) {
    return 1;
  }
  if (*(longlong *)(param_1 + 0x18) == -2) {
    if ((param_2[2] == 0) && (iVar2 = (**(code **)(*param_2 + 0x18))(param_2), iVar2 == 0)) {
      return 1;
    }
    uVar1 = *(uint *)(param_1 + 0x10);
    uVar5 = (ulonglong)uVar1;
    if (param_2[2] == 0) {
      uVar3 = (**(code **)(*param_2 + 0x18))(param_2);
      if (uVar3 < uVar1) {
        return 1;
      }
      lVar4 = uVar5 - 1;
    }
    else if (uVar5 < (ulonglong)param_2[5]) {
      lVar4 = (longlong)*(int *)(param_2[4] + uVar5 * 4);
    }
    else {
      lVar4 = -1;
    }
    if (lVar4 < 1) {
      return 1;
    }
  }
  return 0;
}

