// requested: invalidate_regfinder_cache
// resolved: invalidate_regfinder_cache @ 101603de0


void invalidate_regfinder_cache(ulonglong param_1,longlong param_2,int param_3)

{
  longlong *plVar1;
  longlong *plVar2;
  bool bVar3;
  char cVar4;
  byte extraout_var;
  longlong lVar5;
  longlong *plVar6;
  longlong *plVar7;
  undefined4 uStack_28;
  undefined4 uStack_24;
  undefined4 uStack_20;
  undefined4 uStack_1c;
  undefined4 uStack_18;
  undefined4 uStack_14;
  undefined4 uStack_10;
  undefined4 uStack_c;
  
                    /* 0x1603de0  970  invalidate_regfinder_cache */
  plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x120);
  if (plVar1 == (longlong *)0x0) {
    return;
  }
  if (param_1 == 0xffffffffffffffff) {
    if (plVar1[0x1b] != 0) {
      return;
    }
    plVar2 = (longlong *)plVar1[0x18];
    if (*plVar2 != 0) {
      FUN_101602820(plVar2,0);
      func_0x0001003afc60(*plVar2);
      *plVar2 = 0;
      plVar2[2] = 0;
    }
    plVar2[3] = 0;
    plVar1 = (longlong *)plVar1[0x19];
    lVar5 = *plVar1;
    cVar4 = *(char *)((longlong)*(longlong **)(lVar5 + 8) + 0x19);
    plVar2 = *(longlong **)(lVar5 + 8);
    while (cVar4 == '\0') {
      FUN_1015fa4b0(plVar1,plVar1,plVar2[2]);
      plVar6 = (longlong *)*plVar2;
      func_0x0001015ef9d4(plVar2,0x40);
      plVar2 = plVar6;
      cVar4 = *(char *)((longlong)plVar6 + 0x19);
    }
    *(longlong *)(lVar5 + 8) = lVar5;
    *(longlong *)lVar5 = lVar5;
    *(longlong *)(lVar5 + 0x10) = lVar5;
    plVar1[1] = 0;
    return;
  }
  if (plVar1[0x1b] != 0) {
    return;
  }
  if (param_1 != 0xffffffffffffffff) {
    if (param_2 != -1) {
      lVar5 = get_func(param_1);
      if (lVar5 == 0) {
        lVar5 = get_fchunk(param_2);
        bVar3 = lVar5 == 0;
      }
      else {
        get_func_chunknum(lVar5,param_2);
        bVar3 = (bool)(extraout_var >> 7 ^ 1);
      }
      if (bVar3 == false) {
        return;
      }
    }
    plVar2 = *(longlong **)plVar1[0x19];
    plVar6 = (longlong *)plVar2[1];
    cVar4 = *(char *)((longlong)plVar6 + 0x19);
    plVar7 = plVar2;
    while (cVar4 == '\0') {
      if ((ulonglong)plVar6[4] < param_1) {
        plVar6 = plVar6 + 2;
      }
      else {
        plVar7 = plVar6;
      }
      plVar6 = (longlong *)*plVar6;
      cVar4 = *(char *)((longlong)plVar6 + 0x19);
    }
    if (plVar7 == plVar2) {
      return;
    }
    if (param_1 < (ulonglong)plVar7[4]) {
      return;
    }
    if (((param_2 != -1) && ((param_3 - 0x12U & 0xfffffffc) == 0)) && (param_3 != 0x14)) {
      (**(code **)(*plVar1 + 8))(plVar1,&uStack_28,param_2,param_3);
      *(undefined1 *)(plVar1 + 0x1e) = 1;
      if (plVar7 != *(longlong **)plVar1[0x19]) {
        do {
          if (plVar7[4] != param_1) break;
          if (*(char *)(*(longlong *)plVar1[0x18] + 0x18 + plVar7[6] * 0x30) != '\x02') {
            uStack_18 = uStack_28;
            uStack_14 = uStack_24;
            uStack_10 = uStack_20;
            uStack_c = uStack_1c;
            cVar4 = FUN_101600e90(plVar1,&uStack_18,(int)plVar7[5]);
            if (cVar4 != '\0') {
              *(undefined1 *)(plVar1 + 0x1e) = 0;
              goto code_r0x000101600e2f;
            }
          }
          plVar2 = (longlong *)plVar7[2];
          if (*(char *)((longlong)plVar2 + 0x19) == '\0') {
            cVar4 = *(char *)(*plVar2 + 0x19);
            plVar7 = plVar2;
            plVar2 = (longlong *)*plVar2;
            while (cVar4 == '\0') {
              cVar4 = *(char *)(*plVar2 + 0x19);
              plVar7 = plVar2;
              plVar2 = (longlong *)*plVar2;
            }
          }
          else {
            cVar4 = *(char *)(plVar7[1] + 0x19);
            plVar6 = (longlong *)plVar7[1];
            plVar2 = plVar7;
            while ((plVar7 = plVar6, cVar4 == '\0' && (plVar2 == (longlong *)plVar7[2]))) {
              cVar4 = *(char *)(plVar7[1] + 0x19);
              plVar6 = (longlong *)plVar7[1];
              plVar2 = plVar7;
            }
          }
        } while (plVar7 != *(longlong **)plVar1[0x19]);
      }
      *(undefined1 *)(plVar1 + 0x1e) = 0;
      return;
    }
  }
code_r0x000101600e2f:
  plVar2 = (longlong *)plVar1[0x18];
  if (*plVar2 != 0) {
    FUN_101602820(plVar2,0);
    func_0x0001003afc60(*plVar2);
    *plVar2 = 0;
    plVar2[2] = 0;
  }
  plVar2[3] = 0;
  FUN_1015fc680(plVar1[0x19]);
  return;
}

