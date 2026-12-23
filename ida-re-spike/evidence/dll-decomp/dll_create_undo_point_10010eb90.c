// requested: create_undo_point
// resolved: create_undo_point @ 10010eb90


undefined8 create_undo_point(undefined8 param_1,undefined8 param_2)

{
  longlong *plVar1;
  longlong *plVar2;
  undefined8 *puVar3;
  code *pcVar4;
  char cVar5;
  undefined1 uVar6;
  longlong *plVar7;
  undefined8 uVar8;
  undefined8 *puVar9;
  
                    /* 0x10eb90  248  create_undo_point */
  puVar3 = *(undefined8 **)(lRam0000000101fddb40 + 0x718);
  if (((puVar3[0xb] == 0) || (puVar3[0xc] == 0)) ||
     ((*(char *)(puVar3 + 0xe) == '\0' && (cVar5 = func_0x0001000eeca0(), cVar5 == '\0')))) {
    uVar8 = 0;
  }
  else {
    if (*(int *)((longlong)puVar3 + 0x74) != 0) {
      if (under_debugger == '\0') {
        interr(0x6dd);
        pcVar4 = (code *)swi(3);
        uVar8 = (*pcVar4)();
        return uVar8;
      }
      pcVar4 = (code *)swi(3);
      uVar8 = (*pcVar4)();
      return uVar8;
    }
    FUN_10021a2c0(*puVar3);
    plVar7 = (longlong *)puVar3[4];
    plVar1 = puVar3 + 1;
    if ((plVar7 != plVar1) && (plVar7[6] != 0)) {
      plVar2 = plVar7 + 5;
      if (plVar7 == (longlong *)*plVar1) {
        FUN_10010e0b0(puVar3,plVar7[6]);
      }
      else {
        puVar9 = (undefined8 *)plVar7[1];
        FUN_1000497a0(puVar9 + 2,*plVar2);
        plVar7 = (longlong *)*puVar9;
      }
      FUN_1000533f0(plVar2);
    }
    while (plVar7 != plVar1) {
      if ((ulonglong)puVar3[0xd] < (ulonglong)(plVar7[6] + plVar7[3])) {
        if (under_debugger == '\0') {
          interr(0x6df);
          pcVar4 = (code *)swi(3);
          uVar8 = (*pcVar4)();
          return uVar8;
        }
        pcVar4 = (code *)swi(3);
        uVar8 = (*pcVar4)();
        return uVar8;
      }
      puVar3[0xd] = puVar3[0xd] - (plVar7[6] + plVar7[3]);
      plVar2 = (longlong *)*plVar7;
      *(longlong **)plVar7[1] = plVar2;
      *(longlong *)(*plVar7 + 8) = plVar7[1];
      if (plVar7[5] != 0) {
        plVar7[6] = 0;
        func_0x0001003afc60();
        plVar7[5] = 0;
        plVar7[7] = 0;
      }
      if (plVar7[2] != 0) {
        plVar7[3] = 0;
        func_0x0001003afc60();
        plVar7[2] = 0;
        plVar7[4] = 0;
      }
      func_0x0001003afc60(plVar7);
      puVar3[3] = puVar3[3] + -1;
      plVar7 = plVar2;
    }
    puVar3[4] = plVar7;
    FUN_10010d370(puVar3,1);
    plVar7 = (longlong *)qalloc_or_throw(0x40);
    plVar7[2] = 0;
    plVar7[3] = 0;
    plVar7[4] = 0;
    plVar7[5] = 0;
    plVar7[6] = 0;
    plVar7[7] = 0;
    *plVar7 = (longlong)plVar1;
    plVar7[1] = puVar3[2];
    *(longlong **)puVar3[2] = plVar7;
    puVar3[2] = plVar7;
    puVar3[3] = puVar3[3] + 1;
    puVar3[4] = plVar1;
    if ((puVar3[3] == 0) || (*(int *)((longlong)puVar3 + 0x74) != 0)) {
      uVar6 = 0;
    }
    else {
      uVar6 = 1;
    }
    *(undefined1 *)(puVar3 + 0xf) = uVar6;
    FUN_10010d170(puVar3,0,param_1,param_2);
    puVar9 = (undefined8 *)puVar3[8];
    puVar3 = puVar9 + puVar3[9];
    for (; puVar9 != puVar3; puVar9 = puVar9 + 1) {
      (*(code *)*puVar9)(0);
    }
    uVar8 = 1;
  }
  return uVar8;
}

