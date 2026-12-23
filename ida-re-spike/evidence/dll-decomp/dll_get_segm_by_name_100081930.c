// requested: get_segm_by_name
// resolved: get_segm_by_name @ 100081930


/* WARNING: Removing unreachable block (ram,0x00010007e2f4) */
/* WARNING: Removing unreachable block (ram,0x00010007e317) */
/* WARNING: Removing unreachable block (ram,0x00010007e32f) */
/* WARNING: Removing unreachable block (ram,0x00010007e368) */
/* WARNING: Removing unreachable block (ram,0x00010007e370) */
/* WARNING: Removing unreachable block (ram,0x00010007e376) */
/* WARNING: Removing unreachable block (ram,0x00010007e37a) */
/* WARNING: Removing unreachable block (ram,0x00010007e384) */
/* WARNING: Removing unreachable block (ram,0x00010007e388) */
/* WARNING: Removing unreachable block (ram,0x00010007e39a) */
/* WARNING: Removing unreachable block (ram,0x00010007e394) */
/* WARNING: Removing unreachable block (ram,0x00010007e39d) */
/* WARNING: Removing unreachable block (ram,0x00010007e3a6) */
/* WARNING: Removing unreachable block (ram,0x00010007e3b0) */
/* WARNING: Removing unreachable block (ram,0x00010007e3ba) */
/* WARNING: Removing unreachable block (ram,0x00010007e3be) */
/* WARNING: Removing unreachable block (ram,0x00010007e3c1) */
/* WARNING: Removing unreachable block (ram,0x00010007e3c5) */
/* WARNING: Removing unreachable block (ram,0x00010007e3d4) */
/* WARNING: Removing unreachable block (ram,0x00010007e3da) */
/* WARNING: Removing unreachable block (ram,0x00010007e3df) */
/* WARNING: Removing unreachable block (ram,0x00010007e434) */
/* WARNING: Removing unreachable block (ram,0x00010007e439) */

undefined4 * get_segm_by_name(char *param_1)

