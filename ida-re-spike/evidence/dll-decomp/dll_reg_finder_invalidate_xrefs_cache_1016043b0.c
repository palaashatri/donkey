// requested: reg_finder_invalidate_xrefs_cache
// resolved: reg_finder_invalidate_xrefs_cache @ 1016043b0


void reg_finder_invalidate_xrefs_cache(longlong param_1,ulonglong param_2,int param_3)

{
  char cVar1;
  longlong *plVar2;
  longlong lVar3;
  longlong *plVar4;
  undefined8 uVar5;
  longlong *plVar6;
  
                    /* 0x16043b0  1525  reg_finder_invalidate_xrefs_cache */
  if ((*(byte *)(param_1 + 0x14) & 2) != 0) {
    if (param_2 == 0xffffffffffffffff) {
      plVar2 = *(longlong **)(param_1 + 0xe8);
      lVar3 = *plVar2;
      cVar1 = *(char *)((longlong)*(longlong **)(lVar3 + 8) + 0x19);
      plVar4 = *(longlong **)(lVar3 + 8);
      while (cVar1 == '\0') {
        FUN_10002a4c0(plVar2,plVar2,plVar4[2]);
        plVar6 = (longlong *)*plVar4;
        func_0x0001015ef9d4(plVar4,0x30);
        plVar4 = plVar6;
        cVar1 = *(char *)((longlong)plVar6 + 0x19);
      }
      *(longlong *)(lVar3 + 8) = lVar3;
      *(longlong *)lVar3 = lVar3;
      *(longlong *)(lVar3 + 0x10) = lVar3;
      plVar2[1] = 0;
      return;
    }
    if (param_3 != 3) {
      plVar2 = (longlong *)**(longlong **)(param_1 + 0xe8);
      plVar4 = (longlong *)plVar2[1];
      cVar1 = *(char *)((longlong)plVar4 + 0x19);
      plVar6 = plVar2;
      while (cVar1 == '\0') {
        if ((ulonglong)plVar4[4] < param_2) {
          plVar4 = plVar4 + 2;
        }
        else {
          plVar6 = plVar4;
        }
        plVar4 = (longlong *)*plVar4;
        cVar1 = *(char *)((longlong)plVar4 + 0x19);
      }
      if (((*(char *)((longlong)plVar6 + 0x19) == '\0') && ((ulonglong)plVar6[4] <= param_2)) &&
         (plVar6 != plVar2)) {
        if (param_3 == 2) {
          *(undefined1 *)(plVar6 + 5) = 1;
          return;
        }
        uVar5 = FUN_10002ac30(*(longlong **)(param_1 + 0xe8));
        func_0x0001015ef9d4(uVar5,0x30);
      }
    }
  }
  return;
}

