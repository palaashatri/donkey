// requested: parse_license_source_plugin_options
// resolved: parse_license_source_plugin_options @ 100421f10


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void parse_license_source_plugin_options
               (undefined8 *param_1,undefined1 *param_2,longlong *param_3,undefined8 *param_4)

{
  undefined8 uVar1;
  undefined8 uVar2;
  char cVar3;
  int iVar4;
  undefined *puVar5;
  ulonglong uVar6;
  undefined *puVar7;
  undefined8 *puVar8;
  longlong *plVar9;
  longlong lVar10;
  undefined *puVar11;
  longlong lVar12;
  undefined8 *puVar13;
  undefined *puVar14;
  bool bVar15;
  undefined1 auStack_1a8 [32];
  undefined8 *puStack_188;
  longlong lStack_180;
  undefined8 *puStack_178;
  longlong lStack_170;
  char cStack_168;
  undefined8 *puStack_160;
  longlong lStack_158;
  undefined8 uStack_150;
  uint uStack_148;
  longlong lStack_140;
  longlong lStack_138;
  longlong lStack_130;
  undefined8 *puStack_128;
  undefined *puStack_118;
  undefined8 uStack_110;
  ulonglong uStack_108;
  undefined8 uStack_100;
  short sStack_f8;
  undefined1 auStack_c0 [80];
  byte bStack_70;
  undefined8 uStack_68;
  undefined8 uStack_60;
  undefined8 uStack_58;
  ulonglong uStack_50;
  
                    /* 0x421f10  1280  parse_license_source_plugin_options */
  uStack_50 = _DAT_101fb7140 ^ (ulonglong)auStack_1a8;
  uStack_148 = 0;
  puStack_160 = (undefined8 *)0x0;
  lStack_158 = 0;
  uStack_150 = 0;
  puStack_128 = param_4;
  if ((ulonglong)param_3[1] < 2) {
code_r0x000100421f76:
    cStack_168 = '\0';
  }
  else {
    cVar3 = parse_plugin_options(&puStack_160,*param_3);
    cStack_168 = '\x01';
    if (cVar3 == '\0') goto code_r0x000100421f76;
  }
  uStack_68 = (undefined *)0x0;
  uStack_60 = 0;
  uStack_58 = 0;
  uStack_68 = (undefined *)qvector_reserve(&uStack_68,0,8,1);
  uStack_60 = 8;
  func_0x0001015f0dc6(uStack_68,&UNK_1019cdab8,7);
  puVar14 = uStack_68;
  uStack_68[7] = 0;
  puVar13 = puStack_160 + lStack_158 * 6;
  puVar11 = &UNK_10198c24b;
  for (puVar8 = puStack_160; puVar8 != puVar13; puVar8 = puVar8 + 6) {
    puVar7 = &UNK_10198c24b;
    if (uStack_60 != 0) {
      puVar7 = puVar14;
    }
    puVar5 = &UNK_10198c24b;
    if (puVar8[1] != 0) {
      puVar5 = (undefined *)*puVar8;
    }
    iVar4 = func_0x0001015f0e32(puVar5,puVar7);
    if (iVar4 == 0) goto code_r0x000100422021;
  }
  puVar8 = (undefined8 *)0x0;
code_r0x000100422021:
  if (puVar14 != (undefined *)0x0) {
    uStack_60 = 0;
    func_0x0001003afc60(puVar14);
  }
  if (puVar8 != (undefined8 *)0x0) {
    *(uint *)(param_2 + 0x14) = *(uint *)(param_2 + 0x14) & 0xfffffffe;
    FUN_10041ef40(&puStack_160,&UNK_1019cdab8);
  }
  uVar6 = param_3[1] - 1;
  if (param_3[1] == 0) {
    uVar6 = 0;
  }
  if (uVar6 < 6) {
    bVar15 = false;
  }
  else {
    iVar4 = strncmp(*param_3,&UNK_1019cdaa4,6);
    bVar15 = iVar4 == 0;
  }
  puVar8 = puStack_128;
  *(bool *)(param_1 + 5) = bVar15;
  if (bVar15 != false) {
    if (param_1[6] != 0) {
      param_1[7] = 0;
      func_0x0001003afc60();
      param_1[6] = 0;
      param_1[8] = 0;
    }
    FUN_10041ef40(&puStack_160,&UNK_1019cdaa4);
    uStack_68 = (undefined *)0x0;
    uStack_60 = 0;
    uStack_58 = 0;
    uStack_68 = (undefined *)qvector_reserve(&uStack_68,0,4,1);
    uStack_60 = 4;
    func_0x0001015f0dc6(uStack_68,&UNK_10199247c,3);
    lVar10 = uStack_60;
    puVar14 = uStack_68;
    uStack_68[3] = 0;
    puVar13 = puStack_160 + lStack_158 * 6;
    for (puVar8 = puStack_160; puVar8 != puVar13; puVar8 = puVar8 + 6) {
      puVar7 = &UNK_10198c24b;
      if (lVar10 != 0) {
        puVar7 = puVar14;
      }
      puVar5 = &UNK_10198c24b;
      if (puVar8[1] != 0) {
        puVar5 = (undefined *)*puVar8;
      }
      iVar4 = func_0x0001015f0e32(puVar5,puVar7);
      if (iVar4 == 0) goto code_r0x000100422173;
    }
    puVar8 = (undefined8 *)0x0;
code_r0x000100422173:
    if (puVar14 != (undefined *)0x0) {
      uStack_60 = 0;
      func_0x0001003afc60(puVar14);
      uStack_68 = (undefined *)0x0;
      uStack_58 = 0;
    }
    if (puVar8 != (undefined8 *)0x0) {
      if (puVar8[4] != 0) {
        puVar11 = (undefined *)puVar8[3];
      }
      lStack_170 = (longlong)&uStack_58 + 4;
      puStack_178 = &uStack_58;
      lStack_180 = (longlong)&uStack_60 + 4;
      puStack_188 = &uStack_60;
      iVar4 = qsscanf(puVar11,&UNK_101990de8,&uStack_68,(longlong)&uStack_68 + 4);
      if (iVar4 == 6) {
        *param_2 = (undefined1)uStack_68;
        param_2[1] = uStack_68._4_1_;
        param_2[2] = (undefined1)uStack_60;
        param_2[3] = uStack_60._4_1_;
        param_2[4] = (undefined1)uStack_58;
        param_2[5] = uStack_58._4_1_;
      }
      FUN_10041ef40(&puStack_160,&UNK_10199247c);
    }
    FUN_10029ef60(&puStack_118,param_1,*(undefined2 *)(param_1 + 3));
    if (uStack_108 < 2) {
      FUN_10002b4d0(&uStack_110,&UNK_1019c3658,9);
    }
    if (sStack_f8 == 0) {
      sStack_f8 = -0x66;
    }
    cVar3 = FUN_100371000(&puStack_118,&puStack_160,&UNK_101990d90);
    if (cVar3 != '\0') {
      *(byte *)(param_1 + 4) = ~bStack_70 & 1;
      uVar1 = *param_1;
      uVar6 = param_1[1];
      uVar2 = param_1[2];
      *param_1 = uStack_110;
      param_1[1] = uStack_108;
      param_1[2] = uStack_100;
      *(short *)(param_1 + 3) = sStack_f8;
      uStack_110 = uVar1;
      uStack_108 = uVar6;
      uStack_100 = uVar2;
    }
    puStack_118 = &UNK_1019b71b0;
    FUN_10029f670(auStack_c0);
    FUN_10029f670(&uStack_110);
    goto code_r0x0001004224d2;
  }
  lStack_140 = 0;
  lStack_138 = 0;
  lStack_130 = 0;
  lVar10 = puStack_128[1];
  if (lVar10 != 0) {
    lStack_140 = qalloc_or_throw(lVar10);
    lStack_130 = lVar10;
    func_0x0001015f0de4(lStack_140,*puVar8,lVar10);
    lStack_138 = lVar10;
  }
  if (cStack_168 == '\0') {
    puVar14 = uStack_68;
  }
  else {
    uStack_68 = (undefined *)0x0;
    uStack_60 = 0;
    uStack_58 = 0;
    uStack_68 = (undefined *)qvector_reserve(&uStack_68,0,8,1);
    uStack_60 = 8;
    func_0x0001015f0dc6(uStack_68,&UNK_1019cdab0,7);
    lVar10 = uStack_60;
    puVar14 = uStack_68;
    uStack_68[7] = 0;
    uStack_148 = 1;
    puVar13 = puStack_160 + lStack_158 * 6;
    for (puVar8 = puStack_160; puVar8 != puVar13; puVar8 = puVar8 + 6) {
      puVar7 = &UNK_10198c24b;
      if (lVar10 != 0) {
        puVar7 = puVar14;
      }
      puVar5 = &UNK_10198c24b;
      if (puVar8[1] != 0) {
        puVar5 = (undefined *)*puVar8;
      }
      iVar4 = func_0x0001015f0e32(puVar5,puVar7);
      if (iVar4 == 0) goto code_r0x0001004223ea;
    }
  }
  puVar8 = (undefined8 *)0x0;
code_r0x0001004223ea:
  if (((uStack_148 & 1) != 0) && (puVar14 != (undefined *)0x0)) {
    uStack_60 = 0;
    func_0x0001003afc60(puVar14);
    uStack_68 = (undefined *)0x0;
    uStack_58 = 0;
  }
  if (puVar8 == (undefined8 *)0x0) {
    if (param_3[1] != 0) {
      puVar11 = (undefined *)*param_3;
    }
    cVar3 = qfileexist(puVar11);
    if ((cVar3 != '\0') && (&lStack_140 != param_3)) {
      lVar10 = param_3[1] + -1;
      if (param_3[1] == 0) {
        lVar10 = 0;
      }
      if (lVar10 == 0) goto code_r0x000100422487;
      FUN_10002b4d0(&lStack_140,*param_3);
    }
  }
  else if (&lStack_140 != puVar8 + 3) {
    lVar10 = puVar8[4] + -1;
    if (puVar8[4] == 0) {
      lVar10 = 0;
    }
    if (lVar10 == 0) {
code_r0x000100422487:
      lStack_138 = 0;
    }
    else {
      FUN_10002b4d0(&lStack_140,puVar8[3]);
    }
  }
  lVar10 = param_1[6];
  uVar1 = param_1[7];
  uVar2 = param_1[8];
  param_1[6] = lStack_140;
  param_1[7] = lStack_138;
  param_1[8] = lStack_130;
  lStack_140 = lVar10;
  lStack_138 = uVar1;
  lStack_130 = uVar2;
  if (lVar10 != 0) {
    lStack_138 = 0;
    func_0x0001003afc60();
  }
code_r0x0001004224d2:
  if (puStack_160 != (undefined8 *)0x0) {
    if (lStack_158 != 0) {
      lVar12 = 0;
      lVar10 = lStack_158;
      do {
        plVar9 = (longlong *)((longlong)puStack_160 + lVar12);
        if (plVar9[3] != 0) {
          plVar9[4] = 0;
          func_0x0001003afc60();
          plVar9[3] = 0;
          plVar9[5] = 0;
        }
        if (*plVar9 != 0) {
          plVar9[1] = 0;
          func_0x0001003afc60();
          *plVar9 = 0;
          plVar9[2] = 0;
        }
        lVar12 = lVar12 + 0x30;
        lVar10 = lVar10 + -1;
      } while (lVar10 != 0);
    }
    lStack_158 = 0;
    func_0x0001003afc60(puStack_160);
  }
  FUN_1015efaf0(uStack_50 ^ (ulonglong)auStack_1a8);
  return;
}

