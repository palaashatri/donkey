// requested: del_source_linnum
// resolved: del_source_linnum @ 1001e6fb0


/* WARNING: Removing unreachable block (ram,0x00010036bbb9) */
/* WARNING: Removing unreachable block (ram,0x00010036bbc5) */
/* WARNING: Removing unreachable block (ram,0x00010036bbef) */
/* WARNING: Removing unreachable block (ram,0x00010036bbf8) */

ulonglong del_source_linnum(undefined8 param_1)

{
  ushort *puVar1;
  longlong *plVar2;
  code *pcVar3;
  char cVar4;
  byte bVar5;
  uint uVar6;
  ulonglong uVar7;
  longlong lVar8;
  undefined8 uVar9;
  longlong lStack_28;
  undefined8 uStack_20;
  undefined8 uStack_18;
  
                    /* 0x1e6fb0  302  del_source_linnum */
  uVar7 = func_0x00010007c440();
  if ((uVar7 & 1) == 0) {
    return uVar7;
  }
  clr_abits(param_1,1);
  lVar8 = ea2node(param_1);
  plVar2 = *(longlong **)(lRam0000000101fddb40 + 0x6a8);
  if (lVar8 == -1) {
    uVar7 = 0xffffffffffffff00;
  }
  else {
    puVar1 = (ushort *)((longlong)plVar2 + 0x35);
    *puVar1 = 10;
    lVar8 = func_0x0001003b3bd0(lVar8);
    plVar2[7] = lVar8;
    *(undefined1 *)(plVar2 + 8) = 0x41;
    uVar6 = *puVar1 + 8;
    if ((uVar6 & 0xffff) != uVar6) {
      abort();
      pcVar3 = (code *)swi(3);
      uVar7 = (*pcVar3)();
      return uVar7;
    }
    *puVar1 = (ushort)uVar6;
    uVar9 = func_0x0001003b3bd0(9);
    *(undefined8 *)((longlong)plVar2 + 0x41) = uVar9;
    lVar8 = *plVar2;
    if ((*(char *)(lVar8 + 0x1764) == '\0') || (cVar4 = must_journal(), cVar4 == '\0')) {
      bVar5 = FUN_101609c30(lVar8,puVar1,0);
    }
    else {
      lStack_28 = 0;
      uStack_20 = 0;
      uStack_18 = 0;
      bVar5 = FUN_101609c30(lVar8,puVar1,&lStack_28);
      if (bVar5 != 0) {
        func_0x00010010e9f0(1,lStack_28,uStack_20);
      }
      if (lStack_28 != 0) {
        uStack_20 = 0;
        func_0x0001003afc60();
      }
    }
    uVar7 = (ulonglong)bVar5;
  }
  return uVar7;
}

