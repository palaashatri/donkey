// requested: create_filename_cmt
// resolved: create_filename_cmt @ 10025d8b0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void create_filename_cmt(void)

{
  ulonglong uVar1;
  longlong *plVar2;
  code *pcVar3;
  int iVar4;
  char cVar5;
  int iVar6;
  undefined4 uVar7;
  undefined8 uVar8;
  longlong lVar9;
  char *pcVar10;
  char *pcVar11;
  longlong lVar12;
  char *pcVar13;
  undefined *puVar14;
  undefined *puVar15;
  undefined1 auStack_878 [32];
  undefined *puStack_858;
  ulonglong uStack_850;
  ulonglong uStack_848;
  char *pcStack_840;
  char acStack_838 [2048];
  ulonglong uStack_38;
  
                    /* 0x25d8b0  219  create_filename_cmt */
  plVar2 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  uStack_38 = _DAT_101fb7140 ^ (ulonglong)auStack_878;
  uVar8 = FUN_1001da070(*plVar2,0x13);
  iVar6 = FUN_1002133e0(plVar2,uVar8,1000);
  puVar15 = &UNK_10198c24b;
  while (iVar4 = iVar6 + -1, 999 < iVar4) {
    puStack_858 = (undefined *)0x0;
    uStack_850 = 0;
    uStack_848 = 0;
    lVar9 = FUN_1002133a0(plVar2,&puStack_858,uVar8,iVar4);
    if (-1 < lVar9) {
      puVar14 = &UNK_10198c24b;
      if (uStack_850 != 0) {
        puVar14 = puStack_858;
      }
      FUN_100213b00(plVar2,uVar8,iVar6 + 1,puVar14);
    }
    iVar6 = iVar4;
    if (puStack_858 != (undefined *)0x0) {
      uStack_850 = 0;
      func_0x0001003afc60();
    }
  }
  pcVar13 = acStack_838;
  lVar9 = *plVar2;
  pcVar10 = *(char **)(lVar9 + 0x440);
  do {
    cVar5 = *pcVar10;
    pcVar10 = pcVar10 + 1;
    *pcVar13 = cVar5;
    if (cVar5 == '\0') goto code_r0x0001002590ff;
    pcVar13 = pcVar13 + 1;
  } while (pcVar13 != acStack_838 + 0x3ff);
  *pcVar13 = '\0';
code_r0x0001002590ff:
  if (acStack_838 + 0x400 <= pcVar13) {
    if (under_debugger == '\0') {
      interr(0x206);
      pcVar3 = (code *)swi(3);
      (*pcVar3)();
      return;
    }
    pcVar3 = (code *)swi(3);
    (*pcVar3)();
    return;
  }
  *pcVar13 = ' ';
  pcVar13 = pcVar13 + 1;
  if (acStack_838 + 0x400 <= pcVar13) {
    pcVar13 = acStack_838 + 0x3ff;
    acStack_838[0x3ff] = 0;
  }
  pcStack_840 = pcVar13;
  FUN_1001da150(lVar9,0x61,acStack_838 + 0x400,0x400);
  pcVar10 = acStack_838 + 0x400;
  cVar5 = FUN_1001da1c0(*plVar2,0x2d,0x10);
  if (cVar5 != '\0') {
    pcVar10 = (char *)func_0x0001003b49f0(acStack_838 + 0x400);
  }
  iVar6 = qsnprintf(pcVar13,acStack_838 + (0x400 - (longlong)pcVar13),&UNK_1019b2aa0,pcVar10);
  pcVar10 = pcVar13 + iVar6;
  if (acStack_838 + 0x400 <= pcVar10) goto code_r0x0001002593b2;
  pcVar11 = (char *)FUN_1000a0d50(plVar2);
  if (pcVar10 != acStack_838 + 0x3ff) {
    do {
      cVar5 = *pcVar11;
      pcVar11 = pcVar11 + 1;
      *pcVar10 = cVar5;
      if (cVar5 == '\0') goto code_r0x0001002591ef;
      pcVar10 = pcVar10 + 1;
    } while (pcVar10 != acStack_838 + 0x3ff);
  }
  *pcVar10 = '\0';
code_r0x0001002591ef:
  FUN_100213b00(plVar2,uVar8,1000,acStack_838);
  puStack_858 = (undefined *)0x0;
  uStack_850 = 0;
  uStack_848 = 0;
  lVar9 = FUN_1001da240(lRam0000000101fddb40,&puStack_858,0x45);
  if (lVar9 < 1) {
    uVar7 = getinf(5);
    lVar9 = func_0x0001003bf660(&UNK_1019b2470,0x1a,uVar7);
    if ((lVar9 != 0) && (lVar12 = func_0x0001015f0e20(lVar9), lVar12 != 0)) {
      uVar1 = lVar12 + 1;
      if (uStack_848 < uVar1) {
        puStack_858 = (undefined *)qvector_reserve(&puStack_858,puStack_858,uVar1,1);
      }
      uStack_850 = uVar1;
      func_0x0001015f0dc6(puStack_858,lVar9,lVar12);
      puStack_858[lVar12] = 0;
      goto code_r0x0001002592c0;
    }
    uStack_850 = 0;
  }
  else {
code_r0x0001002592c0:
    if (uStack_850 != 0) {
      puVar15 = puStack_858;
    }
  }
  qstpncpy(acStack_838 + 0x400,puVar15,0x400);
  if (puStack_858 != (undefined *)0x0) {
    uStack_850 = 0;
    func_0x0001003afc60();
  }
  iVar6 = qsnprintf(pcStack_840,acStack_838 + (0x400 - (longlong)pcVar13),&UNK_1019b2ab8,
                    acStack_838 + 0x400);
  pcVar10 = pcStack_840 + iVar6;
  if (pcVar10 < acStack_838 + 0x400) {
    pcVar13 = (char *)FUN_1000a0d50(plVar2);
    if (pcVar10 != acStack_838 + 0x3ff) {
      do {
        cVar5 = *pcVar13;
        pcVar13 = pcVar13 + 1;
        *pcVar10 = cVar5;
        if (cVar5 == '\0') goto code_r0x00010025935f;
        pcVar10 = pcVar10 + 1;
      } while (pcVar10 != acStack_838 + 0x3ff);
    }
    *pcVar10 = '\0';
code_r0x00010025935f:
    FUN_100213b00(plVar2,uVar8,0x3e9,acStack_838);
    FUN_1015efaf0(uStack_38 ^ (ulonglong)auStack_878);
    return;
  }
code_r0x0001002593b2:
  if (under_debugger == '\0') {
    interr(0x208);
    pcVar3 = (code *)swi(3);
    (*pcVar3)();
    return;
  }
  pcVar3 = (code *)swi(3);
  (*pcVar3)();
  return;
}

