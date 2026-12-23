// requested: netnode_lower_bound_idx8
// resolved: netnode_lower_bound_idx8 @ 1003642d0


/* WARNING: Removing unreachable block (ram,0x00010036e3d5) */

ulonglong netnode_lower_bound_idx8(longlong param_1,byte param_2,uint param_3)

{
  byte bVar1;
  longlong *plVar2;
  uint uVar3;
  ulonglong uVar4;
  longlong lVar5;
  longlong lVar6;
  ulonglong uVar7;
  longlong lVar8;
  uint uVar9;
  
                    /* 0x3642d0  1187  netnode_lower_bound_idx8 */
  uVar4 = (ulonglong)param_2;
  uVar9 = param_3 | 0x800;
  plVar2 = *(longlong **)(lRam0000000101fddb40 + 0x6a8);
  if (param_1 == -1) {
    return 0xffffffffffffffff;
  }
  if (((param_3 & 0x100) != 0) &&
     (uVar9 = param_3 & 0xfffffeff | 0x800, pcRam0000000101fe5b28 != (code *)0x0)) {
    uVar4 = (*pcRam0000000101fe5b28)(uVar4);
  }
  uVar3 = (uint)param_1;
  if (uVar4 == 0) {
    if (plVar2[1] == 0) {
      *(undefined2 *)((longlong)plVar2 + 0x35) = 10;
      lVar5 = func_0x0001003b3bd0(param_1);
      plVar2[7] = lVar5;
      *(char *)(plVar2 + 8) = (char)uVar9;
    }
    else {
      *(undefined2 *)((longlong)plVar2 + 0x35) = 6;
      *(uint *)(plVar2 + 7) =
           uVar3 >> 0x18 | (uVar3 & 0xff0000) >> 8 | (uVar3 & 0xff00) << 8 | uVar3 << 0x18;
      *(char *)((longlong)plVar2 + 0x3c) = (char)uVar9;
    }
  }
  else {
    FUN_100367aa0(plVar2,param_1,uVar9,uVar4 - 1,1);
  }
  lVar5 = plVar2[1];
  if (lVar5 == 0) {
    lVar5 = *plVar2;
  }
  FUN_101608c50(lVar5);
  lVar6 = FUN_101609580();
  lVar8 = 0;
  if (lVar6 != 0) {
    lVar8 = lVar6 + -1;
  }
  if (((lVar8 != 0) &&
      (bVar1 = *(byte *)(lVar5 + 0x16f9), *(short *)(lVar8 + 1) == (ushort)((ushort)bVar1 * 2 + 2)))
     && (lVar6 = lVar8 + (ulonglong)bVar1,
        (int)*(char *)(lVar8 + 4 + (ulonglong)bVar1) == (uVar9 & 0xff))) {
    if ((*(byte *)(lVar5 + 0x1760) & 2) == 0) {
      uVar4 = *(ulonglong *)(lVar8 + 4);
      uVar7 = func_0x0001003b3bd0(param_1);
    }
    else {
      uVar4 = (ulonglong)*(uint *)(lVar8 + 4);
      uVar7 = (ulonglong)
              (uVar3 >> 0x18 | (uVar3 & 0xff0000) >> 8 | (uVar3 & 0xff00) << 8 | uVar3 << 0x18);
    }
    if (uVar4 == uVar7) {
      if ((*(byte *)(lVar5 + 0x1760) & 2) == 0) {
        uVar4 = func_0x0001003b3bd0(*(undefined8 *)(lVar6 + 5));
        return uVar4;
      }
      uVar9 = *(uint *)(lVar6 + 5);
      return (ulonglong)
             (uVar9 >> 0x18 | (uVar9 & 0xff0000) >> 8 | (uVar9 & 0xff00) << 8 | uVar9 << 0x18);
    }
  }
  return 0xffffffffffffffff;
}

