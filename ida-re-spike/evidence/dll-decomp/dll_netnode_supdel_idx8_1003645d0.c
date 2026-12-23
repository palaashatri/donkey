// requested: netnode_supdel_idx8
// resolved: netnode_supdel_idx8 @ 1003645d0


/* WARNING: Removing unreachable block (ram,0x00010036bc01) */
/* WARNING: Removing unreachable block (ram,0x00010036bc12) */

ulonglong netnode_supdel_idx8(longlong param_1,undefined1 param_2,uint param_3)

{
  ushort *puVar1;
  longlong *plVar2;
  code *pcVar3;
  char cVar4;
  byte bVar5;
  uint uVar6;
  ulonglong in_RAX;
  longlong lVar7;
  ulonglong uVar8;
  longlong lStack_28;
  undefined8 uStack_20;
  undefined8 uStack_18;
  
                    /* 0x3645d0  1205  netnode_supdel_idx8 */
  plVar2 = *(longlong **)(lRam0000000101fddb40 + 0x6a8);
  if (param_1 == -1) {
    uVar8 = in_RAX & 0xffffffffffffff00;
  }
  else {
    if (((param_3 & 0x100) != 0) && (pcRam0000000101fe5b28 != (code *)0x0)) {
      param_2 = (*pcRam0000000101fe5b28)(param_2);
    }
    puVar1 = (ushort *)((longlong)plVar2 + 0x35);
    *puVar1 = 10;
    lVar7 = func_0x0001003b3bd0(param_1);
    plVar2[7] = lVar7;
    *(char *)(plVar2 + 8) = (char)param_3;
    uVar6 = *puVar1 + 1;
    if ((uVar6 & 0xffff) != uVar6) {
      abort();
      pcVar3 = (code *)swi(3);
      uVar8 = (*pcVar3)();
      return uVar8;
    }
    *puVar1 = (ushort)uVar6;
    *(undefined1 *)((longlong)plVar2 + 0x41) = param_2;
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

