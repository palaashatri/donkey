// requested: del_func
// resolved: del_func @ 100223490


undefined8 del_func(undefined8 param_1)

{
  longlong *plVar1;
  code *pcVar2;
  char cVar3;
  int iVar4;
  uint uVar5;
  undefined8 *puVar6;
  ulonglong uVar7;
  undefined8 uVar8;
  undefined8 uVar9;
  longlong lVar10;
  longlong lVar11;
  undefined8 *puVar12;
  ulonglong uStack_98;
  ulonglong uStack_90;
  ulonglong uStack_88;
  ulonglong uStack_80;
  ulonglong uStack_78;
  ulonglong uStack_70;
  ulonglong uStack_68;
  undefined4 uStack_60;
  undefined4 uStack_5c;
  undefined8 *puStack_48;
  longlong lStack_40;
  undefined8 uStack_38;
  
                    /* 0x223490  284  del_func */
  plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  puVar6 = (undefined8 *)FUN_10013ab00(plVar1 + 0xb1,param_1);
  if (((puVar6 != (undefined8 *)0x0) && ((*(uint *)(puVar6 + 2) >> 0xf & 1) == 0)) &&
     (iVar4 = FUN_10013adc0(plVar1 + 0xb1,puVar6), iVar4 < 1)) {
    uVar9 = *puVar6;
    FUN_10006c370(0x24,puVar6);
    puVar6 = (undefined8 *)FUN_10013ab00(plVar1 + 0xb1,uVar9);
    if (puVar6 == (undefined8 *)0x0) {
      return 1;
    }
    uVar9 = *puVar6;
    lVar10 = puVar6[0xb];
    if (lVar10 != 0) {
      iVar4 = 0;
      if (0 < *(int *)(puVar6 + 10)) {
        do {
          free_regvar(lVar10);
          iVar4 = iVar4 + 1;
          lVar10 = lVar10 + 0x28;
        } while (iVar4 < *(int *)(puVar6 + 10));
      }
      func_0x0001003afc60(puVar6[0xb]);
      puVar6[0xb] = 0;
    }
    lVar10 = puVar6[0xf];
    if (lVar10 != 0) {
      iVar4 = 0;
      if (0 < *(int *)(puVar6 + 0xe)) {
        do {
          free_regarg(lVar10);
          iVar4 = iVar4 + 1;
          lVar10 = lVar10 + 0x18;
        } while (iVar4 < *(int *)(puVar6 + 0xe));
      }
      func_0x0001003afc60(puVar6[0xf]);
      puVar6[0xf] = 0;
    }
    FUN_1002514d0(plVar1,puVar6,0,0xffffffffffffffff);
    FUN_100252550(plVar1,puVar6);
    FUN_100257ae0(plVar1,uVar9);
    FUN_1002b49d0(plVar1,puVar6);
    lVar10 = (longlong)(*(int *)(puVar6 + 0xc) + -1);
    if (-1 < *(int *)(puVar6 + 0xc) + -1) {
      lVar11 = lVar10 << 4;
      do {
        FUN_100094aa0(plVar1,*(undefined8 *)(lVar11 + puVar6[0xd]),&UNK_10198f3cf,0x200);
        lVar11 = lVar11 + -0x10;
        lVar10 = lVar10 + -1;
      } while (-1 < lVar10);
    }
    FUN_100308700(plVar1,uVar9);
    *(undefined4 *)(puVar6 + 10) = 0;
    *(undefined4 *)(puVar6 + 0xe) = 0;
    FUN_100218a00(*(undefined8 *)(*plVar1 + 0x630),uVar9);
    FUN_100048a40(&uStack_68,puVar6,0xffffffffffffffff);
    do {
      if ((uStack_68 == 0) || (uStack_60 = 0, *(int *)(uStack_68 + 0x80) < 1)) {
        if (uStack_68 != 0) {
          FUN_10013bc10(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x588);
        }
        FUN_10011c800(plVar1,0xb,uVar9);
        FUN_100251230(plVar1,puVar6);
        FUN_100218ee0(plVar1,uVar9);
        uVar5 = FUN_10006d8f0(plVar1,uVar9,4);
        if ((uVar5 & 0x600) == 0x600) {
          FUN_100067210(*plVar1,uVar9,0x10000000);
        }
        puStack_48 = (undefined8 *)0x0;
        lStack_40 = 0;
        uStack_38 = 0;
        uVar7 = func_0x000100131b40();
        if ((uVar7 & 2) == 0) {
          lVar10 = FUN_10013ab80(&puStack_48,plVar1 + 0xb1,puVar6,1);
          if (0 < lVar10) {
            puVar12 = (undefined8 *)&UNK_10198c24b;
            if (lStack_40 != 0) {
              puVar12 = puStack_48;
            }
            FUN_100076dd0(plVar1,*puVar6,puVar12,1);
          }
          FUN_100092760(plVar1,puVar6);
        }
        cVar3 = FUN_10013a720(plVar1 + 0xb1,uVar9,1);
        if (cVar3 == '\0') {
          if (under_debugger == '\0') {
            interr(0x4d);
            pcVar2 = (code *)swi(3);
            uVar9 = (*pcVar2)();
            return uVar9;
          }
          pcVar2 = (code *)swi(3);
          uVar9 = (*pcVar2)();
          return uVar9;
        }
        func_0x000100141080(*plVar1,uVar9);
        FUN_100111790(1,0,uVar9);
        uStack_98 = 1;
        uStack_90 = 0;
        FUN_1003aea00(&uStack_88,&uStack_98,0x3e);
        uStack_98 = 1;
        uStack_90 = 0;
        FUN_1003aea00(&uStack_78,&uStack_98,3);
        uStack_98 = 1;
        uStack_90 = 0;
        FUN_1003aea00(&uStack_68,&uStack_98,0x1b);
        uStack_98 = uStack_88 | uStack_78 | uStack_68;
        uStack_90 = uStack_80 | uStack_70 | CONCAT44(uStack_5c,uStack_60);
        func_0x00010027f690(plVar1,&uStack_98,1);
        lVar10 = FUN_10014fab0(plVar1,1);
        if (lVar10 != 0) {
          uVar8 = FUN_10006ac40(plVar1,uVar9);
          FUN_10015ea60(lVar10,uVar8);
        }
        FUN_10006c370(0x40,uVar9);
        if (puStack_48 == (undefined8 *)0x0) {
          return 1;
        }
        lStack_40 = 0;
        func_0x0001003afc60();
        return 1;
      }
      cVar3 = FUN_100214de0(plVar1,puVar6,*(undefined8 *)(uStack_68 + 0x88),1);
    } while (cVar3 != '\0');
    if (uStack_68 != 0) {
      FUN_10013bc10(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x588);
    }
  }
  return 0;
}

