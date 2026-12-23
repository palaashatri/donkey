// requested: tiplace_t__touval
// resolved: tiplace_t__touval @ 100127b50


ulonglong tiplace_t__touval(longlong param_1,longlong *param_2)

{
  uint uVar1;
  uint uVar2;
  ulonglong uVar3;
  ulonglong uVar4;
  ulonglong uVar5;
  
                    /* 0x127b50  1800  tiplace_t__touval */
  uVar1 = *(uint *)(param_1 + 0x10);
  uVar4 = (ulonglong)uVar1;
  if (param_2[2] == 0) {
    uVar2 = (**(code **)(*param_2 + 0x18))(param_2);
    if (uVar2 < uVar1) {
      return 0;
    }
    uVar4 = uVar4 - 1;
  }
  else if (uVar4 < (ulonglong)param_2[5]) {
    uVar4 = (ulonglong)*(int *)(param_2[4] + uVar4 * 4);
  }
  else {
    uVar4 = 0xffffffffffffffff;
  }
  if ((longlong)uVar4 < 0) {
    return 0;
  }
  uVar5 = 0;
  if (*(longlong *)(param_1 + 0x18) != -2) {
    uVar5 = *(ulonglong *)(param_1 + 0x18);
  }
  uVar3 = 0xfffffffffffff;
  if (uVar4 < 0xfffffffffffff) {
    uVar3 = uVar4;
  }
  uVar4 = 0xfff;
  if (uVar5 < 0xfff) {
    uVar4 = uVar5;
  }
  return uVar3 << 0xc | uVar4;
}

