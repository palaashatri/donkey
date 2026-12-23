// requested: get_tryblks
// resolved: get_tryblks @ 1002accc0


longlong get_tryblks(longlong *param_1,ulonglong *param_2)

{
  char *pcVar1;
  ulonglong *puVar2;
  longlong *plVar3;
  ulonglong uVar4;
  int iVar5;
  longlong lVar6;
  longlong lVar7;
  longlong lVar8;
  ulonglong uVar9;
  ulonglong uVar10;
  ulonglong uVar11;
  longlong lVar12;
  longlong lVar13;
  longlong lVar14;
  longlong lVar15;
  longlong lVar16;
  undefined1 auStackX_8 [8];
  
                    /* 0x2accc0  824  get_tryblks */
  plVar3 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  uVar10 = *param_2;
  lVar14 = *(longlong *)(*plVar3 + 0x710);
  if ((uVar10 != 0xffffffffffffffff) && ((*(byte *)(plVar3[2] + 0xc) & 8) != 0)) {
    uVar10 = uVar10 & 0xfffffffffffffffe;
  }
  uVar11 = param_2[1];
  if ((uVar11 != 0xffffffffffffffff) && ((*(byte *)(plVar3[2] + 0xc) & 8) != 0)) {
    uVar11 = uVar11 & 0xfffffffffffffffe;
  }
  lVar15 = 0;
  lVar16 = 0;
  while( true ) {
    puVar2 = *(ulonglong **)(lVar14 + 0x28);
    uVar9 = *(longlong *)(lVar14 + 0x30) * 8 >> 3;
    while (uVar4 = uVar9, 0 < (longlong)uVar4) {
      uVar9 = uVar4 >> 1;
      if (puVar2[uVar9] < uVar10) {
        puVar2 = puVar2 + uVar9 + 1;
        uVar9 = uVar4 + (-1 - uVar9);
      }
    }
    if (puVar2 == *(ulonglong **)(lVar14 + 0x28) + *(longlong *)(lVar14 + 0x30)) {
      uVar10 = 0xffffffffffffffff;
    }
    else {
      uVar10 = *puVar2;
    }
    if (uVar11 <= uVar10) break;
    lVar6 = FUN_1002aa150(lVar14,param_1,auStackX_8,uVar10);
    lVar16 = lVar16 + lVar6;
    uVar10 = uVar10 + 1;
  }
  if (param_1 != (longlong *)0x0) {
    iVar5 = FUN_1002ac9b0(param_1);
    if (iVar5 != 0) {
      FUN_1003c5cc0(&UNK_1019b7618);
      if (*param_1 != 0) {
        FUN_10024b050(param_1,0);
        func_0x0001003afc60(*param_1);
        *param_1 = 0;
        param_1[2] = 0;
      }
      return 0;
    }
    lVar14 = (longlong)(int)param_1[1];
    if (0 < lVar14) {
      lVar6 = *param_1;
      lVar8 = 0;
      lVar7 = 0;
      do {
        *(undefined1 *)(lVar7 + 0x62 + lVar6) = 0;
        lVar6 = *param_1;
        if (*(char *)(lVar7 + 0x61 + lVar6) == '\0') {
          return lVar16;
        }
        if (*(longlong *)(lVar7 + 8 + lVar6) == 0) {
          return lVar16;
        }
        lVar8 = lVar8 + 1;
        lVar7 = lVar7 + 0x68;
      } while (lVar8 < lVar14);
      lVar7 = 1;
      lVar6 = lVar14;
      do {
        lVar8 = *param_1;
        puVar2 = *(ulonglong **)(lVar15 + lVar8);
        lVar13 = lVar15;
        for (lVar12 = lVar7; lVar12 < lVar14; lVar12 = lVar12 + 1) {
          lVar13 = lVar13 + 0x68;
          if (puVar2[1] <= **(ulonglong **)(lVar13 + lVar8)) break;
          if (*puVar2 <= **(ulonglong **)(lVar13 + lVar8)) {
            pcVar1 = (char *)(lVar13 + lVar8 + 0x62);
            *pcVar1 = *pcVar1 + '\x01';
            lVar8 = *param_1;
          }
        }
        lVar15 = lVar15 + 0x68;
        lVar7 = lVar7 + 1;
        lVar6 = lVar6 + -1;
      } while (lVar6 != 0);
    }
  }
  return lVar16;
}

