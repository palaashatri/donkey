// requested: netnode_next
// resolved: netnode_next @ 100364300


undefined8 netnode_next(ulonglong *param_1)

{
  longlong *plVar1;
  code *pcVar2;
  uint uVar3;
  longlong lVar4;
  undefined8 uVar5;
  longlong lVar6;
  ulonglong uVar7;
  longlong lVar8;
  
                    /* 0x364300  1188  netnode_next */
  plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x6a8);
  lVar8 = plVar1[1];
  if (lVar8 == 0) {
    lVar8 = *plVar1;
    uVar7 = *param_1;
    *(undefined2 *)((longlong)plVar1 + 0x35) = 10;
    lVar4 = func_0x0001003b3bd0(uVar7);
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
    uVar7 = *param_1;
    *(undefined2 *)((longlong)plVar1 + 0x35) = 6;
    *(undefined1 *)((longlong)plVar1 + 0x3c) = 0xff;
    uVar3 = (uint)uVar7;
    *(uint *)(plVar1 + 7) =
         uVar3 >> 0x18 | (uVar3 & 0xff0000) >> 8 | (uVar3 & 0xff00) << 8 | uVar3 << 0x18;
    *(undefined2 *)((longlong)plVar1 + 0x35) = 10;
    *(undefined4 *)((longlong)plVar1 + 0x3d) = 0xffffffff;
  }
  FUN_101608c50(lVar8,(longlong)plVar1 + 0x35);
  do {
    lVar6 = func_0x000101609580();
    lVar4 = 0;
    if (lVar6 != 0) {
      lVar4 = lVar6 + -1;
    }
    if ((lVar4 == 0) || ('.' < *(char *)(lVar4 + 3))) {
      return 0;
    }
    if ((*(byte *)(lVar8 + 0x1760) & 2) == 0) {
      uVar7 = func_0x0001003b3bd0(*(undefined8 *)(lVar4 + 4));
    }
    else {
      uVar3 = *(uint *)(lVar4 + 4);
      uVar7 = (ulonglong)
              (uVar3 >> 0x18 | (uVar3 & 0xff0000) >> 8 | (uVar3 & 0xff00) << 8 | uVar3 << 0x18);
    }
  } while (uVar7 == *param_1);
  *param_1 = uVar7;
  return 1;
}

