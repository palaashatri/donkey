// requested: invalidate_regfinder_xrefs_cache
// resolved: invalidate_regfinder_xrefs_cache @ 101603e80


void invalidate_regfinder_xrefs_cache(ulonglong param_1,int param_2)

{
  char cVar1;
  longlong lVar2;
  longlong *plVar3;
  longlong *plVar4;
  undefined8 uVar5;
  longlong *plVar6;
  
                    /* 0x1603e80  971  invalidate_regfinder_xrefs_cache */
  lVar2 = *(longlong *)(lRam0000000101fddb40 + 0x120);
  if ((lVar2 != 0) && ((*(byte *)(lVar2 + 0x14) & 2) != 0)) {
    if (param_1 == 0xffffffffffffffff) {
      plVar3 = *(longlong **)(lVar2 + 0xe8);
      lVar2 = *plVar3;
      cVar1 = *(char *)((longlong)*(longlong **)(lVar2 + 8) + 0x19);
      plVar4 = *(longlong **)(lVar2 + 8);
      while (cVar1 == '\0') {
        FUN_10002a4c0(plVar3,plVar3,plVar4[2]);
        plVar6 = (longlong *)*plVar4;
        func_0x0001015ef9d4(plVar4,0x30);
        plVar4 = plVar6;
        cVar1 = *(char *)((longlong)plVar6 + 0x19);
      }
      *(longlong *)(lVar2 + 8) = lVar2;
      *(longlong *)lVar2 = lVar2;
      *(longlong *)(lVar2 + 0x10) = lVar2;
      plVar3[1] = 0;
      return;
    }
    if (param_2 != 3) {
      plVar3 = (longlong *)**(longlong **)(lVar2 + 0xe8);
      plVar4 = (longlong *)plVar3[1];
      cVar1 = *(char *)((longlong)plVar4 + 0x19);
      plVar6 = plVar3;
      while (cVar1 == '\0') {
        if ((ulonglong)plVar4[4] < param_1) {
          plVar4 = plVar4 + 2;
        }
        else {
          plVar6 = plVar4;
        }
        plVar4 = (longlong *)*plVar4;
        cVar1 = *(char *)((longlong)plVar4 + 0x19);
      }
      if (((*(char *)((longlong)plVar6 + 0x19) == '\0') && ((ulonglong)plVar6[4] <= param_1)) &&
         (plVar6 != plVar3)) {
        if (param_2 == 2) {
          *(undefined1 *)(plVar6 + 5) = 1;
          return;
        }
        uVar5 = FUN_10002ac30(*(longlong **)(lVar2 + 0xe8));
        func_0x0001015ef9d4(uVar5,0x30);
      }
    }
  }
  return;
}

