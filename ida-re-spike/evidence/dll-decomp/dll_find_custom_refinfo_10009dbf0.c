// requested: find_custom_refinfo
// resolved: find_custom_refinfo @ 10009dbf0


uint find_custom_refinfo(longlong param_1)

{
  longlong lVar1;
  longlong *plVar2;
  longlong lVar3;
  int iVar4;
  uint uVar5;
  longlong lVar6;
  undefined *puVar7;
  undefined *puVar8;
  longlong *plVar9;
  undefined *puVar10;
  longlong *plVar11;
  undefined *puStack_48;
  longlong lStack_40;
  undefined8 uStack_38;
  
                    /* 0x9dbf0  441  find_custom_refinfo */
  lVar3 = *(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x620);
  puStack_48 = (undefined *)0x0;
  lStack_40 = 0;
  uStack_38 = 0;
  if (param_1 != 0) {
    lVar6 = func_0x0001015f0e20(param_1);
    lVar1 = lVar6 + 1;
    puVar7 = (undefined *)0x0;
    if (lVar1 != 0) {
      puVar7 = (undefined *)qvector_reserve(&puStack_48,0,lVar1,1);
      puStack_48 = puVar7;
    }
    lStack_40 = lVar1;
    func_0x0001015f0dc6(puVar7,param_1,lVar6);
    puStack_48[lVar6] = 0;
  }
  lVar1 = lStack_40;
  puVar7 = puStack_48;
  plVar2 = *(longlong **)(lVar3 + 0x78);
  plVar9 = (longlong *)plVar2[1];
  plVar11 = plVar2;
  if (*(char *)((longlong)plVar9 + 0x19) == '\0') {
    do {
      puVar10 = &UNK_10198c24b;
      if (lVar1 != 0) {
        puVar10 = puVar7;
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
      puVar8 = puVar7;
    }
    iVar4 = func_0x0001015f0e32(puVar8,puVar10);
    if (-1 < iVar4) goto code_r0x00010009affd;
  }
  plVar11 = plVar2;
code_r0x00010009affd:
  if (puVar7 != (undefined *)0x0) {
    lStack_40 = 0;
    func_0x0001003afc60(puVar7);
  }
  if (plVar11 == *(longlong **)(lVar3 + 0x78)) {
    uVar5 = 0xffffffff;
  }
  else {
    uVar5 = *(uint *)(plVar11 + 7);
    if (*(longlong *)(*(longlong *)(lVar3 + 0x60) + (ulonglong)uVar5 * 0x10) == 0) {
      uVar5 = 0xffffffff;
    }
  }
  return uVar5;
}

