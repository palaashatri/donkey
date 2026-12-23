// requested: netnode_start
// resolved: netnode_start @ 100364570


undefined8 netnode_start(ulonglong *param_1)

{
  uint uVar1;
  longlong *plVar2;
  longlong lVar3;
  longlong lVar4;
  ulonglong uVar5;
  longlong lVar6;
  
                    /* 0x364570  1202  netnode_start */
  plVar2 = *(longlong **)(lRam0000000101fddb40 + 0x6a8);
  if (plVar2[1] == 0) {
    *(undefined2 *)((longlong)plVar2 + 0x35) = 10;
    lVar3 = func_0x0001003b3bd0(0);
    plVar2[7] = lVar3;
    *(undefined1 *)(plVar2 + 8) = 0;
  }
  else {
    *(undefined2 *)((longlong)plVar2 + 0x35) = 6;
    *(undefined1 *)((longlong)plVar2 + 0x3c) = 0;
    *(undefined4 *)(plVar2 + 7) = 0;
  }
  lVar3 = plVar2[1];
  if (lVar3 == 0) {
    lVar3 = *plVar2;
  }
  lVar4 = FUN_101608c50(lVar3);
  lVar6 = 0;
  if (lVar4 != 0) {
    lVar6 = lVar4 + -1;
  }
  if (lVar6 == 0) {
    lVar4 = func_0x000101609580(lVar3);
    lVar6 = 0;
    if (lVar4 != 0) {
      lVar6 = lVar4 + -1;
    }
    if (lVar6 == 0) {
      return 0;
    }
  }
  do {
    if (*(char *)(lVar6 + 3) == '.') {
      if ((*(byte *)(lVar3 + 0x1760) & 2) == 0) {
        uVar5 = func_0x0001003b3bd0(*(undefined8 *)(lVar6 + 4));
        *param_1 = uVar5;
        return 1;
      }
      uVar1 = *(uint *)(lVar6 + 4);
      *param_1 = (ulonglong)
                 (uVar1 >> 0x18 | (uVar1 & 0xff0000) >> 8 | (uVar1 & 0xff00) << 8 | uVar1 << 0x18);
      return 1;
    }
    lVar4 = func_0x000101609580(lVar3);
    lVar6 = 0;
    if (lVar4 != 0) {
      lVar6 = lVar4 + -1;
    }
  } while (lVar6 != 0);
  return 0;
}

