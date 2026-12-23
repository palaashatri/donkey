// requested: cfg_get_cc_parm
// resolved: cfg_get_cc_parm @ 1002a1a90


void cfg_get_cc_parm(undefined1 param_1,undefined8 param_2)

{
  longlong lVar1;
  longlong *plVar2;
  char cVar3;
  int iVar4;
  longlong lVar5;
  undefined *puVar6;
  longlong lVar7;
  undefined *puVar8;
  longlong *plVar9;
  undefined *puVar10;
  longlong *plVar11;
  longlong lVar12;
  undefined *puStack_48;
  longlong lStack_40;
  undefined8 uStack_38;
  undefined *puStack_30;
  
                    /* 0x2a1a90  155  cfg_get_cc_parm */
  puStack_30 = &UNK_1002a1aaa;
  cVar3 = netnode_inited();
  if (cVar3 == '\0') {
    lVar12 = 0x101fddfc0;
  }
  else {
    lVar12 = *(longlong *)(lRam0000000101fddb40 + 0x668) + 0xd8;
  }
  puStack_30 = &UNK_1002a1ad5;
  lVar7 = func_0x00010023ee30(param_1);
  puStack_48 = (undefined *)0x0;
  lStack_40 = 0;
  uStack_38 = 0;
  if (lVar7 != 0) {
    lVar5 = func_0x0001015f0e20(lVar7);
    lVar1 = lVar5 + 1;
    puVar6 = (undefined *)0x0;
    if (lVar1 != 0) {
      puVar6 = (undefined *)qvector_reserve(&puStack_48,0,lVar1,1);
      puStack_48 = puVar6;
    }
    lStack_40 = lVar1;
    func_0x0001015f0dc6(puVar6,lVar7,lVar5);
    puStack_48[lVar5] = 0;
  }
  lVar7 = lStack_40;
  puVar6 = puStack_48;
  plVar2 = *(longlong **)(lVar12 + 0x10);
  plVar9 = (longlong *)plVar2[1];
  plVar11 = plVar2;
  if (*(char *)((longlong)plVar9 + 0x19) == '\0') {
    do {
      puVar10 = &UNK_10198c24b;
      if (lVar7 != 0) {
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
    if (lVar7 != 0) {
      puVar8 = puVar6;
    }
    iVar4 = func_0x0001015f0e32(puVar8,puVar10);
    if (-1 < iVar4) goto code_r0x0001002a0362;
  }
  plVar11 = plVar2;
code_r0x0001002a0362:
  if (puVar6 != (undefined *)0x0) {
    lStack_40 = 0;
    func_0x0001003afc60(puVar6);
    puStack_48 = (undefined *)0x0;
    uStack_38 = 0;
  }
  if ((plVar11 == *(longlong **)(lVar12 + 0x10)) ||
     (lVar7 = FUN_1002a0740(plVar11 + 7,param_2), lVar7 == 0)) {
    FUN_1002a0740(lVar12,param_2);
  }
  return;
}

