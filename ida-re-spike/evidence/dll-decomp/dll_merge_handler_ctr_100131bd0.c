// requested: merge_handler_ctr
// resolved: merge_handler_ctr @ 100131bd0


void merge_handler_ctr(longlong param_1,longlong param_2)

{
  int iVar1;
  longlong lVar2;
  char *pcVar3;
  undefined8 uVar4;
  undefined8 *puVar5;
  longlong *plVar6;
  ulonglong *puVar7;
  longlong lVar8;
  longlong *plVar9;
  longlong lVar10;
  ulonglong uVar11;
  char *pcVar12;
  ulonglong uVar13;
  ulonglong uVar14;
  ulonglong uVar15;
  char *pcStack_88;
  ulonglong uStack_80;
  ulonglong uStack_78;
  char *pcStack_70;
  ulonglong uStack_68;
  ulonglong uStack_60;
  ulonglong uStack_58;
  ulonglong uStack_50;
  ulonglong auStack_48 [2];
  
  if (param_2 == 0) goto code_r0x0001001296f4;
  pcStack_70 = (char *)0x0;
  uStack_68 = 0;
  uStack_60 = 0;
  lVar2 = func_0x0001015f0e20(param_2);
  uVar13 = lVar2 + 1;
  pcVar3 = (char *)0x0;
  if (uVar13 != 0) {
    pcVar3 = (char *)qvector_reserve(&pcStack_70,0,uVar13,1);
    pcStack_70 = pcVar3;
  }
  uStack_68 = uVar13;
  func_0x0001015f0dc6(pcVar3,param_2,lVar2);
  pcStack_70[lVar2] = '\0';
  pcStack_88 = (char *)0x0;
  uStack_80 = 0;
  uStack_78 = 0;
  pcVar3 = "";
  if (uStack_68 != 0) {
    pcVar3 = pcStack_70;
  }
  lVar2 = func_0x0001015f0da8(pcVar3,&UNK_101993de8);
  pcVar12 = pcVar3;
  if (lVar2 == 0) {
code_r0x000100129628:
    if (pcStack_88 != (char *)0x0) {
      uStack_80 = 0;
      func_0x0001003afc60();
    }
  }
  else {
    do {
      lVar8 = lVar2 - (longlong)pcVar12;
      if (lVar8 != 0) {
        lVar10 = uStack_80 - 1;
        if (uStack_80 == 0) {
          lVar10 = 0;
        }
        uVar13 = lVar10 + 1 + lVar8;
        if (uStack_78 < uVar13) {
          pcStack_88 = (char *)qvector_reserve(&pcStack_88,pcStack_88,uVar13,1);
        }
        pcStack_88[lVar8 + lVar10] = '\0';
        uStack_80 = uVar13;
        func_0x0001015f0dc6(pcStack_88 + lVar10,pcVar12,lVar8);
      }
      lVar8 = uStack_80 - 1;
      if (uStack_80 == 0) {
        lVar8 = 0;
      }
      uVar13 = lVar8 + 2;
      if (uStack_78 < uVar13) {
        pcStack_88 = (char *)qvector_reserve(&pcStack_88,pcStack_88,uVar13,1);
      }
      pcStack_88[lVar8 + 1] = '\0';
      pcStack_88[lVar8] = '_';
      pcVar12 = (char *)(lVar2 + 1);
      uStack_80 = uVar13;
      lVar2 = func_0x0001015f0da8(pcVar12,&UNK_101993de8);
    } while (lVar2 != 0);
    if (pcVar12 == pcVar3) goto code_r0x000100129628;
    if (*pcVar12 != '\0') {
      lVar8 = func_0x0001015f0e20(pcVar12);
      lVar2 = uStack_80 - 1;
      if (uStack_80 == 0) {
        lVar2 = 0;
      }
      uVar13 = lVar2 + 1 + lVar8;
      if (uStack_78 < uVar13) {
        pcStack_88 = (char *)qvector_reserve(&pcStack_88,pcStack_88,uVar13,1);
      }
      pcStack_88[lVar8 + lVar2] = '\0';
      uStack_80 = uVar13;
      func_0x0001015f0dc6(pcStack_88 + lVar2,pcVar12,lVar8);
    }
    uVar15 = uStack_60;
    uVar13 = uStack_68;
    pcVar3 = pcStack_70;
    pcStack_70 = pcStack_88;
    uStack_68 = uStack_80;
    uStack_60 = uStack_78;
    pcStack_88 = pcVar3;
    uStack_80 = uVar13;
    uStack_78 = uVar15;
    if (pcVar3 != (char *)0x0) {
      uStack_80 = 0;
      func_0x0001003afc60();
    }
  }
  uVar15 = 0;
  FUN_100130aa0(*(undefined8 *)(param_1 + 8),&uStack_58,&pcStack_70);
  FUN_10002e830(param_1 + 0x10,0x2f);
  uVar13 = uStack_50 - 1;
  if (uStack_50 == 0) {
    uVar13 = uVar15;
  }
  if (uVar13 != 0) {
    uVar11 = *(longlong *)(param_1 + 0x18) - 1;
    if (*(longlong *)(param_1 + 0x18) == 0) {
      uVar11 = uVar15;
    }
    uVar14 = uVar11 + 1 + uVar13;
    if (*(ulonglong *)(param_1 + 0x20) < uVar14) {
      uVar4 = qvector_reserve(param_1 + 0x10,*(undefined8 *)(param_1 + 0x10),uVar14,1);
      *(undefined8 *)(param_1 + 0x10) = uVar4;
    }
    *(ulonglong *)(param_1 + 0x18) = uVar14;
    *(undefined1 *)(*(longlong *)(param_1 + 0x10) + uVar11 + uVar13) = 0;
    func_0x0001015f0de4(*(longlong *)(param_1 + 0x10) + uVar11,uStack_58,uVar13);
  }
  if (uStack_58 != 0) {
    uStack_50 = uVar15;
    func_0x0001003afc60();
    uStack_58 = uVar15;
    auStack_48[0] = uVar15;
  }
  if (pcStack_70 != (char *)0x0) {
    uStack_68 = uVar15;
    func_0x0001003afc60();
  }
code_r0x0001001296f4:
  if (puRam0000000101fddcd0 == (undefined8 *)0x0) {
    pcStack_70 = &UNK_10012fadc;
    puVar5 = (undefined8 *)FUN_1015ef998(0x50);
    if (puVar5 == (undefined8 *)0x0) {
      puVar5 = (undefined8 *)0x0;
    }
    else {
      *(undefined4 *)(puVar5 + 1) = 0;
      puVar5[2] = 0;
      puVar5[3] = 0;
      puVar5[4] = 0;
      *puVar5 = &UNK_10199b800;
      puVar5[5] = 0;
      puVar5[6] = 0;
      pcStack_70 = &UNK_10012fb15;
      lVar2 = FUN_1015ef998(0x40);
      *(longlong *)lVar2 = lVar2;
      *(longlong *)(lVar2 + 8) = lVar2;
      *(longlong *)(lVar2 + 0x10) = lVar2;
      *(undefined2 *)(lVar2 + 0x18) = 0x101;
      puVar5[5] = lVar2;
      puVar5[7] = 0;
      puVar5[8] = 0;
      puVar5[9] = 0;
    }
    pcStack_70 = &UNK_10012fb49;
    puRam0000000101fddcd8 = puVar5;
    puVar5 = (undefined8 *)FUN_1015ef998(8);
    if (puVar5 == (undefined8 *)0x0) {
      puVar5 = (undefined8 *)0x0;
    }
    else {
      pcStack_70 = &UNK_10012fb62;
      uVar4 = create_dirtree(puVar5,puRam0000000101fddcd8);
      *puVar5 = uVar4;
    }
    puRam0000000101fddcd0 = puVar5;
  }
  if (*(int *)(param_1 + 0x28) == -1) {
    iVar1 = iRam0000000101fdde84 + 1;
    *(int *)(param_1 + 0x28) = iRam0000000101fdde84;
    iRam0000000101fdde84 = iVar1;
  }
  plVar9 = plRam0000000101fdddf0 + uRam0000000101fdddf8;
  if (lRam0000000101fdde68 == -1) {
    iVar1 = *(int *)(param_1 + 0x2c);
    plVar6 = plVar9;
    if (iVar1 == -1) {
      do {
        plVar9 = plVar6;
        if (plVar9 == plRam0000000101fdddf0) break;
        plVar6 = plVar9 + -1;
      } while (*(int *)(plVar9[-1] + 0x2c) == -2);
    }
    else if ((iVar1 != -2) && (lVar2 = uRam0000000101fdddf8 + -1, -1 < lVar2)) {
      plVar6 = plRam0000000101fdddf0 + lVar2;
      do {
        if (*(int *)(*plVar6 + 0x28) == iVar1) {
          plVar9 = plVar6 + 1;
          break;
        }
        plVar6 = plVar6 + -1;
        lVar2 = lVar2 + -1;
      } while (-1 < lVar2);
    }
  }
  else {
    plVar9 = plRam0000000101fdddf0 + lRam0000000101fdde68;
    lRam0000000101fdde68 = lRam0000000101fdde68 + 1;
  }
  uVar13 = (longlong)plVar9 - (longlong)plRam0000000101fdddf0 >> 3;
  auStack_48[0] = 0;
  auStack_48[1] = 0;
  if ((uVar13 != 0) && (plVar9 != plRam0000000101fdddf0 + uRam0000000101fdddf8)) {
    puVar7 = (ulonglong *)(plRam0000000101fdddf0[uVar13 - 1] + 0x10);
    if (auStack_48 != puVar7) {
      lVar8 = *(longlong *)(plRam0000000101fdddf0[uVar13 - 1] + 0x18);
      lVar2 = lVar8 + -1;
      if (lVar8 == 0) {
        lVar2 = 0;
      }
      if (lVar2 == 0) {
        auStack_48[1] = 0;
      }
      else {
        pcStack_70 = &UNK_10012fc6b;
        FUN_10002b4d0(auStack_48,*puVar7);
      }
    }
  }
  lVar2 = (longlong)plVar9 - (longlong)plRam0000000101fdddf0;
  if (uRam0000000101fdde00 < uRam0000000101fdddf8 + 1) {
    pcStack_70 = &UNK_10012fc9a;
    plRam0000000101fdddf0 =
         (longlong *)qvector_reserve(0x101fdddf0,plRam0000000101fdddf0,uRam0000000101fdddf8 + 1,8);
  }
  plVar9 = plRam0000000101fdddf0 + (lVar2 >> 3);
  pcStack_70 = &UNK_10012fcc5;
  func_0x0001015f0dc6(plVar9 + 1,plVar9,
                      (uRam0000000101fdddf8 * 8 - (longlong)plVar9) +
                      (longlong)plRam0000000101fdddf0 & 0xfffffffffffffff8);
  *plVar9 = param_1;
  uRam0000000101fdddf8 = uRam0000000101fdddf8 + 1;
  if (uVar13 < uRam0000000101fdddf8) {
    do {
      *(ulonglong *)(plRam0000000101fdddf0[uVar13] + 0x78) = uVar13;
      uVar13 = uVar13 + 1;
    } while (uVar13 < uRam0000000101fdddf8);
  }
  if ((*(byte *)(param_1 + 0x30) & 1) != 0) {
    if (uRam0000000101fdde38 < lRam0000000101fdde30 + 1U) {
      pcStack_70 = &UNK_10012fd22;
      lRam0000000101fdde28 =
           qvector_reserve(0x101fdde28,lRam0000000101fdde28,lRam0000000101fdde30 + 1U,8);
    }
    *(longlong *)(lRam0000000101fdde28 + lRam0000000101fdde30 * 8) = param_1;
    lRam0000000101fdde30 = lRam0000000101fdde30 + 1;
  }
  pcStack_70 = &UNK_10012fd4a;
  FUN_1001299c0(0x101fddcd0,param_1,auStack_48);
  if (auStack_48[0] != 0) {
    auStack_48[1] = 0;
    pcStack_70 = &UNK_10012fd5f;
    func_0x0001003afc60();
  }
  return;
}

