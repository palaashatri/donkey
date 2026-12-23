// requested: del_sreg_range
// resolved: del_sreg_range @ 10010c9f0


ulonglong del_sreg_range(ulonglong param_1,int param_2)

{
  longlong *plVar1;
  code *pcVar2;
  byte bVar3;
  ulonglong *puVar4;
  ulonglong *puVar5;
  longlong lVar6;
  longlong *plVar7;
  ulonglong uVar8;
  longlong lVar9;
  
                    /* 0x10c9f0  304  del_sreg_range */
  plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  lVar6 = *(longlong *)(*plVar1 + 0x6c8);
  if (*(char *)(lVar6 + 0x78) == '\0') {
    if (under_debugger == '\0') {
      interr(0x538);
      pcVar2 = (code *)swi(3);
      uVar8 = (*pcVar2)();
      return uVar8;
    }
    pcVar2 = (code *)swi(3);
    uVar8 = (*pcVar2)();
    return uVar8;
  }
  uVar8 = (ulonglong)(param_2 - *(int *)(*(longlong *)(lVar6 + 8) + 0x44));
  if (*(ulonglong *)(lVar6 + 0x28) <= uVar8) {
    if (under_debugger == '\0') {
      interr(0x537);
      pcVar2 = (code *)swi(3);
      uVar8 = (*pcVar2)();
      return uVar8;
    }
    pcVar2 = (code *)swi(3);
    uVar8 = (*pcVar2)();
    return uVar8;
  }
  lVar9 = uVar8 * 0x40;
  *(int *)(*(longlong *)(lVar6 + 0x20) + 0x38 + lVar9) = param_2;
  plVar7 = (longlong *)(*(longlong *)(lVar6 + 0x20) + lVar9);
  puVar4 = (ulonglong *)func_0x000100109460(plVar7,param_1);
  if (((puVar4 == (ulonglong *)(plVar7[1] * 0x21 + *plVar7)) || (param_1 < *puVar4)) ||
     (puVar4[1] <= param_1)) {
    bVar3 = 0;
  }
  else {
    bVar3 = 0;
    if (*puVar4 == param_1) {
      puVar5 = (ulonglong *)FUN_10013ab00(plVar1 + 0xa7,param_1);
      if (*puVar5 != param_1) {
        uVar8 = puVar4[1];
        bVar3 = FUN_100106eb0(plVar7,param_1);
        if (bVar3 != 0) {
          lVar6 = FUN_1001078c0(plVar7,param_1 - 1);
          if (lVar6 != 0) {
            FUN_10010b140(plVar7,param_1 - 1,uVar8);
          }
          FUN_10006c370(0x3e,param_1,uVar8,param_2);
        }
      }
    }
  }
  return (ulonglong)bVar3;
}

