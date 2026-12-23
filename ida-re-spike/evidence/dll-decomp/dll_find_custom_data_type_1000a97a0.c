// requested: find_custom_data_type
// resolved: find_custom_data_type @ 1000a97a0


ulonglong find_custom_data_type(longlong param_1)

{
  longlong lVar1;
  longlong *plVar2;
  longlong *plVar3;
  int iVar4;
  longlong lVar5;
  undefined *puVar6;
  ulonglong uVar7;
  undefined *puVar8;
  longlong *plVar9;
  undefined *puVar10;
  longlong *plVar11;
  undefined *puStack_48;
  longlong lStack_40;
  undefined8 uStack_38;
  
                    /* 0xa97a0  439  find_custom_data_type */
  plVar3 = *(longlong **)(lRam0000000101fddb40 + 0x5f0);
  puStack_48 = (undefined *)0x0;
  lStack_40 = 0;
  uStack_38 = 0;
  if (param_1 != 0) {
    lVar5 = func_0x0001015f0e20(param_1);
    lVar1 = lVar5 + 1;
    puVar6 = (undefined *)0x0;
    if (lVar1 != 0) {
      puVar6 = (undefined *)qvector_reserve(&puStack_48,0,lVar1,1);
      puStack_48 = puVar6;
    }
    lStack_40 = lVar1;
    func_0x0001015f0dc6(puVar6,param_1,lVar5);
    puStack_48[lVar5] = 0;
  }
  lVar1 = lStack_40;
  puVar6 = puStack_48;
  plVar2 = (longlong *)plVar3[3];
  plVar9 = (longlong *)plVar2[1];
  plVar11 = plVar2;
  if (*(char *)((longlong)plVar9 + 0x19) == '\0') {
    do {
      puVar10 = &UNK_10198c24b;
      if (lVar1 != 0) {
        puVar10 = puVar6;
      }
      puVar8 = &UNK_10198c24b;
      if (plVar9[5] != 0) {
        puVar8 = (undefined *)plVar9[4];
      }
      iVar4 = func_0x0001015f0e32(puVar8,puVar10);
      if (iVar4 < 0) {
        plVar9 = plVar9 + 2;
      }
      else {
        plVar11 = plVar9;
      }
      plVar9 = (longlong *)*plVar9;
    } while (*(char *)((longlong)plVar9 + 0x19) == '\0');
  }
  if (*(char *)((longlong)plVar11 + 0x19) == '\0') {
    puVar10 = &UNK_10198c24b;
    if (plVar11[5] != 0) {
      puVar10 = (undefined *)plVar11[4];
    }
    puVar8 = &UNK_10198c24b;
    if (lVar1 != 0) {
      puVar8 = puVar6;
    }
    iVar4 = func_0x0001015f0e32(puVar8,puVar10);
    if (-1 < iVar4) goto code_r0x0001000a6d7d;
  }
  plVar11 = plVar2;
code_r0x0001000a6d7d:
  if (puVar6 != (undefined *)0x0) {
    lStack_40 = 0;
    func_0x0001003afc60(puVar6);
  }
  if (plVar11 == (longlong *)plVar3[3]) {
    uVar7 = 0xffffffff;
  }
  else {
    uVar7 = (ulonglong)*(uint *)(plVar11 + 7);
    if (*(longlong *)(*plVar3 + uVar7 * 0x30) == 0) {
      uVar7 = 0xffffffff;
    }
  }
  return uVar7;
}

