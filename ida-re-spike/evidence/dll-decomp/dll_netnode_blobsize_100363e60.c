// requested: netnode_blobsize
// resolved: netnode_blobsize @ 100363e60


longlong netnode_blobsize(longlong param_1,ulonglong param_2,uint param_3)

{
  longlong *plVar1;
  code *pcVar2;
  uint uVar3;
  longlong lVar4;
  undefined8 uVar5;
  ushort *puVar6;
  uint uVar7;
  ulonglong uVar8;
  longlong lVar9;
  
                    /* 0x363e60  1161  netnode_blobsize */
  plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x6a8);
  if (param_1 == -1) {
    return 0;
  }
  lVar9 = 0;
  do {
    uVar8 = param_2 + 1;
    if (plVar1[1] == 0) {
      if (((param_3 & 0x100) != 0) && (pcRam0000000101fe5b28 != (code *)0x0)) {
        param_2 = (*pcRam0000000101fe5b28)(param_2);
      }
      *(undefined2 *)((longlong)plVar1 + 0x35) = 10;
      lVar4 = func_0x0001003b3bd0(param_1);
      plVar1[7] = lVar4;
      *(char *)(plVar1 + 8) = (char)param_3;
      if ((param_3 >> 0xb & 1) == 0) {
        uVar3 = *(ushort *)((longlong)plVar1 + 0x35) + 8;
        if ((uVar3 & 0xffff) != uVar3) goto DAT_10036ea1f;
        *(short *)((longlong)plVar1 + 0x35) = (short)uVar3;
        uVar5 = func_0x0001003b3bd0(param_2);
        *(undefined8 *)((longlong)plVar1 + 0x41) = uVar5;
      }
      else {
        uVar3 = *(ushort *)((longlong)plVar1 + 0x35) + 1;
        if ((uVar3 & 0xffff) != uVar3) goto DAT_10036ea1f;
        *(short *)((longlong)plVar1 + 0x35) = (short)uVar3;
        *(char *)((longlong)plVar1 + 0x41) = (char)param_2;
      }
    }
    else {
      if (((param_3 & 0x100) != 0) && (pcRam0000000101fe5b28 != (code *)0x0)) {
        uVar3 = (*pcRam0000000101fe5b28)(param_2 & 0xffffffff);
        param_2 = (ulonglong)uVar3;
      }
      *(undefined2 *)((longlong)plVar1 + 0x35) = 6;
      *(char *)((longlong)plVar1 + 0x3c) = (char)param_3;
      uVar3 = (uint)param_1;
      *(uint *)(plVar1 + 7) =
           uVar3 >> 0x18 | (uVar3 & 0xff0000) >> 8 | (uVar3 & 0xff00) << 8 | uVar3 << 0x18;
      if ((param_3 >> 0xb & 1) == 0) {
        uVar3 = *(ushort *)((longlong)plVar1 + 0x35) + 4;
        if ((uVar3 & 0xffff) != uVar3) goto DAT_10036ea1f;
        uVar7 = (uint)param_2;
        *(short *)((longlong)plVar1 + 0x35) = (short)uVar3;
        *(uint *)((longlong)plVar1 + 0x3d) =
             uVar7 >> 0x18 | (uVar7 & 0xff0000) >> 8 | (uVar7 & 0xff00) << 8 | uVar7 << 0x18;
      }
      else {
        uVar3 = *(ushort *)((longlong)plVar1 + 0x35) + 1;
        if ((uVar3 & 0xffff) != uVar3) {
DAT_10036ea1f:
          abort();
          pcVar2 = (code *)swi(3);
          lVar9 = (*pcVar2)();
          return lVar9;
        }
        *(short *)((longlong)plVar1 + 0x35) = (short)uVar3;
        *(char *)((longlong)plVar1 + 0x3d) = (char)param_2;
      }
    }
    lVar4 = plVar1[1];
    if (lVar4 == 0) {
      lVar4 = *plVar1;
    }
    puVar6 = (ushort *)FUN_101608c50(lVar4,(longlong)plVar1 + 0x35);
    if ((puVar6 == (ushort *)0x0) ||
       (puVar6 = (ushort *)((ulonglong)*puVar6 + 2 + (longlong)puVar6), puVar6 == (ushort *)0x0)) {
      return lVar9;
    }
    lVar9 = lVar9 + (ulonglong)*puVar6;
    param_2 = uVar8;
  } while( true );
}

