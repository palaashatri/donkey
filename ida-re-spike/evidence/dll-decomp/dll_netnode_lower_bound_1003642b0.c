// requested: netnode_lower_bound
// resolved: netnode_lower_bound @ 1003642b0


/* WARNING: Removing unreachable block (ram,0x00010036e3d5) */

ulonglong netnode_lower_bound(longlong param_1,longlong param_2,uint param_3)

{
  byte bVar1;
  longlong *plVar2;
  uint uVar3;
  longlong lVar4;
  longlong lVar5;
  ulonglong uVar6;
  ulonglong uVar7;
  longlong lVar8;
  
                    /* 0x3642b0  1186  netnode_lower_bound */
  plVar2 = *(longlong **)(lRam0000000101fddb40 + 0x6a8);
  if (param_1 == -1) {
    return 0xffffffffffffffff;
  }
  if (((param_3 >> 8 & 1) != 0) &&
     (param_3 = param_3 & 0xfffffeff, pcRam0000000101fe5b28 != (code *)0x0)) {
    param_2 = (*pcRam0000000101fe5b28)(param_2);
  }
  uVar3 = (uint)param_1;
  if (param_2 == 0) {
    if (plVar2[1] == 0) {
      *(undefined2 *)((longlong)plVar2 + 0x35) = 10;
      lVar4 = func_0x0001003b3bd0(param_1);
      plVar2[7] = lVar4;
      *(char *)(plVar2 + 8) = (char)param_3;
    }
    else {
      *(undefined2 *)((longlong)plVar2 + 0x35) = 6;
      *(uint *)(plVar2 + 7) =
           uVar3 >> 0x18 | (uVar3 & 0xff0000) >> 8 | (uVar3 & 0xff00) << 8 | uVar3 << 0x18;
      *(char *)((longlong)plVar2 + 0x3c) = (char)param_3;
    }
  }
  else {
    FUN_100367aa0(plVar2,param_1,param_3,param_2 + -1,1);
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
        (int)*(char *)(lVar8 + 4 + (ulonglong)bVar1) == (param_3 & 0xff))) {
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

