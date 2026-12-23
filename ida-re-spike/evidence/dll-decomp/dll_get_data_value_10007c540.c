// requested: get_data_value
// resolved: get_data_value @ 10007c540


undefined8 get_data_value(ulonglong *param_1,longlong param_2,ulonglong param_3)

{
  undefined8 uVar1;
  ulonglong uVar2;
  ulonglong uVar3;
  ulonglong auStack_18 [2];
  
                    /* 0x7c540  560  get_data_value */
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  uVar2 = FUN_10006d8f0(uVar1,param_2,1);
  if ((uVar2 >> 8 & 1) == 0) {
    return 0;
  }
  if (param_3 == 0) {
    param_3 = FUN_10006cf10(uVar1,param_2,uVar2,0);
  }
  if (((param_3 - 1 & 0xfffffffffffffffc) == 0) && (param_3 != 3)) {
    uVar2 = 1;
    if (param_3 < 2) goto code_r0x00010006d2a1;
  }
  else {
    if (param_3 != 8) {
      return 0;
    }
    uVar2 = 1;
  }
  do {
    uVar3 = FUN_10006d8f0(uVar1,uVar2 + param_2,1);
    if ((uVar3 >> 8 & 1) == 0) {
      return 0;
    }
    uVar2 = uVar2 + 1;
  } while (uVar2 < param_3);
code_r0x00010006d2a1:
  if (param_1 != (ulonglong *)0x0) {
    if (param_3 == 1) {
      FUN_10006f6a0(uVar1,auStack_18,param_2);
      *param_1 = auStack_18[0];
    }
    else {
      if (param_3 == 2) {
        uVar2 = FUN_10006f950(uVar1,param_2);
        *param_1 = uVar2;
        return 1;
      }
      if (param_3 == 4) {
        uVar2 = FUN_10006f7d0(uVar1,param_2);
        *param_1 = uVar2;
        return 1;
      }
      if (param_3 == 8) {
        uVar2 = FUN_10006e4e0(uVar1,param_2);
        *param_1 = uVar2;
        return 1;
      }
    }
  }
  return 1;
}

