// requested: set_segm_name
// resolved: set_segm_name @ 10020efc0


undefined8 set_segm_name(undefined8 *param_1,longlong param_2,uint param_3)

{
  longlong lVar1;
  undefined8 *puVar2;
  code *pcVar3;
  char cVar4;
  int iVar5;
  longlong lVar6;
  undefined *puVar7;
  undefined8 uVar8;
  undefined *puVar9;
  undefined *puVar10;
  undefined *puVar11;
  ulonglong uStack_88;
  ulonglong uStack_80;
  ulonglong uStack_78;
  ulonglong uStack_70;
  ulonglong uStack_68;
  ulonglong uStack_60;
  undefined *puStack_58;
  longlong lStack_50;
  undefined8 uStack_48;
  undefined *puStack_40;
  longlong lStack_38;
  undefined8 uStack_30;
  
                    /* 0x20efc0  1680  set_segm_name */
  puVar2 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  if ((param_1 == (undefined8 *)0x0) || (param_2 == 0)) {
    return 0;
  }
  puStack_58 = (undefined *)0x0;
  lStack_50 = 0;
  uStack_48 = 0;
  lVar6 = func_0x0001015f0e20(param_2);
  lVar1 = lVar6 + 1;
  puVar7 = (undefined *)0x0;
  if (lVar1 != 0) {
    puVar7 = (undefined *)qvector_reserve(&puStack_58,0,lVar1,1);
    puStack_58 = puVar7;
  }
  lStack_50 = lVar1;
  func_0x0001015f0dc6(puVar7,param_2,lVar6);
  puStack_58[lVar6] = 0;
  cVar4 = validate_name(&puStack_58,6,(param_3 & 0x80) << 3 | 1);
  if (cVar4 == '\0') {
    if (puStack_58 == (undefined *)0x0) {
      return 0;
    }
    lStack_50 = 0;
    qfree();
    return 0;
  }
  puStack_40 = (undefined *)0x0;
  lStack_38 = 0;
  uStack_30 = 0;
  if (param_1[2] != 0) {
    FUN_100081510(puVar2,&puStack_40,param_1,0);
    lVar1 = lStack_38;
    puVar11 = puStack_40;
    puVar7 = puStack_58;
    puVar10 = &UNK_10198c24b;
    if (lStack_38 != 0) {
      puVar10 = puStack_40;
    }
    puVar9 = &UNK_10198c24b;
    if (lStack_50 != 0) {
      puVar9 = puStack_58;
    }
    iVar5 = func_0x0001015f0e32(puVar9,puVar10);
    if (iVar5 == 0) {
      if (puVar11 != (undefined *)0x0) {
        lStack_38 = 0;
        qfree(puVar11);
        puStack_40 = (undefined *)0x0;
        uStack_30 = 0;
        puVar7 = puStack_58;
      }
      if (puVar7 != (undefined *)0x0) {
        lStack_50 = 0;
        qfree(puVar7);
      }
      return 1;
    }
    if (lVar1 != 0) goto code_r0x00010020e209;
  }
  puVar11 = &UNK_10198c24b;
code_r0x00010020e209:
  FUN_10006c370(0x19,param_1,puVar11);
  FUN_10007fe70(*puVar2,*param_1,(int)param_1[2]);
  iVar5 = FUN_10007f890(*puVar2,*param_1,&puStack_58);
  param_1[2] = (longlong)iVar5;
  cVar4 = func_0x00010004c1e0(param_1);
  if (cVar4 != '\0') {
    uStack_88 = 1;
    uStack_80 = 0;
    FUN_1003aea00(&uStack_78,&uStack_88,5);
    uStack_88 = 1;
    uStack_80 = 0;
    FUN_1003aea00(&uStack_68,&uStack_88,0x1b);
    uStack_88 = uStack_78 | uStack_68;
    uStack_80 = uStack_70 | uStack_60;
    func_0x00010027f690(puVar2,&uStack_88,1);
    FUN_10006c370(0x1a,param_1,puStack_58);
    if (puStack_40 != (undefined *)0x0) {
      lStack_38 = 0;
      qfree();
      puStack_40 = (undefined *)0x0;
      uStack_30 = 0;
    }
    if (puStack_58 != (undefined *)0x0) {
      lStack_50 = 0;
      qfree();
    }
    return 1;
  }
  if (under_debugger == '\0') {
    interr(0x4e7);
    pcVar3 = (code *)swi(3);
    uVar8 = (*pcVar3)();
    return uVar8;
  }
  pcVar3 = (code *)swi(3);
  uVar8 = (*pcVar3)();
  return uVar8;
}

