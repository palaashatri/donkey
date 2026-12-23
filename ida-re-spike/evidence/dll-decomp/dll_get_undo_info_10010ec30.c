// requested: get_undo_info
// resolved: get_undo_info @ 10010ec30


ulonglong get_undo_info(ulonglong *param_1)

{
  ulonglong uVar1;
  undefined8 *puVar2;
  longlong lVar3;
  code *pcVar4;
  uint uVar5;
  undefined8 uVar6;
  ulonglong uVar7;
  longlong *plVar8;
  ulonglong uVar9;
  longlong lVar10;
  longlong lVar11;
  bool bVar12;
  ulonglong uStack_78;
  ulonglong uStack_70;
  ulonglong uStack_68;
  longlong lStack_60;
  undefined8 uStack_58;
  undefined8 uStack_50;
  longlong lStack_48;
  undefined8 uStack_40;
  undefined8 uStack_38;
  undefined8 uStack_30;
  
                    /* 0x10ec30  830  get_undo_info */
  lVar3 = *(longlong *)(lRam0000000101fddb40 + 0x718);
  uVar9 = *(ulonglong *)(lVar3 + 0x18);
  uVar7 = param_1[1];
  if (uVar9 != uVar7) {
    uStack_30 = 0;
    lStack_48 = 0;
    uStack_40 = 0;
    uStack_38 = 0;
    if (uVar9 < uVar7) {
      lVar10 = uVar9 << 5;
      lVar11 = uVar7 - uVar9;
      do {
        plVar8 = (longlong *)(*param_1 + lVar10);
        if (*plVar8 != 0) {
          plVar8[1] = 0;
          func_0x0001003afc60();
          *plVar8 = 0;
          plVar8[2] = 0;
        }
        lVar10 = lVar10 + 0x20;
        lVar11 = lVar11 + -1;
      } while (lVar11 != 0);
      param_1[1] = uVar9;
    }
    else if (uVar7 < uVar9) {
      if ((&lStack_48 < (longlong *)*param_1) ||
         ((longlong *)*param_1 + param_1[2] * 4 <= &lStack_48)) {
        FUN_10010e910(param_1,uVar9,&lStack_48);
      }
      else {
        uStack_68 = 0;
        lStack_60 = 0;
        uStack_58 = 0;
        uStack_50 = 0;
        FUN_10010e910(param_1,uVar9,&uStack_68);
        if (uStack_68 != 0) {
          lStack_60 = 0;
          func_0x0001003afc60();
          uStack_68 = 0;
          uStack_58 = 0;
        }
      }
    }
    if (lStack_48 != 0) {
      func_0x0001003afc60();
    }
  }
  plVar8 = (longlong *)*param_1;
  puVar2 = *(undefined8 **)(lVar3 + 8);
  while( true ) {
    if (puVar2 == (undefined8 *)(lVar3 + 8)) {
      return uVar9;
    }
    uStack_78 = puVar2[2];
    uStack_70 = puVar2[3] + uStack_78;
    unpack_dd(&uStack_78);
    uVar5 = unpack_dd(&uStack_78,uStack_70);
    uVar7 = 0;
    if ((uVar5 != 0) &&
       (((uVar1 = uStack_78 + uVar5, uVar1 < uStack_78 || (uStack_70 < uVar1)) ||
        (bVar12 = uStack_78 == 0, uVar7 = uStack_78, uStack_78 = uVar1, bVar12)))) break;
    lStack_60 = uVar5 + uVar7;
    uStack_68 = uVar7;
    uVar6 = unpack_ds(&uStack_68,lStack_60,1);
    func_0x0001003afc60(uVar6);
    lVar10 = unpack_ds(&uStack_68,lStack_60,1);
    if (*plVar8 != 0) {
      plVar8[1] = 0;
      func_0x0001003afc60();
      *plVar8 = 0;
      plVar8[2] = 0;
    }
    if (lVar10 != 0) {
      lVar11 = func_0x0001015f0e20(lVar10);
      *plVar8 = lVar10;
      plVar8[2] = lVar11 + 1;
      plVar8[1] = lVar11 + 1;
    }
    plVar8[3] = puVar2[6] + puVar2[3];
    if (puVar2 == *(undefined8 **)(lVar3 + 0x20)) {
      uVar9 = (longlong)((longlong)plVar8 - *param_1) >> 5;
    }
    puVar2 = (undefined8 *)*puVar2;
    plVar8 = plVar8 + 4;
  }
  if (under_debugger == '\0') {
    interr(0x68d);
    pcVar4 = (code *)swi(3);
    uVar9 = (*pcVar4)();
    return uVar9;
  }
  pcVar4 = (code *)swi(3);
  uVar9 = (*pcVar4)();
  return uVar9;
}

