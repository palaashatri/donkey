// requested: calc_thunk_func_target
// resolved: calc_thunk_func_target @ 1002232d0


ulonglong calc_thunk_func_target(ulonglong *param_1,undefined8 *param_2)

{
  ulonglong uVar1;
  longlong lVar2;
  code *pcVar3;
  bool bVar4;
  char cVar5;
  int iVar6;
  undefined4 uVar7;
  ulonglong uVar8;
  ulonglong *puVar9;
  ulonglong uVar10;
  undefined8 *puVar11;
  ulonglong uStackX_10;
  undefined8 uStackX_20;
  ulonglong uStack_38;
  char cStack_30;
  
                    /* 0x2232d0  145  calc_thunk_func_target */
  lVar2 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  if ((int)param_1[0x10] < 1) {
    uVar10 = *param_1;
    uVar1 = param_1[1];
    uVar8 = FUN_10006dd90(lVar2,uVar10);
    uStackX_10 = 0xffffffffffffffff;
    puVar11 = &uStackX_20;
    if (param_2 != (undefined8 *)0x0) {
      puVar11 = param_2;
    }
    *puVar11 = 0xffffffffffffffff;
    iVar6 = FUN_10004bce0(0x37,param_1,&uStackX_10);
    if (uVar1 < param_1[1]) {
      uVar7 = FUN_10013a9d0(lVar2 + 0x588,uVar10);
      puVar9 = (ulonglong *)FUN_10013aea0(lVar2 + 0x588,uVar7);
      if ((puVar9 != (ulonglong *)0x0) && (*puVar9 < param_1[1])) {
        param_1[1] = *puVar9;
      }
    }
    bVar4 = true;
    if (iVar6 == 0) {
      if ((param_1[1] == uVar8) && (cStack_30 = FUN_100091270(lVar2,uVar10,1), cStack_30 == '\0')) {
        uStack_38 = 0xffffffffffffffff;
        FUN_1000b29f0(lVar2,&uStack_38,uVar10);
        if (uStack_38 != uVar8) {
          uStackX_10 = uStack_38;
          cVar5 = FUN_1000b2ce0(lVar2,&uStack_38,uVar10);
          if (cVar5 == '\0') goto code_r0x00010021708f;
        }
      }
    }
    else {
      if (iVar6 == 1) {
code_r0x00010021708f:
        if ((uStackX_10 < *param_1) || (param_1[1] <= uStackX_10)) {
          bVar4 = false;
        }
        if (bVar4) {
          return 0xffffffffffffffff;
        }
        return uStackX_10;
      }
      if (-1 < iVar6) {
        if (under_debugger == '\0') {
          interr(0x575);
          pcVar3 = (code *)swi(3);
          uVar10 = (*pcVar3)();
          return uVar10;
        }
        pcVar3 = (code *)swi(3);
        uVar10 = (*pcVar3)();
        return uVar10;
      }
    }
  }
  else if (param_2 != (undefined8 *)0x0) {
    *param_2 = 0xffffffffffffffff;
  }
  return 0xffffffffffffffff;
}

