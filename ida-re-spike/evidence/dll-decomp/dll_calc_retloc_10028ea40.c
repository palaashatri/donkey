// requested: calc_retloc
// resolved: calc_retloc @ 10028ea40


byte calc_retloc(longlong param_1)

{
  byte bVar1;
  char cVar2;
  uint uVar3;
  uint uVar4;
  int iVar5;
  ulonglong uVar6;
  longlong lVar7;
  byte extraout_var;
  longlong *plVar8;
  longlong lVar9;
  longlong lStack_78;
  longlong lStack_70;
  uint uStack_5c;
  undefined1 auStack_58 [8];
  undefined1 auStack_50 [24];
  longlong lStack_38;
  undefined8 uStack_30;
  undefined8 uStack_28;
  byte bStack_20;
  
                    /* 0x28ea40  142  calc_retloc */
  bVar1 = *(byte *)(param_1 + 0x58) & 0xf0;
  if (bVar1 == 0xc0) {
    uVar3 = *(uint *)(param_1 + 0x1c);
  }
  else {
    uVar3 = (uint)bVar1;
  }
  if (uVar3 < 0x11) {
    uVar3 = getinf(99);
  }
  uVar4 = uVar3;
  if (uVar3 < 0x11) {
    uVar4 = getinf(99);
  }
  if ((uVar4 != 0xb0) && (uVar4 != 0x100)) goto code_r0x00010028ec50;
  if (uVar4 < 0x11) {
    uVar4 = getinf(99);
  }
  if ((uVar4 == 0xb0) &&
     ((uVar6 = getinf(0x58), 0x397 < uVar6 || (iVar5 = FUN_100267550(), iVar5 == 0xb0))))
  goto code_r0x00010028ec50;
  FUN_1000c48d0(&lStack_78,param_1);
  if ((bStack_20 & 0xf0) != 0xc0) {
    uStack_5c = (uint)(bStack_20 & 0xf0);
  }
  if (uStack_5c < 0x11) {
    uStack_5c = getinf(99);
  }
  if (uStack_5c != 0) {
    if ((uStack_5c < 0x200) && ((0xff < uStack_5c || ((uStack_5c & 0xffffff0f) == 0)))) {
      lVar7 = FUN_10004bce0(0x7d9,&lStack_78);
      cVar2 = 0 < lVar7;
    }
    else {
      plVar8 = (longlong *)func_0x000100140b00(uStack_5c);
      if (plVar8 == (longlong *)0x0) goto code_r0x00010028ebe7;
      cVar2 = (**(code **)(*plVar8 + 0x10))(plVar8,&lStack_78);
    }
    if (cVar2 != '\0') {
      func_0x000100260f20(param_1 + 0x28,auStack_50);
      if (lStack_38 != 0) {
        uStack_30 = 0;
        func_0x0001003afc60();
        lStack_38 = 0;
        uStack_28 = 0;
      }
      func_0x000100260f00(auStack_50);
      clear_tinfo_t(auStack_58);
      if (lStack_78 != 0) {
        if (lStack_70 != 0) {
          lVar9 = 0;
          lVar7 = lStack_70;
          do {
            FUN_1000c54f0(lStack_78 + lVar9);
            lVar9 = lVar9 + 0x50;
            lVar7 = lVar7 + -1;
          } while (lVar7 != 0);
        }
        lStack_70 = 0;
        func_0x0001003afc60();
      }
      return 1;
    }
  }
code_r0x00010028ebe7:
  if (lStack_38 != 0) {
    uStack_30 = 0;
    func_0x0001003afc60();
    lStack_38 = 0;
    uStack_28 = 0;
  }
  func_0x000100260f00(auStack_50);
  clear_tinfo_t(auStack_58);
  if (lStack_78 != 0) {
    if (lStack_70 != 0) {
      lVar9 = 0;
      lVar7 = lStack_70;
      do {
        FUN_1000c54f0(lStack_78 + lVar9);
        lVar9 = lVar9 + 0x50;
        lVar7 = lVar7 + -1;
      } while (lVar7 != 0);
    }
    lStack_70 = 0;
    func_0x0001003afc60();
  }
code_r0x00010028ec50:
  if ((uVar3 < 0x200) && ((0xff < uVar3 || ((uVar3 & 0xffffff0f) == 0)))) {
    FUN_10004bce0(0x7d8,param_1 + 0x28,param_1 + 0x20,uVar3);
    bVar1 = extraout_var >> 7 ^ 1;
  }
  else {
    plVar8 = (longlong *)func_0x000100140b00(uVar3);
    bVar1 = 0;
    if (plVar8 != (longlong *)0x0) {
      bVar1 = (**(code **)(*plVar8 + 8))(plVar8,param_1);
    }
  }
  return bVar1;
}