{
  char *pcVar1;
  char cVar2;
  uint uVar3;
  longlong lVar4;
  longlong *plVar5;
  code *pcVar6;
  int iVar7;
  undefined4 uVar8;
  undefined4 *puVar9;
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
  
                    /* 0x81930  767  get_segm_by_name */
  plVar5 = *(longlong **)(lRam0000000101fc2c48 + 0x5a8);
  if (param_1 == (char *)0x0) {
    return (undefined4 *)0x0;
  }
  if (((*param_1 == 's') && (param_1[1] == 'e')) && (param_1[2] == 'g')) {
    pcVar1 = param_1 + 3;
    pcVar16 = pcVar1;
    while ((-1 < *pcVar16 && (iVar7 = isdigit(*pcVar16), iVar7 != 0))) {
      pcVar16 = pcVar16 + 1;
    }
    if (((2 < (ulonglong)((longlong)pcVar16 - (longlong)pcVar1)) && (*pcVar16 == '\0')) &&
       ((iVar7 = atoi(pcVar1), iVar7 != -1 &&
        (puVar9 = (undefined4 *)FUN_10012db10(plVar5 + 0x9e,iVar7), puVar9 != (undefined4 *)0x0))))
    {
      puStack_88 = (undefined *)0x0;
      lStack_80 = 0;
      uStack_78 = 0;
      plVar17 = *(longlong **)(*plVar5 + 0x600);
      uVar3 = puVar9[2];
      if ((uVar3 == 0) || ((ulonglong)plVar17[0xe] <= (ulonglong)uVar3)) {
        uVar8 = FUN_10012da90(*(longlong *)(*plVar17 + 0x5a8) + 0x4f0,*puVar9);
        FUN_10002cae0(&puStack_88,&UNK_10197ae38,uVar8);
      }
      else {
        ppuVar14 = (undefined **)(plVar17[0xd] + (longlong)(int)uVar3 * 0x38);
        if ((*(char *)((longlong)ppuVar14 + 0x34) != '\0') || (ppuVar14[1] < (undefined *)0x2))
        goto code_r0x00010007e48a;
        if (&puStack_88 != ppuVar14) {
          if (ppuVar14[1] == (undefined *)0x1) {
            lStack_80 = 0;
          }
          else {
            FUN_10002b380(&puStack_88,*ppuVar14);
          }
        }
      }
      puVar12 = puStack_88;
      lVar10 = lStack_80 + -1;
      if (lStack_80 == 0) {
        lVar10 = 0;
      }
      if (0 < lVar10) {
        puVar15 = &UNK_101974243;
        if (lStack_80 != 0) {
          puVar15 = puStack_88;
        }
        iVar7 = func_0x0001015e1702(puVar15,param_1);
        if (iVar7 == 0) {
          if (puVar12 != (undefined *)0x0) {
            lStack_80 = 0;
            func_0x0001003a0e10(puVar12);
          }
          return puVar9;
        }
      }
      if (puVar12 != (undefined *)0x0) {
        lStack_80 = 0;
        func_0x0001003a0e10(puVar12);
        puStack_88 = (undefined *)0x0;
        uStack_78 = 0;
      }
    }
  }
  lVar4 = *(longlong *)(*plVar5 + 0x600);
  puStack_58 = (undefined *)0x0;
  lStack_50 = 0;
  uStack_48 = 0;
  lVar11 = func_0x0001015e16f0(param_1);
  lVar10 = lVar11 + 1;
  puVar12 = (undefined *)0x0;
  if (lVar10 != 0) {
    puVar12 = (undefined *)qvector_reserve(&puStack_58,0,lVar10,1);
    puStack_58 = puVar12;
  }
  lStack_50 = lVar10;
  func_0x0001015e1696(puVar12,param_1,lVar11);
  lVar10 = lStack_50;
  puVar12 = puStack_58;
  puStack_58[lVar11] = 0;
  plVar17 = (longlong *)(*(longlong **)(lVar4 + 0x40))[1];
  cVar2 = *(char *)((longlong)plVar17 + 0x19);
  plVar18 = *(longlong **)(lVar4 + 0x40);
  while (cVar2 == '\0') {
    puVar15 = &UNK_101974243;
    if (lVar10 != 0) {
      puVar15 = puVar12;
    }
    puVar13 = &UNK_101974243;
    if (plVar17[5] != 0) {
      puVar13 = (undefined *)plVar17[4];
    }
    iVar7 = func_0x0001015e1702(puVar13,puVar15);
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
    puVar15 = &UNK_101974243;
    if (plVar18[5] != 0) {
      puVar15 = (undefined *)plVar18[4];
    }
    puVar13 = &UNK_101974243;
    if (lVar10 != 0) {
      puVar13 = puVar12;
    }
    iVar7 = func_0x0001015e1702(puVar13,puVar15);
    if (iVar7 < 0) goto code_r0x00010007e2c0;
  }
  else {
code_r0x00010007e2c0:
    plVar18 = *(longlong **)(lVar4 + 0x40);
  }
  if (puVar12 != (undefined *)0x0) {
    lStack_50 = 0;
    func_0x0001003a0e10(puVar12);
    puStack_58 = (undefined *)0x0;
    uStack_48 = 0;
  }
  if (plVar18 != *(longlong **)(lVar4 + 0x40)) {
    iVar7 = (int)plVar18[7];
    if ((iVar7 < 1) || (*(ulonglong *)(lVar4 + 0x70) <= (ulonglong)(longlong)iVar7)) {
      if (under_debugger != '\0') {
        pcVar6 = (code *)swi(3);
        puVar9 = (undefined4 *)(*pcVar6)();
        return puVar9;
      }
      interr(0x4e2);
code_r0x00010007e48a:
      if (under_debugger == '\0') {
        interr(0x4ed);
        pcVar6 = (code *)swi(3);
        puVar9 = (undefined4 *)(*pcVar6)();
        return puVar9;
      }
      pcVar6 = (code *)swi(3);
      puVar9 = (undefined4 *)(*pcVar6)();
      return puVar9;
    }
    lVar11 = (longlong)iVar7 * 0x38;
    lVar10 = *(longlong *)(lVar4 + 0x68);
    if (*(char *)(lVar11 + 0x34 + lVar10) != '\0') {
      if (under_debugger == '\0') {
        interr(0x4e3);
        pcVar6 = (code *)swi(3);
        puVar9 = (undefined4 *)(*pcVar6)();
        return puVar9;
      }
      pcVar6 = (code *)swi(3);
      puVar9 = (undefined4 *)(*pcVar6)();
      return puVar9;
    }
    if (*(longlong *)(lVar11 + 0x20 + lVar10) != 0) {
      puVar9 = (undefined4 *)FUN_10012d770(plVar5 + 0x9e,**(undefined4 **)(lVar11 + 0x18 + lVar10));
      return puVar9;
    }
  }
  return (undefined4 *)0x0;
}

