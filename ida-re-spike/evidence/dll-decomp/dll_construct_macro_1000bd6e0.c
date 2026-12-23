// requested: construct_macro
// resolved: construct_macro @ 1000bd6e0


undefined8 construct_macro(longlong *param_1,longlong param_2,char param_3)

{
  longlong lVar1;
  bool bVar2;
  char cVar3;
  int iVar4;
  uint uVar5;
  longlong lVar6;
  longlong lVar7;
  ulonglong uVar8;
  undefined8 uVar9;
  undefined1 uVar10;
  uint uVar11;
  longlong lVar12;
  undefined8 uVar13;
  undefined1 auStack_78 [56];
  undefined8 uStack_40;
  
                    /* 0xbd6e0  201  construct_macro */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  uVar13 = 0;
  if (param_1 == (longlong *)0x0) {
    return 0;
  }
  if (param_2 == 0) {
    return 0;
  }
  if (*(char *)(lVar1 + 0x50a) != '\0') {
    return 0;
  }
  *(undefined1 *)(lVar1 + 0x50a) = 1;
  lVar12 = (ulonglong)*(ushort *)(param_2 + 0x1a) + *(longlong *)(param_2 + 0x10);
  uVar11 = 0;
  lVar6 = FUN_10013ab00(lVar1 + 0x538);
  lVar7 = FUN_10013ab00(lVar1 + 0x538,lVar12);
  if (lVar6 == lVar7) {
    uVar8 = FUN_10006d8f0(lVar1,lVar12,4);
    uVar11 = (uint)uVar8;
    if (((uVar8 >> 0xc & 1) == 0) && ((uVar11 & 0x600) != 0x400)) {
      uVar10 = 1;
    }
    else {
      uVar10 = 0;
    }
  }
  else {
    uVar10 = 0;
  }
  bVar2 = false;
  if ((param_3 == '\0') ||
     (cVar3 = (**(code **)(*param_1 + 8))(param_1,param_2,uVar10), cVar3 == '\0')) {
    if (((*(byte *)(param_2 + 0x22) & 2) != 0) && ((uVar11 & 0x600) == 0x200)) {
      uStack_40 = 0;
      cVar3 = FUN_100067cc0(lVar1,param_2,auStack_78);
      if (cVar3 != '\0') {
        uVar9 = FUN_10006dfa0(lVar1,(ulonglong)*(ushort *)(param_2 + 0x1a) +
                                    *(longlong *)(param_2 + 0x10));
        uVar11 = FUN_10006d8f0(lVar1,uVar9,4);
        if ((uVar11 & 0x600) != 0x400) {
          FUN_1000b62f0(lVar1,param_2);
          bVar2 = true;
        }
      }
    }
  }
  else {
    *(ushort *)(param_2 + 0x22) = *(ushort *)(param_2 + 0x22) | 1;
    uVar13 = 1;
    if ((*(byte *)(param_2 + 0x22) & 2) != 0) {
      uVar9 = *(undefined8 *)(param_2 + 0x10);
      iVar4 = func_0x00010007c820(uVar9);
      uVar11 = iVar4 - (int)uVar9;
      if (uVar11 != *(ushort *)(param_2 + 0x1a)) {
        uStack_40 = 0;
        cVar3 = FUN_100065fe0(lVar1,*(undefined8 *)(param_2 + 0x10),
                              (uint)*(ushort *)(param_2 + 0x1a),0x600,auStack_78);
        uVar9 = *(undefined8 *)(param_2 + 0x10);
        if (cVar3 == '\0') {
          *(undefined8 *)(param_2 + 0x10) = 0xffffffffffffffff;
          FUN_1000b5d00(*(undefined8 *)(lRam0000000101fddb40 + 0x668),param_2,uVar9,0);
        }
        else {
          uVar5 = FUN_10006d8f0(lVar1,uVar9,4);
          if ((uVar5 & 0x600) == 0x600) {
            if ((int)uVar11 < (int)(uint)*(ushort *)(param_2 + 0x1a)) {
              uStack_40 = 0;
              FUN_100069bf0(lVar1,(longlong)(int)uVar11 + *(longlong *)(param_2 + 0x10),4,
                            (longlong)(int)(*(ushort *)(param_2 + 0x1a) - uVar11),auStack_78);
            }
            bVar2 = true;
          }
        }
      }
    }
  }
  *(undefined1 *)(lVar1 + 0x50a) = 0;
  if (bVar2) {
    uStack_40 = 0;
    FUN_100067cc0(lVar1,param_2,auStack_78);
    lVar6 = *(longlong *)(param_2 + 0x10) + (ulonglong)*(ushort *)(param_2 + 0x1a);
    auto_mark_range(lVar6,lVar6 + 1,0x14);
    FUN_1000edaf0(lVar1,*(longlong *)(param_2 + 0x10),*(longlong *)(param_2 + 0x10) + 1,0x28);
  }
  return uVar13;
}

