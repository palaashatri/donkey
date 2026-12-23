// requested: netnode_prev
// resolved: netnode_prev @ 100364320


undefined8 netnode_prev(ulonglong *param_1)

{
  longlong *plVar1;
  uint uVar2;
  longlong lVar3;
  longlong lVar4;
  ulonglong uVar5;
  longlong lVar6;
  
                    /* 0x364320  1189  netnode_prev */
  plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x6a8);
  lVar6 = plVar1[1];
  if (lVar6 == 0) {
    lVar6 = *plVar1;
    uVar5 = *param_1;
    *(undefined2 *)((longlong)plVar1 + 0x35) = 10;
    lVar3 = func_0x0001003b3bd0(uVar5);
    plVar1[7] = lVar3;
    *(undefined1 *)(plVar1 + 8) = 0;
  }
  else {
    uVar2 = (uint)*param_1;
    *(undefined2 *)((longlong)plVar1 + 0x35) = 6;
    *(uint *)(plVar1 + 7) =
         uVar2 >> 0x18 | (uVar2 & 0xff0000) >> 8 | (uVar2 & 0xff00) << 8 | uVar2 << 0x18;
    *(undefined1 *)((longlong)plVar1 + 0x3c) = 0;
  }
  FUN_101608c50(lVar6,(longlong)plVar1 + 0x35);
  do {
    lVar4 = func_0x000101609590();
    lVar3 = 0;
    if (lVar4 != 0) {
      lVar3 = lVar4 + -1;
    }
    if ((lVar3 == 0) || (*(char *)(lVar3 + 3) < '.')) {
      return 0;
    }
    if ((*(byte *)(lVar6 + 0x1760) & 2) == 0) {
      uVar5 = func_0x0001003b3bd0(*(undefined8 *)(lVar3 + 4));
    }
    else {
      uVar2 = *(uint *)(lVar3 + 4);
      uVar5 = (ulonglong)
              (uVar2 >> 0x18 | (uVar2 & 0xff0000) >> 8 | (uVar2 & 0xff00) << 8 | uVar2 << 0x18);
    }
  } while (uVar5 == *param_1);
  *param_1 = uVar5;
  return 1;
}

