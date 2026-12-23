// requested: build_snapshot_tree
// resolved: build_snapshot_tree @ 10020a8b0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void build_snapshot_tree(ulonglong *param_1)

{
  ulonglong *puVar1;
  ulonglong uVar2;
  code *pcVar3;
  char cVar4;
  int iVar5;
  longlong lVar6;
  undefined8 uVar7;
  longlong *plVar8;
  undefined8 *puVar9;
  longlong *plVar10;
  longlong *plVar11;
  ulonglong uVar12;
  longlong *plVar13;
  longlong *plVar14;
  undefined8 *puVar15;
  ulonglong *puVar16;
  undefined *puVar17;
  longlong *plVar18;
  longlong lVar19;
  undefined1 auStack_be8 [32];
  code *pcStack_bc8;
  longlong *plStack_bb8;
  longlong lStack_bb0;
  longlong *plStack_ba8;
  longlong lStack_ba0;
  ulonglong *puStack_b98;
  ulonglong *puStack_b90;
  undefined8 uStack_b88;
  uint uStack_b80;
  undefined4 uStack_b7c;
  longlong lStack_b68;
  longlong lStack_b60;
  longlong *plStack_b58;
  uint uStack_b50;
  undefined4 uStack_b4c;
  longlong **pplStack_b40;
  undefined8 uStack_b38;
  longlong **pplStack_b30;
  undefined8 uStack_b28;
  ulonglong *puStack_b18;
  undefined4 uStack_b08;
  undefined4 uStack_b04;
  uint uStack_b00;
  undefined4 uStack_afc;
  longlong lStack_af8;
  undefined8 uStack_af0;
  undefined8 uStack_ae8;
  longlong lStack_ae0;
  undefined8 uStack_ad8;
  undefined8 uStack_ad0;
  undefined8 uStack_ac8;
  undefined8 uStack_ac0;
  longlong alStack_ab8 [7];
  longlong *plStack_a80;
  undefined1 auStack_a78 [336];
  undefined8 uStack_928;
  undefined8 uStack_920;
  longlong lStack_918;
  longlong lStack_910;
  longlong lStack_888;
  undefined8 uStack_880;
  undefined8 uStack_878;
  undefined8 uStack_870;
  undefined8 uStack_868;
  undefined4 uStack_860;
  undefined8 uStack_858;
  undefined8 uStack_850;
  undefined8 uStack_848;
  longlong lStack_840;
  undefined8 uStack_838;
  undefined8 uStack_830;
  undefined8 uStack_828;
  undefined8 uStack_820;
  undefined8 uStack_818;
  undefined8 uStack_810;
  undefined8 uStack_808;
  undefined8 uStack_800;
  undefined8 uStack_7f8;
  undefined8 uStack_7f0;
  undefined8 uStack_7e8;
  undefined8 uStack_7e0;
  undefined8 uStack_7d8;
  undefined8 uStack_7d0;
  undefined8 uStack_7c8;
  undefined8 uStack_7c0;
  undefined8 uStack_7b8;
  undefined8 uStack_7b0;
  undefined8 uStack_7a8;
  undefined8 uStack_7a0;
  undefined8 uStack_798;
  undefined1 uStack_790;
  undefined2 uStack_788;
  undefined1 uStack_786;
  ulonglong uStack_778;
  ushort uStack_770;
  longlong lStack_768;
  longlong lStack_760;
  undefined8 uStack_758;
  undefined1 auStack_750 [128];
  undefined1 auStack_6d0 [264];
  undefined1 auStack_5c8 [4];
  undefined1 auStack_5c4 [580];
  undefined8 uStack_380;
  undefined1 auStack_369 [273];
  undefined1 auStack_258 [272];
  undefined1 auStack_148 [272];
  ulonglong uStack_38;
  
                    /* 0x20a8b0  117  build_snapshot_tree */
  uStack_38 = _DAT_101fb7140 ^ (ulonglong)auStack_be8;
  puStack_b90 = param_1;
  if (param_1 == (ulonglong *)0x0) goto code_r0x00010020b485;
  FUN_100206780();
  lVar19 = lRam0000000101fddb40;
  lStack_b60 = lRam0000000101fddb40;
  puVar17 = &UNK_10198c24b;
  if (*(longlong *)(lRam0000000101fddb40 + 0x20) != 0) {
    puVar17 = *(undefined **)(lRam0000000101fddb40 + 0x18);
  }
  qdirname(auStack_148,0x104,puVar17);
  lStack_768 = 0;
  lStack_760 = 0;
  uStack_758 = 0;
  plStack_bb8 = (longlong *)0x0;
  lStack_bb0 = 0;
  plStack_bb8 = (longlong *)FUN_1015ef998(0x1d8);
  *plStack_bb8 = (longlong)plStack_bb8;
  plStack_bb8[1] = (longlong)plStack_bb8;
  plStack_bb8[2] = (longlong)plStack_bb8;
  *(undefined2 *)(plStack_bb8 + 3) = 0x101;
  puVar17 = &UNK_10198c24b;
  if (*(longlong *)(lVar19 + 0x20) != 0) {
    puVar17 = *(undefined **)(lVar19 + 0x18);
  }
  qstrncpy(auStack_369 + 1,puVar17,0x104);
  if (*(char *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x130) == '\0') {
code_r0x00010020aa42:
    set_file_ext(auStack_369 + 1,0x104,auStack_369 + 1,&UNK_10198f3cf);
  }
  else {
    lVar6 = func_0x0001015f0dd8(auStack_369 + 1,0x2e);
    if ((lVar6 != 0) && (lVar6 = lVar6 + 1, lVar6 != 0)) {
      iVar5 = _stricmp(lVar6,&UNK_1019ab71c);
      if ((iVar5 != 0) &&
         ((iVar5 = _stricmp(lVar6,&UNK_101990358), iVar5 != 0 &&
          (iVar5 = _stricmp(lVar6,&UNK_10199035c), iVar5 != 0)))) {
        uVar7 = FUN_1003117e0(0);
        iVar5 = _stricmp(lVar6,uVar7);
        if (iVar5 != 0) {
          uVar7 = FUN_1003117e0(1);
          iVar5 = _stricmp(lVar6,uVar7);
          if (iVar5 != 0) goto code_r0x00010020aa61;
        }
      }
      goto code_r0x00010020aa42;
    }
  }
code_r0x00010020aa61:
  lVar6 = func_0x0001015f0e20(auStack_369 + 1);
  auStack_369[lVar6] = 0x5f;
  qstrncat(auStack_369 + 1,&UNK_101990368,0x104);
  lVar6 = *(longlong *)(lVar19 + 0x5e8);
  uStack_380 = 0xffffffffffffffff;
  lStack_b68 = lVar6;
  iVar5 = qfindfirst(auStack_369 + 1,auStack_5c8,0);
  while (iVar5 == 0) {
    pcStack_bc8 = (code *)0x0;
    qmakepath(auStack_258,0x104,auStack_148,auStack_5c4);
    lStack_af8 = 0;
    uStack_af0 = 0;
    uStack_ae8 = 0;
    lStack_ae0 = 0;
    uStack_ad8 = 0;
    uStack_ad0 = 0;
    uStack_ac8 = 0;
    uStack_ac0 = 0;
    plStack_a80 = (longlong *)0x0;
    pcStack_bc8 = FUN_100205410;
    FUN_1015efb3c(auStack_a78,0x38,6,&UNK_1002051d0);
    uStack_928 = 0;
    uStack_920 = 0;
    lStack_888 = 0;
    uStack_880 = 0;
    uStack_878 = 0;
    uStack_870 = 0x38e;
    uStack_868 = 0;
    uStack_860 = 0x40;
    uStack_858 = 0;
    uStack_850 = 0;
    uStack_848 = 0;
    lStack_840 = 0;
    uStack_838 = 0;
    uStack_830 = 0;
    uStack_828 = 0;
    uStack_820 = 0;
    uStack_818 = 0;
    uStack_810 = 0;
    uStack_808 = 0;
    uStack_800 = 0;
    uStack_7f8 = 0;
    uStack_7f0 = 0;
    uStack_7e8 = 0;
    uStack_7e0 = 0;
    uStack_7d8 = 0;
    uStack_7d0 = 0;
    uStack_7c8 = 0;
    uStack_7c0 = 0;
    uStack_7b8 = 0;
    uStack_7b0 = 0;
    uStack_7a8 = 0;
    uStack_7a0 = 0;
    uStack_798 = 0;
    uStack_790 = 0;
    uStack_788 = 0x100;
    uStack_786 = 0;
    cVar4 = FUN_1003124d0(&lStack_af8,auStack_258,0);
    if ((((cVar4 == '\0') ||
         (FUN_100311860(&lStack_af8,auStack_750,0x80,&lStack_768), lStack_760 == 0)) ||
        (lStack_918 != *(longlong *)(lVar6 + 0xf0))) || (lStack_910 != *(longlong *)(lVar6 + 0xf8)))
    {
      FUN_100310550(&lStack_af8);
      if (lStack_840 != 0) {
        uStack_838 = 0;
        func_0x0001003afc60();
        lStack_840 = 0;
        uStack_830 = 0;
      }
      if (lStack_888 != 0) {
        uStack_880 = 0;
        func_0x0001003afc60();
        lStack_888 = 0;
        uStack_878 = 0;
      }
      FUN_1015efbac(auStack_a78,0x38,6,FUN_100205410);
      if (plStack_a80 != (longlong *)0x0) {
        (**(code **)(*plStack_a80 + 0x20))(plStack_a80,plStack_a80 != alStack_ab8);
        plStack_a80 = (longlong *)0x0;
      }
      if (lStack_ae0 != 0) {
        uStack_ad8 = 0;
        func_0x0001003afc60();
        lStack_ae0 = 0;
        uStack_ad0 = 0;
      }
      if (lStack_af8 != 0) {
        uStack_af0 = 0;
        func_0x0001003afc60();
      }
    }
    else {
      qstrncpy(auStack_6d0,auStack_258,0x104);
      plVar11 = plStack_bb8;
      uStack_778 = *(ulonglong *)(lStack_768 + -8 + lStack_760 * 8);
      uStack_770 = (ushort)(uStack_870._4_4_ >> 2) & 1;
      plVar8 = (longlong *)plStack_bb8[1];
      uStack_b80 = 0;
      cVar4 = *(char *)((longlong)plVar8 + 0x19);
      uStack_b88 = plVar8;
      plVar10 = plStack_bb8;
      while (plVar13 = plVar8, cVar4 == '\0') {
        if (uStack_778 <= (ulonglong)plVar13[4]) {
          plVar8 = plVar13;
          plVar10 = plVar13;
        }
        else {
          plVar8 = plVar13 + 2;
        }
        uStack_b80 = (uint)(uStack_778 <= (ulonglong)plVar13[4]);
        cVar4 = *(char *)(*plVar8 + 0x19);
        plVar8 = (longlong *)*plVar8;
        uStack_b88 = plVar13;
      }
      if ((*(char *)((longlong)plVar10 + 0x19) != '\0') || (uStack_778 < (ulonglong)plVar10[4])) {
        if (lStack_bb0 == 0x8ad8f2fba93868) {
          FUN_10002b360();
code_r0x00010020b4bb:
          FUN_10002b360();
          pcVar3 = (code *)swi(3);
          (*pcVar3)();
          return;
        }
        pplStack_b40 = &plStack_bb8;
        uStack_b38 = 0;
        puVar9 = (undefined8 *)FUN_1015ef998(0x1d8);
        puVar9[4] = uStack_778;
        puVar9[5] = 0;
        puVar9[6] = 0;
        func_0x0001015f0dcc(puVar9 + 10,0,0x188);
        puVar9[7] = 0;
        puVar9[8] = 0;
        puVar9[9] = 0;
        *puVar9 = plVar11;
        puVar9[1] = plVar11;
        puVar9[2] = plVar11;
        *(undefined2 *)(puVar9 + 3) = 0;
        uStack_b38 = 0;
        uStack_b08 = (undefined4)uStack_b88;
        uStack_b04 = uStack_b88._4_4_;
        uStack_b00 = uStack_b80;
        uStack_afc = uStack_b7c;
        plVar10 = (longlong *)func_0x00010002b020(&plStack_bb8,&uStack_b08,puVar9);
      }
      FUN_100205670(plVar10 + 5,&uStack_778);
      FUN_100310550(&lStack_af8);
      if (lStack_840 != 0) {
        uStack_838 = 0;
        func_0x0001003afc60();
        lStack_840 = 0;
        uStack_830 = 0;
      }
      if (lStack_888 != 0) {
        uStack_880 = 0;
        func_0x0001003afc60();
        lStack_888 = 0;
        uStack_878 = 0;
      }
      FUN_1015efbac(auStack_a78,0x38,6,FUN_100205410);
      if (plStack_a80 != (longlong *)0x0) {
        (**(code **)(*plStack_a80 + 0x20))(plStack_a80,plStack_a80 != alStack_ab8);
        plStack_a80 = (longlong *)0x0;
      }
      if (lStack_ae0 != 0) {
        uStack_ad8 = 0;
        func_0x0001003afc60();
        lStack_ae0 = 0;
        uStack_ad0 = 0;
      }
      if (lStack_af8 != 0) {
        uStack_af0 = 0;
        func_0x0001003afc60();
      }
    }
    iVar5 = func_0x0001003c17a0(auStack_5c8);
  }
  *param_1 = 0;
  plStack_ba8 = (longlong *)0x0;
  lStack_ba0 = 0;
  plVar11 = (longlong *)FUN_1015ef998(0x30);
  *plVar11 = (longlong)plVar11;
  plVar11[1] = (longlong)plVar11;
  plVar11[2] = (longlong)plVar11;
  *(undefined2 *)(plVar11 + 3) = 0x101;
  plVar8 = (longlong *)*plStack_bb8;
  plVar10 = plStack_bb8;
  plStack_ba8 = plVar11;
  if (plVar8 != plStack_bb8) {
code_r0x00010020af80:
    puStack_b98 = (ulonglong *)plVar8[7];
    if (puStack_b98 != puStack_b98 + plVar8[8]) {
code_r0x00010020afa0:
      uVar2 = *puStack_b98;
      plVar13 = (longlong *)plVar10[1];
      cVar4 = *(char *)((longlong)plVar13 + 0x19);
      plVar18 = plVar10;
      while (cVar4 == '\0') {
        if ((ulonglong)plVar13[4] < uVar2) {
          plVar13 = plVar13 + 2;
        }
        else {
          plVar18 = plVar13;
        }
        plVar13 = (longlong *)*plVar13;
        cVar4 = *(char *)((longlong)plVar13 + 0x19);
      }
      if ((*(char *)((longlong)plVar18 + 0x19) != '\0') || (uVar2 < (ulonglong)plVar18[4])) {
        plVar18 = plVar10;
      }
      puVar16 = param_1;
      if (plVar18 != plVar10) {
        if (uVar2 < *param_1) {
          FUN_10004bc80(&UNK_1019ac060,plVar8 + 0x1a);
        }
        else {
          plVar13 = (longlong *)plVar11[1];
          cVar4 = *(char *)((longlong)plVar13 + 0x19);
          plVar14 = plVar11;
          while (cVar4 == '\0') {
            if ((ulonglong)plVar13[4] < uVar2) {
              plVar13 = plVar13 + 2;
            }
            else {
              plVar14 = plVar13;
            }
            plVar13 = (longlong *)*plVar13;
            cVar4 = *(char *)((longlong)plVar13 + 0x19);
          }
          if ((*(char *)((longlong)plVar14 + 0x19) != '\0') || (uVar2 < (ulonglong)plVar14[4])) {
            plVar14 = plVar11;
          }
          if (plVar14 != plVar11) {
            puVar16 = (ulonglong *)plVar14[5];
            if (*param_1 == *puVar16) goto code_r0x00010020b274;
            puVar9 = (undefined8 *)param_1[0x32];
            if (puVar9 == puVar9 + param_1[0x33]) {
code_r0x00010020b29d:
              FUN_10004bc80(&UNK_1019ac0a0,plVar8 + 0x1a);
              plVar10 = plStack_bb8;
              plVar11 = plStack_ba8;
              goto code_r0x00010020b2c4;
            }
            while (cVar4 = FUN_100209ac0(*puVar9,puVar16,0), cVar4 == '\0') {
              puVar9 = puVar9 + 1;
              if (puVar9 == (undefined8 *)(param_1[0x32] + param_1[0x33] * 8))
              goto code_r0x00010020b29d;
            }
            plVar10 = plStack_bb8;
            plVar11 = plStack_ba8;
            goto code_r0x00010020b274;
          }
          puVar1 = param_1 + 0x32;
          puVar15 = (undefined8 *)*puVar1;
          puVar9 = puVar15 + param_1[0x33];
          for (; puVar15 != puVar9; puVar15 = puVar15 + 1) {
            puVar16 = (ulonglong *)*puVar15;
            if (*puVar16 == uVar2) {
              if (puVar16 != (ulonglong *)0x0) goto code_r0x00010020b1b5;
              break;
            }
          }
          puStack_b18 = (ulonglong *)qalloc_or_throw(0x1a8);
          if (puStack_b18 == (ulonglong *)0x0) {
            puVar16 = (ulonglong *)0x0;
          }
          else {
            *puStack_b18 = 0;
            *(undefined2 *)(puStack_b18 + 1) = 0;
            puStack_b18[0x32] = 0;
            puStack_b18[0x33] = 0;
            puStack_b18[0x34] = 0;
            *(undefined1 *)((longlong)puStack_b18 + 10) = 0;
            *(undefined1 *)((longlong)puStack_b18 + 0x8a) = 0;
            puVar16 = puStack_b18;
          }
          qstrncpy((longlong)puVar16 + 10,plVar18 + 10,0x80);
          qstrncpy((longlong)puVar16 + 0x8a,plVar18 + 0x1a,0x104);
          *puVar16 = plVar18[5];
          *(short *)(puVar16 + 1) = (short)plVar18[6];
          if (param_1[0x34] < param_1[0x33] + 1) {
            uVar12 = qvector_reserve(puVar1,*puVar1,param_1[0x33] + 1,8);
            *puVar1 = uVar12;
          }
          *(ulonglong **)(*puVar1 + param_1[0x33] * 8) = puVar16;
          param_1[0x33] = param_1[0x33] + 1;
          plVar11 = plStack_ba8;
code_r0x00010020b1b5:
          plVar10 = (longlong *)plVar11[1];
          uStack_b50 = 0;
          cVar4 = *(char *)((longlong)plVar10 + 0x19);
          plStack_b58 = plVar10;
          plVar13 = plVar11;
          while (plVar18 = plVar10, cVar4 == '\0') {
            if (uVar2 <= (ulonglong)plVar18[4]) {
              plVar10 = plVar18;
              plVar13 = plVar18;
            }
            else {
              plVar10 = plVar18 + 2;
            }
            uStack_b50 = (uint)(uVar2 <= (ulonglong)plVar18[4]);
            cVar4 = *(char *)(*plVar10 + 0x19);
            plVar10 = (longlong *)*plVar10;
            plStack_b58 = plVar18;
          }
          if ((*(char *)((longlong)plVar13 + 0x19) != '\0') || (uVar2 < (ulonglong)plVar13[4])) {
            if (lStack_ba0 == 0x555555555555555) goto code_r0x00010020b4bb;
            pplStack_b30 = &plStack_ba8;
            uStack_b28 = 0;
            puVar9 = (undefined8 *)FUN_1015ef998(0x30);
            puVar9[4] = uVar2;
            puVar9[5] = 0;
            *puVar9 = plVar11;
            puVar9[1] = plVar11;
            puVar9[2] = plVar11;
            *(undefined2 *)(puVar9 + 3) = 0;
            uStack_b28 = 0;
            uStack_b88 = plStack_b58;
            uStack_b80 = uStack_b50;
            uStack_b7c = uStack_b4c;
            plVar13 = (longlong *)func_0x00010002b020(&plStack_ba8,&uStack_b88,puVar9);
          }
          plVar13[5] = (longlong)puVar16;
        }
        plVar10 = plStack_bb8;
        plVar11 = plStack_ba8;
      }
code_r0x00010020b274:
      puStack_b98 = puStack_b98 + 1;
      param_1 = puVar16;
      if (puStack_b98 == (ulonglong *)(plVar8[7] + plVar8[8] * 8)) goto code_r0x00010020b2c4;
      goto code_r0x00010020afa0;
    }
    goto code_r0x00010020b2c9;
  }
  goto code_r0x00010020b337;
code_r0x00010020b2c4:
  param_1 = puStack_b90;
code_r0x00010020b2c9:
  plVar13 = (longlong *)plVar8[2];
  if (*(char *)((longlong)plVar13 + 0x19) == '\0') {
    cVar4 = *(char *)(*plVar13 + 0x19);
    plVar8 = plVar13;
    plVar13 = (longlong *)*plVar13;
    while (cVar4 == '\0') {
      cVar4 = *(char *)(*plVar13 + 0x19);
      plVar8 = plVar13;
      plVar13 = (longlong *)*plVar13;
    }
  }
  else {
    cVar4 = *(char *)(plVar8[1] + 0x19);
    plVar18 = (longlong *)plVar8[1];
    plVar13 = plVar8;
    while ((plVar8 = plVar18, cVar4 == '\0' && (plVar13 == (longlong *)plVar8[2]))) {
      cVar4 = *(char *)(plVar8[1] + 0x19);
      plVar18 = (longlong *)plVar8[1];
      plVar13 = plVar8;
    }
  }
  if (plVar8 == plVar10) goto code_r0x00010020b328;
  goto code_r0x00010020af80;
code_r0x00010020b328:
  lVar6 = lStack_b68;
  lVar19 = lStack_b60;
code_r0x00010020b337:
  puVar17 = &UNK_10198c24b;
  if (*(longlong *)(lVar6 + 0xe0) != 0) {
    *param_1 = *(ulonglong *)(*(longlong *)(lVar6 + 0xd8) + -8 + *(longlong *)(lVar6 + 0xe0) * 8);
  }
  *(ushort *)(param_1 + 1) = (ushort)(*(uint *)(lVar6 + 0x104) >> 2) & 1;
  qstrncpy((longlong)param_1 + 10,lVar6 + 0x58,0x80);
  if (*(longlong *)(lVar19 + 0x20) != 0) {
    puVar17 = *(undefined **)(lVar19 + 0x18);
  }
  qstrncpy((longlong)param_1 + 0x8a,puVar17,0x104);
  cVar4 = *(char *)(plStack_ba8[1] + 0x19);
  plVar8 = (longlong *)plStack_ba8[1];
  while (cVar4 == '\0') {
    FUN_10002a4c0(&plStack_ba8,&plStack_ba8,plVar8[2]);
    plVar10 = (longlong *)*plVar8;
    func_0x0001015ef9d4(plVar8,0x30);
    plVar8 = plVar10;
    cVar4 = *(char *)((longlong)plVar10 + 0x19);
  }
  func_0x0001015ef9d4(plStack_ba8,0x30);
  qfindclose(auStack_5c8);
  cVar4 = *(char *)(plStack_bb8[1] + 0x19);
  plVar8 = (longlong *)plStack_bb8[1];
  while (cVar4 == '\0') {
    FUN_100205140(&plStack_bb8,&plStack_bb8,plVar8[2]);
    plVar10 = (longlong *)*plVar8;
    if (plVar8[7] != 0) {
      plVar8[8] = 0;
      func_0x0001003afc60();
      plVar8[7] = 0;
      plVar8[9] = 0;
    }
    func_0x0001015ef9d4(plVar8,0x1d8);
    plVar8 = plVar10;
    cVar4 = *(char *)((longlong)plVar10 + 0x19);
  }
  func_0x0001015ef9d4(plStack_bb8,0x1d8);
  if (lStack_768 != 0) {
    lStack_760 = 0;
    func_0x0001003afc60();
  }
code_r0x00010020b485:
  FUN_1015efaf0(uStack_38 ^ (ulonglong)auStack_be8);
  return;
}

