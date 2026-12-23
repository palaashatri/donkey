// requested: netnode_end
// resolved: netnode_end @ 100364010


undefined8 netnode_end(ulonglong *param_1)

{
  longlong *plVar1;
  code *pcVar2;
  uint uVar3;
  longlong lVar4;
  undefined8 uVar5;
  longlong lVar6;
  ulonglong uVar7;
  longlong lVar8;
  
                    /* 0x364010  1170  netnode_end */
  plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x6a8);
  if (plVar1[1] == 0) {
    *(undefined2 *)((longlong)plVar1 + 0x35) = 10;
    lVar4 = func_0x0001003b3bd0(0xffffffffffffffff);
    plVar1[7] = lVar4;
    *(undefined1 *)(plVar1 + 8) = 0xff;
    uVar3 = *(ushort *)((longlong)plVar1 + 0x35) + 8;
    if ((uVar3 & 0xffff) != uVar3) {
      abort();
      pcVar2 = (code *)swi(3);
      uVar5 = (*pcVar2)();
      return uVar5;
    }
    *(short *)((longlong)plVar1 + 0x35) = (short)uVar3;
    uVar5 = func_0x0001003b3bd0(0xffffffffffffffff);
    *(undefined8 *)((longlong)plVar1 + 0x41) = uVar5;
  }
  else {
    *(undefined2 *)((longlong)plVar1 + 0x35) = 6;
    *(undefined1 *)((longlong)plVar1 + 0x3c) = 0xff;
    *(undefined4 *)(plVar1 + 7) = 0xffffffff;
    *(undefined2 *)((longlong)plVar1 + 0x35) = 10;
    *(undefined4 *)((longlong)plVar1 + 0x3d) = 0xffffffff;
  }
  lVar4 = plVar1[1];
  if (lVar4 == 0) {
    lVar4 = *plVar1;
  }
  lVar6 = FUN_101608c50(lVar4,(longlong)plVar1 + 0x35);
  lVar8 = 0;
  if (lVar6 != 0) {
    lVar8 = lVar6 + -1;
  }
  if (lVar8 == 0) {
    lVar6 = func_0x000101609590();
    lVar8 = 0;
    if (lVar6 != 0) {
      lVar8 = lVar6 + -1;
    }
    if (lVar8 == 0) {
      return 0;
    }
  }
  do {
    if (*(char *)(lVar8 + 3) == '.') {
      if ((*(byte *)(lVar4 + 0x1760) & 2) == 0) {
        uVar7 = func_0x0001003b3bd0(*(undefined8 *)(lVar8 + 4));
        *param_1 = uVar7;
        return 1;
      }
      uVar3 = *(uint *)(lVar8 + 4);
      *param_1 = (ulonglong)
                 (uVar3 >> 0x18 | (uVar3 & 0xff0000) >> 8 | (uVar3 & 0xff00) << 8 | uVar3 << 0x18);
      return 1;
    }
    lVar6 = func_0x000101609590();
    lVar8 = 0;
    if (lVar6 != 0) {
      lVar8 = lVar6 + -1;
    }
  } while (lVar8 != 0);
  return 0;
}

