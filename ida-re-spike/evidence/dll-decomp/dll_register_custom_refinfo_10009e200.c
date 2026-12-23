// requested: register_custom_refinfo
// resolved: register_custom_refinfo @ 10009e200


/* WARNING: Removing unreachable block (ram,0x00010009cf2f) */
/* WARNING: Removing unreachable block (ram,0x00010009cdfb) */

ulonglong register_custom_refinfo(longlong param_1)

{
  longlong lVar1;
  char cVar2;
  longlong lVar3;
  longlong *plVar4;
  undefined8 uVar5;
  longlong lVar6;
  code *pcVar7;
  int iVar8;
  longlong lVar9;
  undefined *puVar10;
  int *piVar11;
  ulonglong uVar12;
  undefined *puVar13;
  longlong *plVar14;
  longlong *plVar15;
  undefined *puVar16;
  longlong *plVar17;
  longlong alStackX_10 [2];
  undefined8 uStackX_20;
  undefined *puStack_58;
  longlong lStack_50;
  undefined8 uStack_48;
  
                    /* 0x9e200  1546  register_custom_refinfo */
  lVar6 = *(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x620);
  plVar15 = (longlong *)(lVar6 + 0x60);
  if (0xf < *(ulonglong *)(lVar6 + 0x68)) {
    return 0xffffffff;
  }
  if (((param_1 == 0) || (lVar3 = *(longlong *)(param_1 + 8), lVar3 == 0)) ||
     (*(char *)(lVar6 + 0x90) == '\0')) {
code_r0x00010009cf38:
    uVar12 = 0xffffffff;
  }
  else {
    puStack_58 = (undefined *)0x0;
    lStack_50 = 0;
    uStack_48 = 0;
    alStackX_10[0] = param_1;
    lVar9 = func_0x0001015f0e20(lVar3);
    lVar1 = lVar9 + 1;
    puVar10 = (undefined *)0x0;
    if (lVar1 != 0) {
      puVar10 = (undefined *)qvector_reserve(&puStack_58,0,lVar1,1);
      puStack_58 = puVar10;
    }
    lStack_50 = lVar1;
    func_0x0001015f0dc6(puVar10,lVar3,lVar9);
    puVar10 = puStack_58;
    puStack_58[lVar9] = 0;
    plVar17 = *(longlong **)(lVar6 + 0x78);
    plVar4 = (longlong *)plVar17[1];
    cVar2 = *(char *)((longlong)plVar4 + 0x19);
    while (cVar2 == '\0') {
      puVar16 = &UNK_10198c24b;
      if (lStack_50 != 0) {
        puVar16 = puVar10;
      }
      puVar13 = &UNK_10198c24b;
      if (plVar4[5] != 0) {
        puVar13 = (undefined *)plVar4[4];
      }
      iVar8 = func_0x0001015f0e32(puVar13,puVar16);
      plVar14 = plVar4 + 2;
      if (-1 < iVar8) {
        plVar14 = plVar4;
        plVar17 = plVar4;
      }
      plVar4 = (longlong *)*plVar14;
      cVar2 = *(char *)((longlong)plVar4 + 0x19);
    }
    if (*(char *)((longlong)plVar17 + 0x19) == '\0') {
      puVar16 = &UNK_10198c24b;
      if (plVar17[5] != 0) {
        puVar16 = (undefined *)plVar17[4];
      }
      puVar13 = &UNK_10198c24b;
      if (lStack_50 != 0) {
        puVar13 = puVar10;
      }
      iVar8 = func_0x0001015f0e32(puVar13,puVar16);
      if (iVar8 < 0) goto code_r0x00010009cda5;
    }
    else {
code_r0x00010009cda5:
      plVar17 = *(longlong **)(lVar6 + 0x78);
    }
    if (puVar10 != (undefined *)0x0) {
      lStack_50 = 0;
      qfree(puVar10);
      puStack_58 = (undefined *)0x0;
      uStack_48 = 0;
    }
    if (plVar17 == *(longlong **)(lVar6 + 0x78)) {
      uVar12 = (ulonglong)*(uint *)(lVar6 + 0x68);
      if (*(uint *)(lVar6 + 0x68) != 0) goto code_r0x00010009ce24;
      uVar12 = 1;
    }
    else {
      uVar12 = (ulonglong)*(uint *)(plVar17 + 7);
      if ((*(uint *)(plVar17 + 7) == 0) || (*(ulonglong *)(lVar6 + 0x68) <= uVar12)) {
        if (under_debugger == '\0') {
          interr(0x56b);
          pcVar7 = (code *)swi(3);
          uVar12 = (*pcVar7)();
          return uVar12;
        }
        pcVar7 = (code *)swi(3);
        uVar12 = (*pcVar7)();
        return uVar12;
      }
      if (*(longlong *)(*plVar15 + uVar12 * 0x10) != 0) {
        return 0xffffffff;
      }
code_r0x00010009ce24:
      if (0x400 < (uint)uVar12) goto code_r0x00010009cf38;
    }
    iVar8 = (int)uVar12;
    if (*(ulonglong *)(lVar6 + 0x68) <= uVar12) {
      FUN_10009cf70(plVar15,iVar8 + 1);
    }
    plVar15 = (longlong *)(*plVar15 + uVar12 * 0x10);
    *plVar15 = param_1;
    if ((char)plVar15[1] == '\0') {
      lVar3 = *(longlong *)(param_1 + 8);
      puStack_58 = (undefined *)0x0;
      lStack_50 = 0;
      uStack_48 = 0;
      if (lVar3 != 0) {
        lVar9 = func_0x0001015f0e20(lVar3);
        lVar1 = lVar9 + 1;
        puVar10 = (undefined *)0x0;
        if (lVar1 != 0) {
          puVar10 = (undefined *)qvector_reserve(&puStack_58,0,lVar1,1);
          puStack_58 = puVar10;
        }
        lStack_50 = lVar1;
        func_0x0001015f0dc6(puVar10,lVar3,lVar9);
        puStack_58[lVar9] = 0;
        param_1 = alStackX_10[0];
      }
      piVar11 = (int *)FUN_100099c60(lVar6 + 0x78,&puStack_58);
      *piVar11 = iVar8;
      if (puStack_58 != (undefined *)0x0) {
        lStack_50 = 0;
        qfree();
      }
      uStackX_20 = 0xffffffffffffffff;
      netnode_check(&uStackX_20,*(undefined8 *)(lVar6 + 0x98),0,1);
      uVar5 = *(undefined8 *)(param_1 + 8);
      alStackX_10[0] = CONCAT44(alStackX_10[0]._4_4_,iVar8);
      *(undefined1 *)(plVar15 + 1) = 1;
      netnode_hashset(uStackX_20,uVar5,alStackX_10,4,0x48);
    }
  }
  return uVar12;
}

