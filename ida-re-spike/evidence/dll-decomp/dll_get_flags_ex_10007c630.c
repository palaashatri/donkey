// requested: get_flags_ex
// resolved: get_flags_ex @ 10007c630


ulonglong get_flags_ex(ulonglong param_1,uint param_2)

{
  uint *puVar1;
  longlong *plVar2;
  longlong lVar3;
  byte bVar4;
  char cVar5;
  int iVar6;
  longlong lVar7;
  longlong *plVar8;
  longlong *plVar9;
  ulonglong uVar10;
  
                    /* 0x7c630  624  get_flags_ex */
  lVar3 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  if (param_1 == 0xffffffffffffffff) {
code_r0x00010006da28:
    uVar10 = 0;
  }
  else {
    FUN_1000721a0(lVar3,param_1,0);
    puVar1 = *(uint **)(lVar3 + 0x328);
    if (puVar1 < (uint *)0xfffffffffffffffe) {
      if ((*(ulonglong *)(lVar3 + 800) != param_1) || (puVar1 == (uint *)0x0))
      goto code_r0x00010006da28;
      uVar10 = (ulonglong)*puVar1;
    }
    else if (*(ulonglong *)(lVar3 + 800) == param_1) {
      uVar10 = (ulonglong)*(uint *)(*(longlong *)(lVar3 + 0x308) + 0x30);
    }
    else {
      bVar4 = func_0x0001000720d0(lVar3,param_1);
      uVar10 = (ulonglong)bVar4 << 9;
      if ((*(longlong *)(lVar3 + 0x3b0) != 0) &&
         (lVar7 = rangeset_t_find_range(lVar3 + 0x3a8,param_1), lVar7 != 0)) {
        uVar10 = uVar10 | 0x100;
      }
    }
    if ((param_2 & 3) == 0) {
      uVar10 = uVar10 & 0xfffffffffffffe00;
    }
    else if (((((param_2 & 2) == 0) && (cVar5 = func_0x0001000c07f0(lVar3), cVar5 != '\0')) &&
             (lVar7 = FUN_1000bfad0(lVar3,param_1), lVar7 != 0)) &&
            (iVar6 = FUN_1000bfe40(lVar3,0,param_1), 0 < iVar6)) {
      uVar10 = uVar10 | 0x100;
    }
    if ((param_2 & 4) == 0) {
      plVar2 = *(longlong **)(lVar3 + 0x4f8);
      plVar8 = (longlong *)plVar2[1];
      cVar5 = *(char *)((longlong)plVar8 + 0x19);
      plVar9 = plVar2;
      while (cVar5 == '\0') {
        if ((ulonglong)plVar8[4] < param_1) {
          plVar8 = plVar8 + 2;
        }
        else {
          plVar9 = plVar8;
        }
        plVar8 = (longlong *)*plVar8;
        cVar5 = *(char *)((longlong)plVar8 + 0x19);
      }
      if (((*(char *)((longlong)plVar9 + 0x19) == '\0') && ((ulonglong)plVar9[4] <= param_1)) &&
         (plVar9 != plVar2)) {
        uVar10 = uVar10 | (ulonglong)*(uint *)(plVar9 + 5) << 0x20;
      }
    }
  }
  return uVar10;
}

