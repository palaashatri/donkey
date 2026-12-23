// requested: del_stkpnt
// resolved: del_stkpnt @ 100256a50


bool del_stkpnt(ulonglong *param_1,ulonglong param_2)

{
  ulonglong *puVar1;
  undefined8 uVar2;
  code *pcVar3;
  char cVar4;
  undefined1 uVar5;
  uint uVar6;
  ulonglong *puVar7;
  ulonglong uVar8;
  ulonglong uVar9;
  ulonglong *puVar10;
  
                    /* 0x256a50  305  del_stkpnt */
  uVar2 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  puVar7 = (ulonglong *)FUN_100253340();
  if ((puVar7 != (ulonglong *)0x0) && (*puVar7 == param_2)) {
    puVar1 = (ulonglong *)param_1[9];
    uVar8 = puVar7[1];
    uVar9 = (longlong)puVar7 - (longlong)puVar1 >> 4;
    puVar10 = puVar7 + 1;
    if (puVar7 != puVar1) {
      uVar8 = uVar8 - puVar7[-1];
    }
    uVar6 = *(int *)((longlong)param_1 + 0x44) - 1;
    *(uint *)((longlong)param_1 + 0x44) = uVar6;
    if (uVar6 == 0) {
      func_0x0001003afc60(puVar1);
      param_1[9] = 0;
    }
    else {
      func_0x0001015f0dc6(puVar7,puVar7 + 2,(uVar6 - uVar9) * 0x10);
      if (uVar9 < *(uint *)((longlong)param_1 + 0x44)) {
        do {
          *puVar10 = *puVar10 - uVar8;
          puVar10 = puVar10 + 2;
          uVar9 = uVar9 + 1;
        } while (uVar9 < *(uint *)((longlong)param_1 + 0x44));
      }
      if (param_2 <= *param_1) {
        FUN_1002524c0(uVar2,param_1);
      }
    }
    clr_abits(param_2,2);
    uVar8 = func_0x000100131b40();
    if ((uVar8 & 2) != 0) {
      FUN_100220650(uVar2,param_1,1);
      return true;
    }
    FUN_10021f940(uVar2,param_1,param_2,0xffffffffffffffff,0);
    cVar4 = FUN_100220650(uVar2,param_1,1);
    if (cVar4 != '\0') {
      if ((param_1[9] != 0) || (*(int *)((longlong)param_1 + 0x44) == 0)) {
        FUN_10006c370(0x2c,param_1);
        cVar4 = FUN_1002220a0(uVar2,param_1,0);
        return cVar4 != '\0';
      }
      if (under_debugger == '\0') {
        interr(0x5e0);
        pcVar3 = (code *)swi(3);
        uVar5 = (*pcVar3)();
        return (bool)uVar5;
      }
      pcVar3 = (code *)swi(3);
      uVar5 = (*pcVar3)();
      return (bool)uVar5;
    }
  }
  return false;
}

