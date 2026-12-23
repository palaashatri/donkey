// requested: vcred_init
// resolved: vcred_init @ 100374680


void vcred_init(longlong param_1)

{
  undefined8 uVar1;
  undefined8 uVar2;
  undefined8 uVar3;
  undefined8 uVar4;
  bool bVar5;
  ulonglong uVar6;
  undefined *puVar7;
  char cVar8;
  int iVar9;
  longlong lVar10;
  undefined *puVar11;
  uint uVar12;
  longlong lVar13;
  char *pcVar14;
  longlong lVar15;
  char *pcVar16;
  ulonglong uVar17;
  char *pcStack_e8;
  ulonglong uStack_e0;
  ulonglong uStack_d8;
  char *pcStack_d0;
  ulonglong uStack_c8;
  ulonglong uStack_c0;
  undefined *puStack_b8;
  ulonglong uStack_b0;
  undefined8 uStack_a8;
  longlong lStack_98;
  undefined8 uStack_90;
  undefined8 uStack_88;
  undefined2 uStack_80;
  longlong lStack_78;
  undefined8 uStack_70;
  undefined8 uStack_68;
  longlong lStack_60;
  undefined8 uStack_58;
  undefined8 uStack_50;
  char *pcStack_48;
  longlong lStack_40;
  undefined8 uStack_38;
  
  puStack_b8 = (undefined *)0x0;
  uStack_b0 = 0;
  uStack_a8 = 0;
  FUN_1003c1f30(&puStack_b8);
  puVar7 = puStack_b8;
                    /* 0x374680  1863  vcred_init */
  puVar11 = &UNK_10198c24b;
  if (uStack_b0 != 0) {
    puVar11 = puStack_b8;
  }
  iVar9 = func_0x0001015f0e32(puVar11,&UNK_1019c214c);
  if (iVar9 == 0) {
    if (puVar7 != (undefined *)0x0) {
      uStack_b0 = 0;
      func_0x0001003afc60(puVar7);
      puStack_b8 = (undefined *)0x0;
      uStack_a8 = 0;
    }
  }
  else {
    set_registry_name(&UNK_1019c214c);
  }
  pcStack_d0 = (char *)0x0;
  uStack_c8 = 0;
  uStack_c0 = 0;
  lStack_98 = 0;
  uStack_90 = 0;
  uStack_88 = 0;
  uStack_80 = 0;
  lStack_78 = 0;
  uStack_70 = 0;
  uStack_68 = 0;
  lStack_60 = 0;
  uStack_58 = 0;
  uStack_50 = 0;
  pcStack_e8 = (char *)0x0;
  uStack_e0 = 0;
  uStack_d8 = 0;
  cVar8 = reg_str_get(&pcStack_e8,&UNK_10199e280,&UNK_1019c2158);
  if ((cVar8 == '\0') || (cVar8 = FUN_100373e90(&lStack_98,&pcStack_e8,0), cVar8 == '\0')) {
    bVar5 = false;
  }
  else {
    bVar5 = true;
  }
  if (pcStack_e8 != (char *)0x0) {
    uStack_e0 = 0;
    func_0x0001003afc60();
  }
  if (bVar5) {
    lVar10 = *(longlong *)(param_1 + 0x28);
    uVar1 = *(undefined8 *)(param_1 + 0x30);
    uVar2 = *(undefined8 *)(param_1 + 0x38);
    *(longlong *)(param_1 + 0x28) = lStack_78;
    *(undefined8 *)(param_1 + 0x30) = uStack_70;
    *(undefined8 *)(param_1 + 0x38) = uStack_68;
    lVar13 = *(longlong *)(param_1 + 8);
    uVar3 = *(undefined8 *)(param_1 + 0x10);
    uVar4 = *(undefined8 *)(param_1 + 0x18);
    *(longlong *)(param_1 + 8) = lStack_98;
    *(undefined8 *)(param_1 + 0x10) = uStack_90;
    *(undefined8 *)(param_1 + 0x18) = uStack_88;
    *(undefined2 *)(param_1 + 0x20) = uStack_80;
    pcStack_e8 = (char *)0x0;
    uStack_e0 = 0;
    uStack_d8 = 0;
    lStack_98 = lVar13;
    uStack_90 = uVar3;
    uStack_88 = uVar4;
    lStack_78 = lVar10;
    uStack_70 = uVar1;
    uStack_68 = uVar2;
    FUN_100373610(param_1,&pcStack_e8);
    pcVar16 = pcStack_e8;
    pcVar14 = "";
    if (uStack_e0 != 0) {
      pcVar14 = pcStack_e8;
    }
    reg_str_get(param_1 + 0xb0,&UNK_1019c23a0,pcVar14);
    if (pcVar16 != (char *)0x0) {
      func_0x0001003afc60(pcVar16);
    }
    pcStack_48 = (char *)0x0;
    lStack_40 = 0;
    uStack_38 = 0;
    FUN_100373610(param_1,&pcStack_48);
    lVar15 = lStack_40;
    pcVar16 = pcStack_48;
    pcStack_e8 = (char *)0x0;
    uStack_e0 = 0;
    uStack_d8 = 0;
    pcVar14 = "";
    if (lStack_40 != 0) {
      pcVar14 = pcStack_48;
    }
    iVar9 = reg_int_op(&UNK_1019c23b0,0,0,pcVar14);
    uVar12 = *(uint *)(param_1 + 0xa8) | 0x400;
    if (iVar9 == 0) {
      uVar12 = *(uint *)(param_1 + 0xa8) & 0xfffffbff;
    }
    *(uint *)(param_1 + 0xa8) = uVar12;
    pcVar14 = "";
    if (lVar15 != 0) {
      pcVar14 = pcVar16;
    }
    cVar8 = reg_str_get(&pcStack_e8,&UNK_1019c23bc,pcVar14);
    if (cVar8 != '\0') {
      FUN_100373e90(param_1 + 0x58,&pcStack_e8,0);
    }
    if (pcStack_e8 != (char *)0x0) {
      uStack_e0 = 0;
      func_0x0001003afc60();
      pcStack_e8 = (char *)0x0;
      uStack_d8 = 0;
    }
    if (pcVar16 != (char *)0x0) {
      func_0x0001003afc60(pcVar16);
    }
    goto code_r0x000100372a57;
  }
  cVar8 = qgetenv(&UNK_1019c2178,&pcStack_d0);
  if (cVar8 != '\0') {
    pcStack_e8 = (char *)0x0;
    uStack_e0 = 0;
    uStack_d8 = 0;
    pcVar16 = "";
    if (uStack_c8 != 0) {
      pcVar16 = pcStack_d0;
    }
    lVar10 = func_0x0001015f0da8(pcVar16,&UNK_1019c2188);
    pcVar14 = pcVar16;
    if (lVar10 == 0) {
code_r0x0001003729fc:
      if (pcStack_e8 != (char *)0x0) {
        uStack_e0 = 0;
        func_0x0001003afc60();
      }
      FUN_10002c530(&pcStack_d0,&UNK_1019c2190,&UNK_10198f3cf);
    }
    else {
      do {
        lVar13 = lVar10 - (longlong)pcVar14;
        if (lVar13 != 0) {
          lVar15 = uStack_e0 - 1;
          if (uStack_e0 == 0) {
            lVar15 = 0;
          }
          uVar17 = lVar15 + 1 + lVar13;
          if (uStack_d8 < uVar17) {
            pcStack_e8 = (char *)qvector_reserve(&pcStack_e8,pcStack_e8,uVar17,1);
          }
          pcStack_e8[lVar13 + lVar15] = '\0';
          uStack_e0 = uVar17;
          func_0x0001015f0dc6(pcStack_e8 + lVar15,pcVar14,lVar13);
        }
        lVar13 = uStack_e0 - 1;
        if (uStack_e0 == 0) {
          lVar13 = 0;
        }
        uVar17 = lVar13 + 1;
        if (uStack_d8 < uVar17) {
          pcStack_e8 = (char *)qvector_reserve(&pcStack_e8,pcStack_e8,uVar17,1);
        }
        pcStack_e8[lVar13] = '\0';
        pcVar14 = (char *)(lVar10 + 7);
        uStack_e0 = uVar17;
        lVar10 = func_0x0001015f0da8(pcVar14,&UNK_1019c2188);
      } while (lVar10 != 0);
      if (pcVar14 == pcVar16) goto code_r0x0001003729fc;
      if (*pcVar14 != '\0') {
        lVar13 = func_0x0001015f0e20(pcVar14);
        lVar10 = uStack_e0 - 1;
        if (uStack_e0 == 0) {
          lVar10 = 0;
        }
        uVar17 = lVar10 + lVar13 + 1;
        if (uStack_d8 < uVar17) {
          pcStack_e8 = (char *)qvector_reserve(&pcStack_e8,pcStack_e8,uVar17,1);
        }
        pcStack_e8[lVar10 + lVar13] = '\0';
        uStack_e0 = uVar17;
        func_0x0001015f0dc6(pcStack_e8 + lVar10,pcVar14,lVar13);
      }
      uVar6 = uStack_c0;
      uVar17 = uStack_c8;
      pcVar16 = pcStack_d0;
      pcStack_d0 = pcStack_e8;
      uStack_c8 = uStack_e0;
      uStack_c0 = uStack_d8;
      pcStack_e8 = pcVar16;
      uStack_e0 = uVar17;
      uStack_d8 = uVar6;
      if (pcVar16 != (char *)0x0) {
        uStack_e0 = 0;
        func_0x0001003afc60();
      }
    }
    cVar8 = FUN_100373e90(param_1 + 0x58,&pcStack_d0,0);
    if (cVar8 != '\0') {
      *(uint *)(param_1 + 0xa8) = *(uint *)(param_1 + 0xa8) | 0x400;
    }
  }
  lVar10 = lStack_78;
  lVar13 = lStack_98;
code_r0x000100372a57:
  if (lStack_60 != 0) {
    func_0x0001003afc60();
  }
  if (lVar10 != 0) {
    func_0x0001003afc60(lVar10);
  }
  if (lVar13 != 0) {
    func_0x0001003afc60(lVar13);
  }
  iVar9 = reg_int_op(&UNK_1019c23f8,0,0,0);
  uVar12 = *(uint *)(param_1 + 0xa8) | 0x200;
  if (iVar9 == 0) {
    uVar12 = *(uint *)(param_1 + 0xa8) & 0xfffffdff;
  }
  *(uint *)(param_1 + 0xa8) = uVar12;
  qgetenv(&UNK_1019c21a0,param_1 + 8);
  qgetenv(&UNK_1019c21b0,param_1 + 0x28);
  qgetenv(&UNK_1019c21c0,param_1 + 0x40);
  qgetenv(&UNK_1019c21d0,param_1 + 0xb0);
  cVar8 = qgetenv(&UNK_1019c21e0,&pcStack_d0);
  if (cVar8 != '\0') {
    *(uint *)(param_1 + 0xa8) = *(uint *)(param_1 + 0xa8) | 0x400;
    FUN_100373e90(param_1 + 0x58,&pcStack_d0,0);
  }
  if (pcStack_d0 != (char *)0x0) {
    uStack_c8 = 0;
    func_0x0001003afc60();
    pcStack_d0 = (char *)0x0;
    uStack_c0 = 0;
  }
  if (1 < uStack_b0) {
    set_registry_name(puStack_b8);
  }
  if (puStack_b8 != (undefined *)0x0) {
    uStack_b0 = 0;
    func_0x0001003afc60();
  }
  return;
}

