// requested: func_has_stkframe_hole
// resolved: func_has_stkframe_hole @ 100270d70


undefined8 func_has_stkframe_hole(longlong param_1,longlong *param_2)

{
  ushort uVar1;
  undefined8 uVar2;
  byte bVar3;
  int iVar4;
  uint uVar5;
  int iVar6;
  longlong lVar7;
  longlong lVar8;
  int *piVar9;
  int iVar10;
  ulonglong uVar11;
  uint uVar12;
  longlong lVar13;
  undefined4 auStackX_20 [2];
  
                    /* 0x270d70  501  func_has_stkframe_hole */
  uVar2 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  iVar4 = FUN_100190080();
  if (iVar4 == -1) {
    return 0;
  }
  if (param_1 == -1) {
    return 0;
  }
  bVar3 = getinf(0x39);
  if ((bVar3 & 0xf) != 6) {
    return 0;
  }
  uVar11 = 0;
  if (param_2[1] != 0) {
    piVar9 = (int *)*param_2;
    iVar10 = 0;
    while (*piVar9 == 0) {
      iVar10 = iVar10 + 1;
      piVar9 = piVar9 + 0x14;
      if ((ulonglong)param_2[1] <= (ulonglong)(longlong)iVar10) {
        return 0;
      }
    }
  }
  lVar7 = FUN_10021b5c0(uVar2,param_1);
  if (lVar7 == 0) {
    return 0;
  }
  uVar12 = 0xffffffff;
  iVar10 = 0;
  if (param_2[1] != 0) {
    lVar13 = 0;
    do {
      lVar8 = *param_2;
      if (*(int *)(lVar8 + lVar13) == 1) {
        uVar5 = *(uint *)(lVar8 + 8 + lVar13);
        if ((-1 < (int)uVar5) && ((uVar12 == 0xffffffff || (uVar5 < uVar12)))) {
          uVar12 = -iVar4 & uVar5;
        }
        lVar8 = func_0x0001000e1ea0(auStackX_20,*(undefined8 *)(lVar8 + 0x40 + lVar13),0);
        if (lVar8 == -1) {
          return 0xffffffffffffff00;
        }
        if ((*(byte *)(param_2 + 0xb) & 0xf0) == 0xc0) {
          uVar5 = *(uint *)((longlong)param_2 + 0x1c);
        }
        else {
          uVar5 = (uint)(*(byte *)(param_2 + 0xb) & 0xf0);
        }
        if (uVar5 < 0x11) {
          getinf(99);
        }
        iVar6 = FUN_100267430(auStackX_20[0],iVar4);
        uVar11 = uVar11 + lVar8 + (longlong)(int)(iVar6 - 1U) & (longlong)(int)~(iVar6 - 1U);
      }
      iVar10 = iVar10 + 1;
      lVar13 = lVar13 + 0x50;
    } while ((ulonglong)(longlong)iVar10 < (ulonglong)param_2[1]);
    if ((uVar12 != 0xffffffff) &&
       (uVar1 = *(ushort *)(lVar7 + 0x28), iVar4 = FUN_100252e40(uVar2,lVar7),
       iVar4 + (uint)uVar1 < uVar12)) {
      return 1;
    }
  }
  if (uVar11 < *(ulonglong *)(lVar7 + 0x30)) {
    return 1;
  }
  return 0;
}

