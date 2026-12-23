// requested: get_segm_by_name
// resolved: get_segm_by_name @ 100084430


/* WARNING: Removing unreachable block (ram,0x000100080cd4) */
/* WARNING: Removing unreachable block (ram,0x000100080cf7) */
/* WARNING: Removing unreachable block (ram,0x000100080d0f) */
/* WARNING: Removing unreachable block (ram,0x000100080d48) */
/* WARNING: Removing unreachable block (ram,0x000100080d50) */
/* WARNING: Removing unreachable block (ram,0x000100080d56) */
/* WARNING: Removing unreachable block (ram,0x000100080d5a) */
/* WARNING: Removing unreachable block (ram,0x000100080d64) */
/* WARNING: Removing unreachable block (ram,0x000100080d68) */
/* WARNING: Removing unreachable block (ram,0x000100080d7a) */
/* WARNING: Removing unreachable block (ram,0x000100080d74) */
/* WARNING: Removing unreachable block (ram,0x000100080d7d) */
/* WARNING: Removing unreachable block (ram,0x000100080d86) */
/* WARNING: Removing unreachable block (ram,0x000100080d90) */
/* WARNING: Removing unreachable block (ram,0x000100080d9a) */
/* WARNING: Removing unreachable block (ram,0x000100080d9e) */
/* WARNING: Removing unreachable block (ram,0x000100080da1) */
/* WARNING: Removing unreachable block (ram,0x000100080da5) */
/* WARNING: Removing unreachable block (ram,0x000100080db4) */
/* WARNING: Removing unreachable block (ram,0x000100080dba) */
/* WARNING: Removing unreachable block (ram,0x000100080dbf) */
/* WARNING: Removing unreachable block (ram,0x000100080e15) */
/* WARNING: Removing unreachable block (ram,0x000100080e1a) */

undefined8 * get_segm_by_name(char *param_1)

