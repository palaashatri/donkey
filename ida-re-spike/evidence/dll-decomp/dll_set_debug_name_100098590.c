// requested: set_debug_name
// resolved: set_debug_name @ 100098590


undefined8 set_debug_name(ulonglong param_1,char *param_2)

{
  ulonglong uVar1;
  code *pcVar2;
  char cVar3;
  int iVar4;
  longlong lVar5;
  undefined *puVar6;
  longlong *plVar7;
  longlong *plVar8;
  undefined8 uVar9;
  longlong lVar10;
  undefined *puVar11;
  longlong *plVar12;
  undefined *puVar13;
  undefined8 *puVar14;
  longlong lVar15;
  undefined8 *puVar16;
  longlong *plVar17;
  longlong *plStackX_8;
  ulonglong uStackX_10;
  longlong *plStackX_18;
  longlong lStackX_20;
  undefined8 *puVar18;
  undefined4 uVar19;
  undefined8 in_stack_ffffffffffffff78;
  undefined8 uStack_78;
  longlong lStack_70;
  longlong lStack_68;
  undefined *puStack_60;
  longlong lStack_58;
  undefined8 uStack_50;
  
                    /* 0x98590  1617  set_debug_name */
  lVar15 = *(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x698);
  uStackX_10 = param_1;
  lStackX_20 = lVar15;
  if ((param_2 == (char *)0x0) || (*param_2 == '\0')) {
    plVar17 = *(longlong **)(lVar15 + 0x40);
    plVar7 = (longlong *)plVar17[1];
    cVar3 = *(char *)((longlong)plVar7 + 0x19);
    plVar8 = plVar17;
    while (cVar3 == '\0') {
      if ((ulonglong)plVar7[4] < param_1) {
        plVar7 = plVar7 + 2;
      }
      else {
        plVar8 = plVar7;
      }
      plVar7 = (longlong *)*plVar7;
      cVar3 = *(char *)((longlong)plVar7 + 0x19);
    }
    if (((*(char *)((longlong)plVar8 + 0x19) == '\0') && ((ulonglong)plVar8[4] <= param_1)) &&
       (plVar8 != plVar17)) {
      FUN_10008b570(lVar15,&plStackX_8);
      return 1;
    }
    return 0;
  }
  puStack_60 = (undefined *)0x0;
  lStack_58 = 0;
  uStack_50 = 0;
  lVar5 = func_0x0001015f0e20(param_2);
  lVar10 = lVar5 + 1;
  puVar6 = (undefined *)0x0;
  if (lVar10 != 0) {
    puVar6 = (undefined *)qvector_reserve(&puStack_60,0,lVar10,1);
    puStack_60 = puVar6;
  }
  lStack_58 = lVar10;
  func_0x0001015f0dc6(puVar6,param_2,lVar5);
  lVar10 = lStack_58;
  puVar6 = puStack_60;
  puStack_60[lVar5] = 0;
  plStackX_18 = (longlong *)(lVar15 + 0x50);
  plVar17 = (longlong *)*plStackX_18;
  plVar7 = (longlong *)plVar17[1];
  cVar3 = *(char *)((longlong)plVar7 + 0x19);
  plVar8 = plVar17;
  while (cVar3 == '\0') {
    puVar13 = &UNK_10198c24b;
    if (lVar10 != 0) {
      puVar13 = puVar6;
    }
    puVar11 = &UNK_10198c24b;
    if (plVar7[5] != 0) {
      puVar11 = (undefined *)plVar7[4];
    }
    iVar4 = func_0x0001015f0e32(puVar11,puVar13);
    plVar12 = plVar7 + 2;
    if (-1 < iVar4) {
      plVar12 = plVar7;
      plVar8 = plVar7;
    }
    plVar7 = (longlong *)*plVar12;
    cVar3 = *(char *)((longlong)plVar7 + 0x19);
  }
  uVar19 = (undefined4)((ulonglong)in_stack_ffffffffffffff78 >> 0x20);
  if (*(char *)((longlong)plVar8 + 0x19) == '\0') {
    puVar13 = &UNK_10198c24b;
    if (plVar8[5] != 0) {
      puVar13 = (undefined *)plVar8[4];
    }
    puVar11 = &UNK_10198c24b;
    if (lVar10 != 0) {
      puVar11 = puVar6;
    }
    iVar4 = func_0x0001015f0e32(puVar11,puVar13);
    uVar19 = (undefined4)((ulonglong)in_stack_ffffffffffffff78 >> 0x20);
    if ((-1 < iVar4) && (plVar8 != plVar17)) {
      uVar1 = plVar8[7];
      if (uVar1 == uStackX_10) {
        if (puVar6 != (undefined *)0x0) {
          lStack_58 = 0;
          qfree(puVar6);
        }
        return 1;
      }
      plStackX_8 = (longlong *)(lVar15 + 0x40);
      plVar17 = (longlong *)*plStackX_8;
      plVar7 = (longlong *)plVar17[1];
      cVar3 = *(char *)((longlong)plVar7 + 0x19);
      plVar12 = plVar17;
      while (cVar3 == '\0') {
        if ((ulonglong)plVar7[4] < uVar1) {
          plVar7 = plVar7 + 2;
        }
        else {
          plVar12 = plVar7;
        }
        plVar7 = (longlong *)*plVar7;
        cVar3 = *(char *)((longlong)plVar7 + 0x19);
      }
      if (((*(char *)((longlong)plVar12 + 0x19) != '\0') || (uVar1 < (ulonglong)plVar12[4])) ||
         (plVar12 == plVar17)) {
        if (under_debugger == '\0') {
          interr(0x6c6);
          pcVar2 = (code *)swi(3);
          uVar9 = (*pcVar2)();
          return uVar9;
        }
        pcVar2 = (code *)swi(3);
        uVar9 = (*pcVar2)();
        return uVar9;
      }
      puVar14 = (undefined8 *)plVar12[5];
      puVar18 = puVar14 + plVar12[6] * 3;
      puVar16 = puVar14;
      if (puVar14 != puVar18) {
        do {
          puVar13 = &UNK_10198c24b;
          if (puVar14[1] != 0) {
            puVar13 = (undefined *)*puVar14;
          }
          puVar11 = &UNK_10198c24b;
          if (lVar10 != 0) {
            puVar11 = puVar6;
          }
          iVar4 = func_0x0001015f0e32(puVar11,puVar13);
          uVar19 = (undefined4)((ulonglong)in_stack_ffffffffffffff78 >> 0x20);
          puVar16 = puVar14;
        } while ((iVar4 != 0) && (puVar14 = puVar14 + 3, puVar16 = puVar14, puVar14 != puVar18));
        puVar14 = (undefined8 *)plVar12[5];
      }
      if (puVar16 == puVar18) {
        if (under_debugger == '\0') {
          interr(0x6c7);
          pcVar2 = (code *)swi(3);
          uVar9 = (*pcVar2)();
          return uVar9;
        }
        pcVar2 = (code *)swi(3);
        uVar9 = (*pcVar2)();
        return uVar9;
      }
      lVar15 = ((longlong)puVar16 - (longlong)puVar14) / 6 +
               ((longlong)puVar16 - (longlong)puVar14 >> 0x3f);
      cVar3 = must_journal();
      plVar17 = plStackX_8;
      if (cVar3 != '\0') {
        puVar18 = puVar16;
        FUN_100087b30(plStackX_8,plVar12 + 4,1,(lVar15 >> 2) - (lVar15 >> 0x3f),puVar16,0x8b);
        uVar19 = (undefined4)((ulonglong)puVar18 >> 0x20);
      }
      FUN_10008cec0(plVar12 + 5,puVar16);
      if (plVar12[6] == 0) {
        FUN_100087130(&plStackX_8,plVar17,plVar12,0x88);
      }
      plVar17 = plStackX_18;
      FUN_100086eb0(&plStackX_18,plStackX_18,plVar8,0x85);
      lVar15 = lStackX_20;
      goto code_r0x000100094682;
    }
  }
  plVar17 = (longlong *)(lVar15 + 0x50);
code_r0x000100094682:
  FUN_1000872a0(&uStack_78,plVar17,&puStack_60,&uStackX_10,CONCAT44(uVar19,0x84));
  plVar17 = (longlong *)(lVar15 + 0x40);
  plVar7 = (longlong *)*plVar17;
  plVar8 = (longlong *)plVar7[1];
  cVar3 = *(char *)((longlong)plVar8 + 0x19);
  plVar12 = plVar7;
  while (cVar3 == '\0') {
    if ((ulonglong)plVar8[4] < uStackX_10) {
      plVar8 = plVar8 + 2;
    }
    else {
      plVar12 = plVar8;
    }
    plVar8 = (longlong *)*plVar8;
    cVar3 = *(char *)((longlong)plVar8 + 0x19);
  }
  if ((*(char *)((longlong)plVar12 + 0x19) != '\0') || (uStackX_10 < (ulonglong)plVar12[4])) {
    plVar12 = plVar7;
  }
  plVar8 = (longlong *)FUN_1000898b0(plVar17,&uStackX_10);
  cVar3 = must_journal();
  if (cVar3 != '\0') {
    FUN_100087b30(plVar17,&uStackX_10,plVar12 != plVar7,plVar8[1],&puStack_60,0x8a);
  }
  lVar15 = lStack_58;
  uStack_78 = 0;
  lStack_70 = 0;
  lStack_68 = 0;
  if (lStack_58 == 0) {
    uVar9 = 0;
  }
  else {
    uVar9 = qalloc_or_throw(lStack_58);
    lStack_68 = lVar15;
    uStack_78 = uVar9;
    func_0x0001015f0de4(uVar9,puStack_60,lVar15);
    lStack_70 = lVar15;
  }
  lVar15 = lStack_70;
  if ((ulonglong)plVar8[2] < plVar8[1] + 1U) {
    lVar10 = qvector_reserve(plVar8,*plVar8,plVar8[1] + 1U,0x18);
    *plVar8 = lVar10;
  }
  lVar10 = plVar8[1];
  lVar5 = *plVar8;
  *(undefined8 *)(lVar5 + lVar10 * 0x18) = uVar9;
  *(longlong *)(lVar5 + 8 + lVar10 * 0x18) = lVar15;
  *(longlong *)(lVar5 + 0x10 + lVar10 * 0x18) = lVar15;
  plVar8[1] = plVar8[1] + 1;
  if (puStack_60 != (undefined *)0x0) {
    lStack_58 = 0;
    qfree();
  }
  return 1;
}

