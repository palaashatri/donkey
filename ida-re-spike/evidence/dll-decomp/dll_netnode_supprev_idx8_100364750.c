// requested: netnode_supprev_idx8
// resolved: netnode_supprev_idx8 @ 100364750


/* WARNING: Removing unreachable block (ram,0x00010036e3ce) */

ulonglong netnode_supprev_idx8(longlong param_1,undefined1 param_2,uint param_3)

{
  byte bVar1;
  longlong *plVar2;
  longlong lVar3;
  ulonglong uVar4;
  ulonglong uVar5;
  longlong lVar6;
  longlong lVar7;
  uint uVar8;
  
                    /* 0x364750  1215  netnode_supprev_idx8 */
  plVar2 = *(longlong **)(lRam0000000101fddb40 + 0x6a8);
  if (param_1 == -1) {
    return 0xffffffffffffffff;
  }
  FUN_100367aa0(plVar2,param_1,param_3 | 0x800,param_2,1);
  lVar7 = plVar2[1];
  if (lVar7 == 0) {
    lVar7 = *plVar2;
  }
  FUN_101608c50(lVar7);
  lVar3 = func_0x000101609590(lVar7);
  lVar6 = 0;
  if (lVar3 != 0) {
    lVar6 = lVar3 + -1;
  }
  if (((lVar6 != 0) &&
      (bVar1 = *(byte *)(lVar7 + 0x16f9), *(short *)(lVar6 + 1) == (ushort)((ushort)bVar1 * 2 + 2)))
     && (lVar3 = lVar6 + (ulonglong)bVar1,
        (int)*(char *)(lVar6 + 4 + (ulonglong)bVar1) == (param_3 & 0xff))) {
    if ((*(byte *)(lVar7 + 0x1760) & 2) == 0) {
      uVar5 = *(ulonglong *)(lVar6 + 4);
      uVar4 = func_0x0001003b3bd0(param_1);
    }
    else {
      uVar5 = (ulonglong)*(uint *)(lVar6 + 4);
      uVar8 = (uint)param_1;
      uVar4 = (ulonglong)
              (uVar8 >> 0x18 | (uVar8 & 0xff0000) >> 8 | (uVar8 & 0xff00) << 8 | uVar8 << 0x18);
    }
    if (uVar5 == uVar4) {
      if ((*(byte *)(lVar7 + 0x1760) & 2) == 0) {
        uVar5 = func_0x0001003b3bd0(*(undefined8 *)(lVar3 + 5));
        return uVar5;
      }
      uVar8 = *(uint *)(lVar3 + 5);
      return (ulonglong)
             (uVar8 >> 0x18 | (uVar8 & 0xff0000) >> 8 | (uVar8 & 0xff00) << 8 | uVar8 << 0x18);
    }
  }
  return 0xffffffffffffffff;
}

