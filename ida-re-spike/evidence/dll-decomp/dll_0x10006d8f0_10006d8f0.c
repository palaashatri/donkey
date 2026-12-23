// requested: 0x10006d8f0
// resolved: FUN_10006d8f0 @ 10006d8f0


ulonglong FUN_10006d8f0(longlong param_1,ulonglong param_2,uint param_3)

{
  uint *puVar1;
  longlong *plVar2;
  byte bVar3;
  char cVar4;
  int iVar5;
  longlong lVar6;
  longlong *plVar7;
  longlong *plVar8;
  ulonglong uVar9;
  
  if (param_2 == 0xffffffffffffffff) {
code_r0x00010006da28:
    uVar9 = 0;
  }
  else {
    FUN_1000721a0(param_1,param_2,0);
    puVar1 = *(uint **)(param_1 + 0x328);
    if (puVar1 < (uint *)0xfffffffffffffffe) {
      if ((*(ulonglong *)(param_1 + 800) != param_2) || (puVar1 == (uint *)0x0))
      goto code_r0x00010006da28;
      uVar9 = (ulonglong)*puVar1;
    }
    else if (*(ulonglong *)(param_1 + 800) == param_2) {
      uVar9 = (ulonglong)*(uint *)(*(longlong *)(param_1 + 0x308) + 0x30);
    }
    else {
      bVar3 = func_0x0001000720d0(param_1,param_2);
      uVar9 = (ulonglong)bVar3 << 9;
      if ((*(longlong *)(param_1 + 0x3b0) != 0) &&
         (lVar6 = rangeset_t_find_range(param_1 + 0x3a8,param_2), lVar6 != 0)) {
        uVar9 = uVar9 | 0x100;
      }
    }
    if ((param_3 & 3) == 0) {
      uVar9 = uVar9 & 0xfffffffffffffe00;
    }
    else if (((((param_3 & 2) == 0) && (cVar4 = func_0x0001000c07f0(param_1), cVar4 != '\0')) &&
             (lVar6 = FUN_1000bfad0(param_1,param_2), lVar6 != 0)) &&
            (iVar5 = FUN_1000bfe40(param_1,0,param_2), 0 < iVar5)) {
      uVar9 = uVar9 | 0x100;
    }
    if ((param_3 & 4) == 0) {
      plVar2 = *(longlong **)(param_1 + 0x4f8);
      plVar7 = (longlong *)plVar2[1];
      cVar4 = *(char *)((longlong)plVar7 + 0x19);
      plVar8 = plVar2;
      while (cVar4 == '\0') {
        if ((ulonglong)plVar7[4] < param_2) {
          plVar7 = plVar7 + 2;
        }
        else {
          plVar8 = plVar7;
        }
        plVar7 = (longlong *)*plVar7;
        cVar4 = *(char *)((longlong)plVar7 + 0x19);
      }
      if (((*(char *)((longlong)plVar8 + 0x19) == '\0') && ((ulonglong)plVar8[4] <= param_2)) &&
         (plVar8 != plVar2)) {
        uVar9 = uVar9 | (ulonglong)*(uint *)(plVar8 + 5) << 0x20;
      }
    }
  }
  return uVar9;
}

