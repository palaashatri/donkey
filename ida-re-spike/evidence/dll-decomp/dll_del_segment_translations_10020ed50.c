// requested: del_segment_translations
// resolved: del_segment_translations @ 10020ed50


/* WARNING: Removing unreachable block (ram,0x00010036bbb9) */
/* WARNING: Removing unreachable block (ram,0x00010036bbc5) */
/* WARNING: Removing unreachable block (ram,0x00010036bbef) */
/* WARNING: Removing unreachable block (ram,0x00010036bbf8) */

ulonglong del_segment_translations(void)

{
  ushort *puVar1;
  longlong *plVar2;
  code *pcVar3;
  char cVar4;
  byte bVar5;
  uint uVar6;
  longlong lVar7;
  ulonglong uVar8;
  undefined8 uVar9;
  longlong lStack_28;
  undefined8 uStack_20;
  undefined8 uStack_18;
  
                    /* 0x20ed50  300  del_segment_translations */
  lVar7 = ea2node();
  plVar2 = *(longlong **)(lRam0000000101fddb40 + 0x6a8);
  if (lVar7 == -1) {
    uVar8 = 0xffffffffffffff00;
  }
  else {
    puVar1 = (ushort *)((longlong)plVar2 + 0x35);
    *puVar1 = 10;
    lVar7 = func_0x0001003b3bd0(lVar7);
    plVar2[7] = lVar7;
    *(undefined1 *)(plVar2 + 8) = 0x53;
    uVar6 = *puVar1 + 8;
    if ((uVar6 & 0xffff) != uVar6) {
      abort();
      pcVar3 = (code *)swi(3);
      uVar8 = (*pcVar3)();
      return uVar8;
    }
    *puVar1 = (ushort)uVar6;
    uVar9 = func_0x0001003b3bd0(0x11);
    *(undefined8 *)((longlong)plVar2 + 0x41) = uVar9;
    lVar7 = *plVar2;
    if ((*(char *)(lVar7 + 0x1764) == '\0') || (cVar4 = must_journal(), cVar4 == '\0')) {
      bVar5 = FUN_101609c30(lVar7,puVar1,0);
    }
    else {
      lStack_28 = 0;
      uStack_20 = 0;
      uStack_18 = 0;
      bVar5 = FUN_101609c30(lVar7,puVar1,&lStack_28);
      if (bVar5 != 0) {
        func_0x00010010e9f0(1,lStack_28,uStack_20);
      }
      if (lStack_28 != 0) {
        uStack_20 = 0;
        func_0x0001003afc60();
      }
    }
    uVar8 = (ulonglong)bVar5;
  }
  return uVar8;
}

