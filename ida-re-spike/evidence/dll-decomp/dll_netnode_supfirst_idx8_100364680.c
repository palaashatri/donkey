// requested: netnode_supfirst_idx8
// resolved: netnode_supfirst_idx8 @ 100364680


/* WARNING: Removing unreachable block (ram,0x00010036e3d5) */

ulonglong netnode_supfirst_idx8(longlong param_1,byte param_2)

{
  byte bVar1;
  longlong *plVar2;
  uint uVar3;
  longlong lVar4;
  longlong lVar5;
  ulonglong uVar6;
  ulonglong uVar7;
  longlong lVar8;
  
                    /* 0x364680  1209  netnode_supfirst_idx8 */
  plVar2 = *(longlong **)(lRam0000000101fddb40 + 0x6a8);
  if (param_1 == -1) {
    return 0xffffffffffffffff;
  }
  uVar3 = (uint)param_1;
  if (plVar2[1] == 0) {
    *(undefined2 *)((longlong)plVar2 + 0x35) = 10;
    lVar4 = func_0x0001003b3bd0(param_1);
    plVar2[7] = lVar4;
    *(byte *)(plVar2 + 8) = param_2;
  }
  else {
    *(undefined2 *)((longlong)plVar2 + 0x35) = 6;
    *(uint *)(plVar2 + 7) =
         uVar3 >> 0x18 | (uVar3 & 0xff0000) >> 8 | (uVar3 & 0xff00) << 8 | uVar3 << 0x18;
    *(byte *)((longlong)plVar2 + 0x3c) = param_2;
  }
  lVar4 = plVar2[1];
  if (lVar4 == 0) {
    lVar4 = *plVar2;
  }
  FUN_101608c50(lVar4);
  lVar5 = FUN_101609580();
  lVar8 = 0;
  if (lVar5 != 0) {
    lVar8 = lVar5 + -1;
  }
  if (((lVar8 != 0) &&
      (bVar1 = *(byte *)(lVar4 + 0x16f9), *(short *)(lVar8 + 1) == (ushort)((ushort)bVar1 * 2 + 2)))
     && (lVar5 = lVar8 + (ulonglong)bVar1,
        (int)*(char *)(lVar8 + 4 + (ulonglong)bVar1) == (uint)param_2)) {
    if ((*(byte *)(lVar4 + 0x1760) & 2) == 0) {
      uVar7 = *(ulonglong *)(lVar8 + 4);
      uVar6 = func_0x0001003b3bd0(param_1);
    }
    else {
      uVar7 = (ulonglong)*(uint *)(lVar8 + 4);
      uVar6 = (ulonglong)
              (uVar3 >> 0x18 | (uVar3 & 0xff0000) >> 8 | (uVar3 & 0xff00) << 8 | uVar3 << 0x18);
    }
    if (uVar7 == uVar6) {
      if ((*(byte *)(lVar4 + 0x1760) & 2) == 0) {
        uVar7 = func_0x0001003b3bd0(*(undefined8 *)(lVar5 + 5));
        return uVar7;
      }
      uVar3 = *(uint *)(lVar5 + 5);
      return (ulonglong)
             (uVar3 >> 0x18 | (uVar3 & 0xff0000) >> 8 | (uVar3 & 0xff00) << 8 | uVar3 << 0x18);
    }
  }
  return 0xffffffffffffffff;
}