{
  char *pcVar1;
  char cVar2;
  ulonglong uVar3;
  longlong lVar4;
  longlong *plVar5;
  code *pcVar6;
  int iVar7;
  undefined4 uVar8;
  undefined8 *puVar9;
  longlong lVar10;
  longlong lVar11;
  undefined *puVar12;
  undefined *puVar13;
  undefined **ppuVar14;
  undefined *puVar15;
  char *pcVar16;
  longlong *plVar17;
  longlong *plVar18;
  longlong *plVar19;
  undefined *puStack_88;
  longlong lStack_80;
  undefined8 uStack_78;
  undefined *puStack_58;
  longlong lStack_50;
  undefined8 uStack_48;
  
                    /* 0x84430  768  get_segm_by_name */
  plVar5 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  if (param_1 == (char *)0x0) {
    return (undefined8 *)0x0;
  }
  if (((*param_1 == 's') && (param_1[1] == 'e')) && (param_1[2] == 'g')) {
    pcVar1 = param_1 + 3;
    pcVar16 = pcVar1;
    while ((-1 < *pcVar16 && (iVar7 = isdigit(*pcVar16), iVar7 != 0))) {
      pcVar16 = pcVar16 + 1;
    }
    if (((2 < (ulonglong)((longlong)pcVar16 - (longlong)pcVar1)) && (*pcVar16 == '\0')) &&
       ((iVar7 = atoi(pcVar1), iVar7 != -1 &&
        (puVar9 = (undefined8 *)FUN_10013aea0(plVar5 + 0xa7,iVar7), puVar9 != (undefined8 *)0x0))))
    {
      puStack_88 = (undefined *)0x0;
      lStack_80 = 0;
      uStack_78 = 0;
      plVar17 = *(longlong **)(*plVar5 + 0x6c0);
      uVar3 = puVar9[2];
      if ((uVar3 == 0) || ((ulonglong)plVar17[0xf] <= uVar3)) {
        uVar8 = FUN_10013ae20(*(longlong *)(*plVar17 + 0x668) + 0x538,*puVar9);
        FUN_10002cc20(&puStack_88,&UNK_1019933f8,uVar8);
      }
      else {
        ppuVar14 = (undefined **)(plVar17[0xe] + (longlong)(int)uVar3 * 0x38);
        if ((*(char *)((longlong)ppuVar14 + 0x34) != '\0') || (ppuVar14[1] < (undefined *)0x2))
        goto code_r0x000100080e6b;
        if (&puStack_88 != ppuVar14) {
          if (ppuVar14[1] == (undefined *)0x1) {
            lStack_80 = 0;
          }
          else {
            FUN_10002b4d0(&puStack_88,*ppuVar14);
          }
        }
      }
      puVar12 = puStack_88;
      lVar10 = lStack_80 + -1;
      if (lStack_80 == 0) {
        lVar10 = 0;
      }
      if (0 < lVar10) {
        puVar15 = &UNK_10198c24b;
        if (lStack_80 != 0) {
          puVar15 = puStack_88;
        }
        iVar7 = func_0x0001015f0e32(puVar15,param_1);
        if (iVar7 == 0) {
          if (puVar12 != (undefined *)0x0) {
            lStack_80 = 0;
            func_0x0001003afc60(puVar12);
          }
          return puVar9;
        }
      }
      if (puVar12 != (undefined *)0x0) {
        lStack_80 = 0;
        func_0x0001003afc60(puVar12);
        puStack_88 = (undefined *)0x0;
        uStack_78 = 0;
      }
    }
  }
  lVar4 = *(longlong *)(*plVar5 + 0x6c0);
  puStack_58 = (undefined *)0x0;
  lStack_50 = 0;
  uStack_48 = 0;
  lVar11 = func_0x0001015f0e20(param_1);
  lVar10 = lVar11 + 1;
  puVar12 = (undefined *)0x0;
  if (lVar10 != 0) {
    puVar12 = (undefined *)qvector_reserve(&puStack_58,0,lVar10,1);
    puStack_58 = puVar12;
  }
  lStack_50 = lVar10;
  func_0x0001015f0dc6(puVar12,param_1,lVar11);
  lVar10 = lStack_50;
  puVar12 = puStack_58;
  puStack_58[lVar11] = 0;
  plVar17 = (longlong *)(*(longlong **)(lVar4 + 0x48))[1];
  cVar2 = *(char *)((longlong)plVar17 + 0x19);
  plVar18 = *(longlong **)(lVar4 + 0x48);
  while (cVar2 == '\0') {
    puVar15 = &UNK_10198c24b;
    if (lVar10 != 0) {
      puVar15 = puVar12;
    }
    puVar13 = &UNK_10198c24b;
    if (plVar17[5] != 0) {
      puVar13 = (undefined *)plVar17[4];
    }
    iVar7 = func_0x0001015f0e32(puVar13,puVar15);
    if (iVar7 < 0) {
      plVar19 = plVar17 + 2;
      plVar17 = plVar18;
    }
    else {
      plVar19 = plVar17;
    }
    plVar18 = plVar17;
    plVar17 = (longlong *)*plVar19;
    cVar2 = *(char *)(*plVar19 + 0x19);
  }
  if (*(char *)((longlong)plVar18 + 0x19) == '\0') {
    puVar15 = &UNK_10198c24b;
    if (plVar18[5] != 0) {
      puVar15 = (undefined *)plVar18[4];
    }
    puVar13 = &UNK_10198c24b;
    if (lVar10 != 0) {
      puVar13 = puVar12;
    }
    iVar7 = func_0x0001015f0e32(puVar13,puVar15);
    if (iVar7 < 0) goto code_r0x000100080ca0;
  }
  else {
code_r0x000100080ca0:
    plVar18 = *(longlong **)(lVar4 + 0x48);
  }
  if (puVar12 != (undefined *)0x0) {
    lStack_50 = 0;
    func_0x0001003afc60(puVar12);
    puStack_58 = (undefined *)0x0;
    uStack_48 = 0;
  }
  if (plVar18 != *(longlong **)(lVar4 + 0x48)) {
    iVar7 = (int)plVar18[7];
    if ((iVar7 < 1) || (*(ulonglong *)(lVar4 + 0x78) <= (ulonglong)(longlong)iVar7)) {
      if (under_debugger != '\0') {
        pcVar6 = (code *)swi(3);
        puVar9 = (undefined8 *)(*pcVar6)();
        return puVar9;
      }
      interr(0x4e2);
code_r0x000100080e6b:
      if (under_debugger == '\0') {
        interr(0x4ed);
        pcVar6 = (code *)swi(3);
        puVar9 = (undefined8 *)(*pcVar6)();
        return puVar9;
      }
      pcVar6 = (code *)swi(3);
      puVar9 = (undefined8 *)(*pcVar6)();
      return puVar9;
    }
    lVar11 = (longlong)iVar7 * 0x38;
    lVar10 = *(longlong *)(lVar4 + 0x70);
    if (*(char *)(lVar11 + 0x34 + lVar10) != '\0') {
      if (under_debugger == '\0') {
        interr(0x4e3);
        pcVar6 = (code *)swi(3);
        puVar9 = (undefined8 *)(*pcVar6)();
        return puVar9;
      }
      pcVar6 = (code *)swi(3);
      puVar9 = (undefined8 *)(*pcVar6)();
      return puVar9;
    }
    if (*(longlong *)(lVar11 + 0x20 + lVar10) != 0) {
      puVar9 = (undefined8 *)FUN_10013ab00(plVar5 + 0xa7,**(undefined8 **)(lVar11 + 0x18 + lVar10));
      return puVar9;
    }
  }
  return (undefined8 *)0x0;
}

