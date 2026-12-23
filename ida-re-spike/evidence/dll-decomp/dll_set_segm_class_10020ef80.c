// requested: set_segm_class
// resolved: set_segm_class @ 10020ef80


undefined8 set_segm_class(longlong param_1,longlong param_2,uint param_3)

{
  ulonglong uVar1;
  undefined8 *puVar2;
  code *pcVar3;
  undefined *puVar4;
  char cVar5;
  int iVar6;
  longlong lVar7;
  undefined *puVar8;
  undefined8 uVar9;
  undefined *puVar10;
  undefined *puVar11;
  bool bVar12;
  ulonglong uStack_88;
  ulonglong uStack_80;
  ulonglong uStack_78;
  ulonglong uStack_70;
  ulonglong uStack_68;
  ulonglong uStack_60;
  undefined *puStack_58;
  ulonglong uStack_50;
  undefined8 uStack_48;
  undefined *puStack_40;
  longlong lStack_38;
  undefined8 uStack_30;
  
                    /* 0x20ef80  1678  set_segm_class */
  puVar2 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  if ((param_1 == 0) || (param_2 == 0)) {
code_r0x00010020db54:
    uVar9 = 0;
  }
  else {
    puStack_58 = (undefined *)0x0;
    uStack_50 = 0;
    uStack_48 = 0;
    lVar7 = func_0x0001015f0e20(param_2);
    uVar1 = lVar7 + 1;
    puVar8 = (undefined *)0x0;
    if (uVar1 != 0) {
      puVar8 = (undefined *)qvector_reserve(&puStack_58,0,uVar1,1);
      puStack_58 = puVar8;
    }
    uStack_50 = uVar1;
    func_0x0001015f0dc6(puVar8,param_2,lVar7);
    puStack_58[lVar7] = 0;
    if (1 < uStack_50) {
      cVar5 = validate_name(&puStack_58,6,(param_3 & 0x80) << 3 | 1);
      if (cVar5 == '\0') {
        if (puStack_58 != (undefined *)0x0) {
          uStack_50 = 0;
          qfree();
        }
        goto code_r0x00010020db54;
      }
    }
    puStack_40 = (undefined *)0x0;
    lStack_38 = 0;
    uStack_30 = 0;
    FUN_100081190(puVar2,&puStack_40,param_1);
    puVar4 = puStack_40;
    puVar8 = puStack_58;
    bVar12 = lStack_38 != 0;
    puVar11 = &UNK_10198c24b;
    if (lStack_38 != 0) {
      puVar11 = puStack_40;
    }
    puVar10 = &UNK_10198c24b;
    if (uStack_50 != 0) {
      puVar10 = puStack_58;
    }
    iVar6 = func_0x0001015f0e32(puVar10,puVar11);
    if (iVar6 == 0) {
      if (puVar4 != (undefined *)0x0) {
        lStack_38 = 0;
        qfree(puVar4);
        puStack_40 = (undefined *)0x0;
        uStack_30 = 0;
        puVar8 = puStack_58;
      }
      if (puVar8 != (undefined *)0x0) {
        uStack_50 = 0;
        qfree(puVar8);
      }
      uVar9 = 1;
    }
    else {
      puVar8 = &UNK_10198c24b;
      if (bVar12) {
        puVar8 = puVar4;
      }
      FUN_10006c370(0x1b,param_1,puVar8);
      FUN_10007fdf0(*puVar2,*(undefined4 *)(param_1 + 0x18));
      iVar6 = FUN_10007f7d0(*puVar2,&puStack_58);
      *(longlong *)(param_1 + 0x18) = (longlong)iVar6;
      puVar8 = &UNK_10198c24b;
      if (uStack_50 != 0) {
        puVar8 = puStack_58;
      }
      FUN_10020e8e0(param_1,puVar8);
      cVar5 = func_0x00010004c1e0(param_1);
      if (cVar5 == '\0') {
        if (under_debugger == '\0') {
          interr(0x4e6);
          pcVar3 = (code *)swi(3);
          uVar9 = (*pcVar3)();
          return uVar9;
        }
        pcVar3 = (code *)swi(3);
        uVar9 = (*pcVar3)();
        return uVar9;
      }
      uStack_88 = 1;
      uStack_80 = 0;
      FUN_1003aea00(&uStack_78,&uStack_88,5);
      uStack_88 = 1;
      uStack_80 = 0;
      FUN_1003aea00(&uStack_68,&uStack_88,0x1b);
      uStack_88 = uStack_78 | uStack_68;
      uStack_80 = uStack_70 | uStack_60;
      func_0x00010027f690(puVar2,&uStack_88,1);
      puVar8 = &UNK_10198c24b;
      if (uStack_50 != 0) {
        puVar8 = puStack_58;
      }
      FUN_10006c370(0x1c,param_1,puVar8);
      if (puStack_40 != (undefined *)0x0) {
        lStack_38 = 0;
        qfree();
        puStack_40 = (undefined *)0x0;
        uStack_30 = 0;
      }
      if (puStack_58 != (undefined *)0x0) {
        uStack_50 = 0;
        qfree();
      }
      uVar9 = 1;
    }
  }
  return uVar9;
}

