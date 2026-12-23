// requested: netnode_qvalstr
// resolved: netnode_qvalstr @ 1003644c0


ulonglong netnode_qvalstr(longlong param_1,longlong *param_2)

{
  longlong *plVar1;
  longlong lVar2;
  ulonglong uVar3;
  longlong lVar4;
  ushort *puVar5;
  uint uVar6;
  longlong lStack_28;
  longlong lStack_20;
  longlong lStack_18;
  
                    /* 0x3644c0  1198  netnode_qvalstr */
  plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x6a8);
  if (param_1 == -1) {
    return 0xffffffffffffffff;
  }
  if (plVar1[1] == 0) {
    *(undefined2 *)((longlong)plVar1 + 0x35) = 10;
    lVar4 = func_0x0001003b3bd0(param_1);
    plVar1[7] = lVar4;
    *(undefined1 *)(plVar1 + 8) = 0x56;
  }
  else {
    uVar6 = (uint)param_1;
    *(undefined2 *)((longlong)plVar1 + 0x35) = 6;
    *(uint *)(plVar1 + 7) =
         uVar6 >> 0x18 | (uVar6 & 0xff0000) >> 8 | (uVar6 & 0xff00) << 8 | uVar6 << 0x18;
    *(undefined1 *)((longlong)plVar1 + 0x3c) = 0x56;
  }
  lVar4 = plVar1[1];
  if (lVar4 == 0) {
    lVar4 = *plVar1;
  }
  puVar5 = (ushort *)FUN_101608c50(lVar4);
  if (puVar5 == (ushort *)0x0) {
    puVar5 = (ushort *)0x0;
  }
  else {
    puVar5 = (ushort *)((ulonglong)*puVar5 + 2 + (longlong)puVar5);
  }
  if (puVar5 == (ushort *)0x0) {
    uVar3 = 0xffffffffffffffff;
  }
  else {
    uVar3 = (ulonglong)*puVar5;
    puVar5 = puVar5 + 1;
    lVar4 = func_0x0001015f0dea(puVar5,0,uVar3);
    if (lVar4 != 0) {
      uVar3 = lVar4 - (longlong)puVar5;
    }
    if (param_2 != (longlong *)0x0) {
      lStack_28 = 0;
      lStack_20 = 0;
      lStack_18 = 0;
      lVar4 = 0;
      if (uVar3 != 0) {
        lVar4 = uVar3 + 1;
        if (lVar4 != 0) {
          lStack_28 = qvector_reserve(&lStack_28,0,lVar4,1);
        }
        lStack_20 = lVar4;
        func_0x0001015f0dc6(lStack_28,puVar5,uVar3);
        *(undefined1 *)(lStack_28 + uVar3) = 0;
        lVar4 = lStack_18;
      }
      lVar2 = *param_2;
      lStack_18 = param_2[2];
      *param_2 = lStack_28;
      param_2[1] = lStack_20;
      param_2[2] = lVar4;
      if (lVar2 != 0) {
        lStack_20 = 0;
        lStack_28 = lVar2;
        func_0x0001003afc60(lVar2);
      }
    }
  }
  return uVar3;
}

