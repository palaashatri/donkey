// requested: reg_finder_invalidate_cache
// resolved: reg_finder_invalidate_cache @ 1016043a0


void reg_finder_invalidate_cache(longlong *param_1,ulonglong param_2,longlong param_3,int param_4)

{
  longlong *plVar1;
  bool bVar2;
  char cVar3;
  byte extraout_var;
  longlong lVar4;
  longlong *plVar5;
  longlong *plVar6;
  undefined4 uStack_28;
  undefined4 uStack_24;
  undefined4 uStack_20;
  undefined4 uStack_1c;
  undefined4 uStack_18;
  undefined4 uStack_14;
  undefined4 uStack_10;
  undefined4 uStack_c;
  
  if (param_1[0x1b] != 0) {
    return;
  }
  if (param_2 != 0xffffffffffffffff) {
    if (param_3 != -1) {
      lVar4 = get_func(param_2);
      if (lVar4 == 0) {
        lVar4 = get_fchunk(param_3);
        bVar2 = lVar4 == 0;
      }
      else {
        get_func_chunknum(lVar4,param_3);
        bVar2 = (bool)(extraout_var >> 7 ^ 1);
      }
      if (bVar2 == false) {
        return;
      }
    }
    plVar1 = *(longlong **)param_1[0x19];
    plVar5 = (longlong *)plVar1[1];
    cVar3 = *(char *)((longlong)plVar5 + 0x19);
    plVar6 = plVar1;
    while (cVar3 == '\0') {
      if ((ulonglong)plVar5[4] < param_2) {
        plVar5 = plVar5 + 2;
      }
      else {
        plVar6 = plVar5;
      }
      plVar5 = (longlong *)*plVar5;
      cVar3 = *(char *)((longlong)plVar5 + 0x19);
    }
    if (plVar6 == plVar1) {
      return;
    }
    if (param_2 < (ulonglong)plVar6[4]) {
      return;
    }
    if (((param_3 != -1) && ((param_4 - 0x12U & 0xfffffffc) == 0)) && (param_4 != 0x14)) {
      (**(code **)(*param_1 + 8))(param_1,&uStack_28,param_3,param_4);
      *(undefined1 *)(param_1 + 0x1e) = 1;
      if (plVar6 != *(longlong **)param_1[0x19]) {
        do {
          if (plVar6[4] != param_2) break;
          if (*(char *)(*(longlong *)param_1[0x18] + 0x18 + plVar6[6] * 0x30) != '\x02') {
            uStack_18 = uStack_28;
            uStack_14 = uStack_24;
            uStack_10 = uStack_20;
            uStack_c = uStack_1c;
            cVar3 = FUN_101600e90(param_1,&uStack_18,(int)plVar6[5]);
            if (cVar3 != '\0') {
              *(undefined1 *)(param_1 + 0x1e) = 0;
              goto code_r0x000101600e2f;
            }
          }
          plVar1 = (longlong *)plVar6[2];
          if (*(char *)((longlong)plVar1 + 0x19) == '\0') {
            cVar3 = *(char *)(*plVar1 + 0x19);
            plVar6 = plVar1;
            plVar1 = (longlong *)*plVar1;
            while (cVar3 == '\0') {
              cVar3 = *(char *)(*plVar1 + 0x19);
              plVar6 = plVar1;
              plVar1 = (longlong *)*plVar1;
            }
          }
          else {
            cVar3 = *(char *)(plVar6[1] + 0x19);
            plVar5 = (longlong *)plVar6[1];
            plVar1 = plVar6;
            while ((plVar6 = plVar5, cVar3 == '\0' && (plVar1 == (longlong *)plVar6[2]))) {
              cVar3 = *(char *)(plVar6[1] + 0x19);
              plVar5 = (longlong *)plVar6[1];
              plVar1 = plVar6;
            }
          }
        } while (plVar6 != *(longlong **)param_1[0x19]);
      }
      *(undefined1 *)(param_1 + 0x1e) = 0;
      return;
    }
  }
code_r0x000101600e2f:
  plVar1 = (longlong *)param_1[0x18];
  if (*plVar1 != 0) {
    FUN_101602820(plVar1,0);
    qfree(*plVar1);
    *plVar1 = 0;
    plVar1[2] = 0;
  }
  plVar1[3] = 0;
  FUN_1015fc680(param_1[0x19]);
  return;
}

