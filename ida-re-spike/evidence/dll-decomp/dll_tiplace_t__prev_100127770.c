// requested: tiplace_t__prev
// resolved: tiplace_t__prev @ 100127770


bool tiplace_t__prev(longlong param_1,longlong *param_2)

{
  uint uVar1;
  longlong lVar2;
  char cVar3;
  uint uVar4;
  int iVar5;
  undefined8 uVar6;
  int iVar7;
  ulonglong uVar8;
  longlong lVar9;
  ulonglong uStackX_8;
  
                    /* 0x127770  1795  tiplace_t__prev */
  uVar1 = *(uint *)(param_1 + 0x10);
  uVar8 = (ulonglong)uVar1;
  if (*(longlong *)(param_1 + 0x18) == -2) {
    if (param_2[2] == 0) {
      uVar4 = (**(code **)(*param_2 + 0x18))(param_2);
      if (uVar4 < uVar1) {
        return false;
      }
      lVar9 = uVar8 - 1;
    }
    else if (uVar8 < (ulonglong)param_2[5]) {
      lVar9 = (longlong)*(int *)(param_2[4] + uVar8 * 4);
    }
    else {
      lVar9 = -1;
    }
    if (lVar9 < 1) {
      return false;
    }
    uVar8 = lVar9 - 1;
    if (param_2[2] == 0) {
      iVar5 = (**(code **)(*param_2 + 0x18))(param_2);
      iVar7 = 0;
      if (uVar8 < (ulonglong)(longlong)iVar5) {
        iVar7 = (int)lVar9;
      }
    }
    else if (uVar8 < (ulonglong)param_2[2]) {
      iVar7 = *(int *)(param_2[1] + uVar8 * 4);
    }
    else {
      iVar7 = 0;
    }
    if (iVar7 == 0) {
      return false;
    }
    *(int *)(param_1 + 0x10) = iVar7;
    *(undefined8 *)(param_1 + 0x18) = 0xffffffffffffffff;
    *(undefined4 *)(param_1 + 8) = 0xffffffff;
    return iVar7 != 0;
  }
  uVar6 = FUN_100123470(*(undefined8 *)(lRam0000000101fddb40 + 0x658));
  lVar9 = FUN_1001232c0(uVar6,param_2,uVar8,1);
  if (lVar9 != 0) {
    lVar2 = *(longlong *)(param_1 + 0x18);
    cVar3 = FUN_100123cc0(lVar9,&uStackX_8);
    if (cVar3 != '\0') {
      if (lVar2 == -1) {
        uVar8 = uStackX_8;
        goto code_r0x0001001278b0;
      }
      if (lVar2 != 0) {
        uVar8 = lVar2 - 1U;
        if (uStackX_8 < lVar2 - 1U) {
          uVar8 = uStackX_8;
        }
        goto code_r0x0001001278b0;
      }
    }
  }
  uVar8 = 0xfffffffffffffffe;
code_r0x0001001278b0:
  *(ulonglong *)(param_1 + 0x18) = uVar8;
  return true;
}

