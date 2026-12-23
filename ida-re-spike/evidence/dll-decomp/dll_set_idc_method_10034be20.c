// requested: set_idc_method
// resolved: set_idc_method @ 10034be20


undefined8 set_idc_method(longlong *param_1,undefined8 param_2)

{
  longlong lVar1;
  char cVar2;
  longlong *plVar3;
  code *pcVar4;
  int iVar5;
  int iVar6;
  longlong lVar7;
  undefined8 uVar8;
  longlong lVar9;
  undefined *puVar10;
  longlong *plVar11;
  longlong *plVar12;
  longlong *plVar13;
  undefined8 uVar14;
  undefined *puVar15;
  undefined *puVar16;
  undefined8 uVar17;
  longlong *plStack_78;
  undefined8 uStack_70;
  undefined *puStack_68;
  longlong lStack_60;
  longlong lStack_58;
  longlong *plStack_50;
  uint uStack_48;
  undefined4 uStack_44;
  
                    /* 0x34be20  1642  set_idc_method */
  uVar17 = 0;
  lVar7 = func_0x0001015f0dd2(param_2,0x2e);
  uVar14 = uRam0000000101fe5a88;
  if (lVar7 == 0) {
    return 0;
  }
  qmutex_lock(uRam0000000101fe5a88);
  uVar8 = FUN_10034a670();
  iVar5 = FUN_100349af0(uVar8,param_2);
  if (iVar5 == 0x7fffffff) goto code_r0x00010034c03a;
  lVar7 = lVar7 + 1;
  puStack_68 = (undefined *)0x0;
  lStack_60 = 0;
  lStack_58 = 0;
  if (lVar7 != 0) {
    lVar9 = func_0x0001015f0e20(lVar7);
    lVar1 = lVar9 + 1;
    puVar10 = (undefined *)0x0;
    if (lVar1 != 0) {
      puVar10 = (undefined *)qvector_reserve(&puStack_68,0,lVar1,1);
      puStack_68 = puVar10;
    }
    lStack_60 = lVar1;
    func_0x0001015f0dc6(puVar10,lVar7,lVar9);
    puStack_68[lVar9] = 0;
  }
  lVar7 = lStack_60;
  puVar10 = puStack_68;
  plVar3 = (longlong *)*param_1;
  plVar12 = (longlong *)plVar3[1];
  uStack_48 = 0;
  cVar2 = *(char *)((longlong)plVar12 + 0x19);
  plVar13 = plVar3;
  plStack_50 = plVar12;
  while (cVar2 == '\0') {
    puVar16 = &UNK_10198c24b;
    if (lVar7 != 0) {
      puVar16 = puVar10;
    }
    puVar15 = &UNK_10198c24b;
    if (plVar12[5] != 0) {
      puVar15 = (undefined *)plVar12[4];
    }
    plStack_50 = plVar12;
    iVar6 = func_0x0001015f0e32(puVar15,puVar16);
    if (-1 < iVar6) {
      plVar13 = plVar12;
    }
    uStack_48 = (uint)(-1 < iVar6);
    plVar11 = plVar12 + 2;
    if (-1 < iVar6) {
      plVar11 = plVar12;
    }
    plVar12 = (longlong *)*plVar11;
    cVar2 = *(char *)((longlong)plVar12 + 0x19);
  }
  if (*(char *)((longlong)plVar13 + 0x19) == '\0') {
    puVar16 = &UNK_10198c24b;
    if (plVar13[5] != 0) {
      puVar16 = (undefined *)plVar13[4];
    }
    puVar15 = &UNK_10198c24b;
    if (lVar7 != 0) {
      puVar15 = puVar10;
    }
    iVar6 = func_0x0001015f0e32(puVar15,puVar16);
    if (iVar6 < 0) goto code_r0x00010034bf9f;
  }
  else {
code_r0x00010034bf9f:
    if (param_1[1] == 0x3ffffffffffffff) {
      FUN_10002b360();
      pcVar4 = (code *)swi(3);
      uVar14 = (*pcVar4)();
      return uVar14;
    }
    uStack_70 = 0;
    plStack_78 = param_1;
    plVar12 = (longlong *)FUN_1015ef998(0x40);
    plVar12[4] = (longlong)puStack_68;
    puStack_68 = (undefined *)0x0;
    plVar12[5] = lStack_60;
    lStack_60 = 0;
    plVar12[6] = lStack_58;
    lStack_58 = 0;
    *(undefined4 *)(plVar12 + 7) = 0;
    *plVar12 = (longlong)plVar3;
    plVar12[1] = (longlong)plVar3;
    plVar12[2] = (longlong)plVar3;
    *(undefined2 *)(plVar12 + 3) = 0;
    plStack_78 = plStack_50;
    uStack_70 = CONCAT44(uStack_44,uStack_48);
    plVar13 = (longlong *)func_0x00010002b020(param_1,&plStack_78);
  }
  *(int *)(plVar13 + 7) = iVar5;
  if (puStack_68 != (undefined *)0x0) {
    lStack_60 = 0;
    func_0x0001003afc60();
  }
  uVar17 = 1;
code_r0x00010034c03a:
  qmutex_unlock(uVar14);
  return uVar17;
}

