// requested: get_debug_name_ea
// resolved: get_debug_name_ea @ 100097570


longlong get_debug_name_ea(longlong param_1)

{
  longlong lVar1;
  longlong lVar2;
  longlong *plVar3;
  int iVar4;
  longlong lVar5;
  undefined *puVar6;
  undefined *puVar7;
  longlong *plVar8;
  undefined *puVar9;
  longlong *plVar10;
  undefined *puStack_48;
  longlong lStack_40;
  undefined8 uStack_38;
  
                    /* 0x97570  566  get_debug_name_ea */
  if (param_1 == 0) {
    return -1;
  }
  lVar2 = *(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x698);
  puStack_48 = (undefined *)0x0;
  lStack_40 = 0;
  uStack_38 = 0;
  lVar5 = func_0x0001015f0e20(param_1);
  lVar1 = lVar5 + 1;
  puVar6 = (undefined *)0x0;
  if (lVar1 != 0) {
    puVar6 = (undefined *)qvector_reserve(&puStack_48,0,lVar1,1);
    puStack_48 = puVar6;
  }
  lStack_40 = lVar1;
  func_0x0001015f0dc6(puVar6,param_1,lVar5);
  lVar1 = lStack_40;
  puVar6 = puStack_48;
  puStack_48[lVar5] = 0;
  plVar3 = *(longlong **)(lVar2 + 0x50);
  plVar8 = (longlong *)plVar3[1];
  plVar10 = plVar3;
  if (*(char *)((longlong)plVar8 + 0x19) == '\0') {
    do {
      puVar9 = &UNK_10198c24b;
      if (lVar1 != 0) {
        puVar9 = puVar6;
      }
      puVar7 = &UNK_10198c24b;
      if (plVar8[5] != 0) {
        puVar7 = (undefined *)plVar8[4];
      }
      iVar4 = func_0x0001015f0e32(puVar7,puVar9);
      if (iVar4 < 0) {
        plVar8 = plVar8 + 2;
      }
      else {
        plVar10 = plVar8;
      }
      plVar8 = (longlong *)*plVar8;
    } while (*(char *)((longlong)plVar8 + 0x19) == '\0');
  }
  if (*(char *)((longlong)plVar10 + 0x19) == '\0') {
    puVar9 = &UNK_10198c24b;
    if (plVar10[5] != 0) {
      puVar9 = (undefined *)plVar10[4];
    }
    puVar7 = &UNK_10198c24b;
    if (lVar1 != 0) {
      puVar7 = puVar6;
    }
    iVar4 = func_0x0001015f0e32(puVar7,puVar9);
    if (-1 < iVar4) goto code_r0x00010008dbcd;
  }
  plVar10 = plVar3;
code_r0x00010008dbcd:
  if (puVar6 != (undefined *)0x0) {
    lStack_40 = 0;
    func_0x0001003afc60(puVar6);
  }
  if (plVar10 == *(longlong **)(lVar2 + 0x50)) {
    return -1;
  }
  return plVar10[7];
}

