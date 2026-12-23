// requested: asctoreal
// resolved: asctoreal @ 1003c7cc0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void asctoreal(longlong *param_1,undefined8 *param_2)

{
  char *pcVar1;
  undefined1 auVar2 [12];
  undefined1 auVar3 [16];
  undefined2 uVar4;
  char cVar5;
  ushort uVar6;
  int iVar7;
  int iVar8;
  int iVar9;
  uint uVar10;
  char *pcVar11;
  char *pcVar12;
  uint uVar13;
  undefined *puVar14;
  uint uVar15;
  uint uVar16;
  uint uVar17;
  uint uVar18;
  ulonglong uVar19;
  uint uVar20;
  uint uVar21;
  uint uVar22;
  uint uVar23;
  undefined4 uVar24;
  uint extraout_XMM0_Db;
  undefined4 uVar25;
  uint extraout_XMM0_Dc;
  undefined4 uVar26;
  uint extraout_XMM0_Dd;
  undefined1 auStack_178 [32];
  undefined4 uStack_158;
  int iStack_148;
  uint uStack_144;
  uint uStack_140;
  uint uStack_13c;
  uint uStack_138;
  uint uStack_134;
  uint uStack_130;
  uint uStack_12c;
  int iStack_128;
  uint uStack_124;
  undefined4 uStack_120;
  undefined8 uStack_118;
  undefined4 uStack_110;
  undefined4 uStack_10c;
  int iStack_108;
  int iStack_104;
  uint uStack_100;
  uint uStack_fc;
  int iStack_f8;
  longlong *plStack_f0;
  undefined8 *puStack_e0;
  short sStack_d8;
  ushort uStack_d6;
  short sStack_d4;
  ushort uStack_d2;
  ushort uStack_d0;
  ushort uStack_ce;
  ushort uStack_cc;
  ushort uStack_ca;
  undefined4 uStack_c8;
  ushort uStack_c4;
  undefined1 auStack_c0 [16];
  undefined4 uStack_b0;
  ushort uStack_ac;
  char acStack_a8 [96];
  ulonglong uStack_48;
  
                    /* 0x3c7cc0  63  asctoreal */
  uStack_48 = _DAT_101fb7140 ^ (ulonglong)auStack_178;
  iVar9 = 0;
  uStack_fc = uStack_fc & 0xffff0000;
  *param_2 = 0;
  param_2[1] = 0;
  pcVar11 = (char *)*param_1;
  iVar8 = 0;
  uStack_124 = uStack_124 & 0xffffff00;
  uVar20 = 0;
  iStack_108 = 0;
  iStack_128 = 0;
  iStack_148 = 0;
  iStack_104 = 0;
  uStack_120 = 3;
  plStack_f0 = param_1;
  puStack_e0 = param_2;
  while ((-1 < *pcVar11 && (iVar7 = isspace(*pcVar11), iVar7 != 0))) {
    pcVar11 = pcVar11 + 1;
  }
  if (*pcVar11 == '\0') goto DAT_1003c862b;
  *plStack_f0 = (longlong)pcVar11;
  qstrncpy(acStack_a8,pcVar11,0x50);
  uVar21 = (uint)acStack_a8[0];
  pcVar11 = acStack_a8;
  uStack_b0 = 0;
  uStack_144 = 0;
  uVar23 = 0;
  uVar24 = 0;
  uVar25 = 0;
  uVar26 = 0;
  uStack_ac = 0;
  auStack_c0 = ZEXT816(0);
  uStack_118 = pcVar11;
  if (uVar21 == 0) {
    uVar16 = 0;
    uVar19 = 0;
    uVar21 = 0;
    uStack_12c = 0;
    uVar13 = 0;
    uVar15 = 0;
    uVar10 = 0;
    goto code_r0x0001003c828d;
  }
  uStack_134 = 0;
  uStack_138 = 0;
  uStack_12c = 0;
  uStack_140 = 0;
  uStack_13c = 0;
  uStack_130 = 0;
  uStack_100 = 0;
  do {
    uVar10 = uStack_100;
    pcVar11 = uStack_118;
    uVar23 = 0;
    if (((char)uVar21 < '\0') || (iVar7 = isdigit(uVar21 & 0xff), iVar7 == 0)) {
      if (uVar21 == 0x2e) {
        if (iVar8 != 0) goto code_r0x0001003c8607;
        iVar8 = 1;
        iStack_108 = 1;
        pcVar12 = pcVar11;
        while ((-1 < *pcVar12 && (iVar7 = isdigit(*pcVar12), iVar7 != 0))) {
          pcVar12 = pcVar12 + 1;
        }
        iVar7 = tolower(*pcVar12);
        if (iVar7 == 0x65) {
          if ((iVar9 == 0) && (pcVar12 == pcVar11)) goto code_r0x0001003c8607;
        }
        else {
          *pcVar12 = '\0';
        }
        if ((acStack_a8 < pcVar12) && (pcVar12 = pcVar12 + -1, *pcVar12 == '0')) {
          iStack_104 = 1;
          do {
            *pcVar12 = 'z';
            if (pcVar12 <= acStack_a8) break;
            pcVar12 = pcVar12 + -1;
          } while (*pcVar12 == '0');
        }
        if (iVar9 == 0) {
          iVar9 = 1;
        }
      }
      else if (uVar21 == 0x7a) {
        if (iStack_104 == 0) goto code_r0x0001003c8607;
      }
      else {
        if ((uVar21 - 0x2b & 0xfffffffd) != 0) {
          iVar8 = tolower(uVar21 & 0xff);
          if (iVar9 == 0) goto code_r0x0001003c8607;
          if (iVar8 == 0x65) {
            pcVar12 = pcVar11 + 1;
            pcVar1 = pcVar11 + 1;
            iVar9 = 1;
            if (*pcVar12 == '-') {
              iVar9 = -1;
              pcVar11 = pcVar11 + 2;
            }
            else {
              pcVar11 = pcVar11 + 2;
              if (*pcVar12 != '+') {
                pcVar11 = pcVar1;
              }
            }
            if ((*pcVar11 < '\0') || (iVar8 = isdigit(*pcVar11), iVar8 == 0))
            goto code_r0x0001003c8607;
            goto code_r0x0001003c81c0;
          }
          if (iVar9 < 0) {
            if (iStack_148 == 0) goto code_r0x0001003c8607;
            uVar19 = (ulonglong)uStack_13c;
            uVar23 = auStack_c0._0_4_;
            uVar24 = auStack_c0._4_4_;
            uVar25 = auStack_c0._8_4_;
            uVar26 = auStack_c0._12_4_;
            uVar21 = uStack_138;
            uVar13 = uStack_134;
            uVar15 = uStack_130;
            uVar16 = uStack_140;
            goto code_r0x0001003c828d;
          }
          break;
        }
        if (iVar9 != 0) break;
        iVar9 = -1;
        if (uVar21 == 0x2d) {
          uStack_fc = 0xffff;
        }
      }
    }
    else {
      if (iVar9 == 0) {
        iVar9 = 1;
      }
      uVar21 = uVar21 - 0x30;
      iStack_f8 = iVar9;
      if (((uVar21 != 0) || (iStack_148 != 0)) || (iVar8 != 0)) {
        if ((short)uVar10 == 0) {
          if (iVar8 != 0) {
            iStack_128 = iStack_128 + 1;
          }
          func_0x0001003c7a70(auStack_c0);
          uVar6 = (ushort)uStack_b0;
          uStack_c8 = uStack_b0;
          sStack_d8 = auStack_c0._0_2_;
          uStack_d6 = auStack_c0._2_2_;
          sStack_d4 = auStack_c0._4_2_;
          uStack_d2 = auStack_c0._6_2_;
          uStack_d0 = auStack_c0._8_2_;
          uStack_ce = auStack_c0._10_2_;
          uStack_cc = auStack_c0._12_2_;
          uStack_ca = auStack_c0._14_2_;
          uStack_c4 = 0;
          func_0x0001003c7a70(&sStack_d8);
          func_0x0001003c7a70(&sStack_d8);
          auVar3 = auStack_c0;
          uVar23 = (uint)uStack_ac + (uint)uStack_c4;
          uVar18 = (uVar23 >> 0x10) + (uStack_b0 >> 0x10) + (uStack_c8 >> 0x10);
          uVar17 = (uint)uVar6 + (uVar18 >> 0x10 & 1) + (uStack_c8 & 0xffff);
          uVar16 = (uVar17 >> 0x10 & 1) + (uint)uStack_ca + (extraout_XMM0_Dd >> 0x10);
          uVar10 = (uVar16 >> 0x10 & 1) + (uint)uStack_cc + (extraout_XMM0_Dd & 0xffff);
          uVar15 = (uVar10 >> 0x10 & 1) + (uint)uStack_ce + (extraout_XMM0_Dc >> 0x10);
          uVar13 = (uVar15 >> 0x10 & 1) + (uint)uStack_d0 + (extraout_XMM0_Dc & 0xffff);
          uVar22 = (uVar13 >> 0x10 & 1) + (uint)uStack_d2 + (extraout_XMM0_Db >> 0x10);
          uStack_144 = uVar23 & 0xffff;
          uStack_c8 = uVar21 * 0x10000;
          uStack_ac = (ushort)uVar23;
          uVar23 = (uVar21 & 0xffff) + (uVar18 & 0xffff);
          uStack_140 = (uVar17 & 0xffff) + (uVar23 >> 0x10);
          uStack_b0 = CONCAT22((short)uVar23,(short)uStack_140);
          uStack_13c = (uVar16 & 0xffff) + (uStack_140 >> 0x10);
          uStack_138 = (uVar10 & 0xffff) + (uStack_13c >> 0x10);
          auStack_c0._12_2_ = (short)uStack_138;
          auStack_c0._14_2_ = (short)uStack_13c;
          uStack_134 = (uVar15 & 0xffff) + (uStack_138 >> 0x10);
          auStack_c0._0_10_ = auVar3._0_10_;
          auStack_c0._10_2_ = (short)uStack_134;
          uStack_130 = (uVar13 & 0xffff) + (uStack_134 >> 0x10);
          auStack_c0._0_8_ = auVar3._0_8_;
          auStack_c0._8_2_ = (short)uStack_130;
          uStack_12c = (uVar22 & 0xffff) + (uStack_130 >> 0x10);
          auStack_c0._6_2_ = (short)uStack_12c;
          auStack_c0._4_2_ =
               (short)(uStack_12c >> 0x10) +
               ((ushort)(uVar22 >> 0x10) & 1) + sStack_d4 + (short)extraout_XMM0_Db;
          iStack_148 = iStack_148 + 1;
          uStack_100 = (uint)(ushort)auStack_c0._4_2_;
          auStack_c0._0_4_ = auVar3._0_4_;
          pcVar11 = uStack_118;
          iVar9 = iStack_f8;
          iVar8 = iStack_108;
        }
        else {
          uStack_124 = uStack_124 & 0xff;
          if (uVar21 != 0) {
            uStack_124 = 1;
          }
          iStack_148 = iStack_148 + 1;
        }
      }
    }
    uVar21 = (uint)pcVar11[1];
    pcVar11 = pcVar11 + 1;
    uVar10 = uStack_100;
    uStack_118 = pcVar11;
  } while (uVar21 != 0);
code_r0x0001003c812e:
  uVar19 = (ulonglong)uStack_13c;
  uVar23 = auStack_c0._0_4_;
  uVar24 = auStack_c0._4_4_;
  uVar25 = auStack_c0._8_4_;
  uVar26 = auStack_c0._12_4_;
  uVar21 = uStack_138;
  uVar13 = uStack_134;
  uVar15 = uStack_130;
  uVar16 = uStack_140;
code_r0x0001003c828d:
  uVar20 = uVar20 - iStack_128;
  uVar17 = uStack_144;
  if (0 < (int)uVar20) {
    while( true ) {
      uVar18 = (uint)uVar19;
      if ((short)uVar24 != 0) break;
      sStack_d8 = (short)uVar23;
      uStack_d6 = (ushort)(uVar23 >> 0x10);
      uStack_d2 = (ushort)((uint)uVar24 >> 0x10);
      uStack_d0 = (ushort)uVar25;
      uStack_ce = (ushort)((uint)uVar25 >> 0x10);
      uStack_cc = (ushort)uVar26;
      uStack_ca = (ushort)((uint)uVar26 >> 0x10);
      uStack_c4 = 0;
      sStack_d4 = (short)uVar24;
      uStack_c8 = uStack_b0;
      func_0x0001003c7a70(&sStack_d8);
      func_0x0001003c7a70(&sStack_d8);
      uVar23 = (uVar17 & 0xffff) + (uint)uStack_c4;
      uStack_c4 = (ushort)uVar23;
      uVar23 = (uStack_b0 >> 0x10) + (uVar23 >> 0x10) + (uStack_c8 >> 0x10);
      uVar16 = (uStack_c8 & 0xffff) + (uVar23 >> 0x10 & 1) + (uVar16 & 0xffff);
      uStack_c8 = CONCAT22((short)uVar23,(short)uVar16);
      uVar23 = (uint)uStack_ca + (uVar16 >> 0x10 & 1) + (uVar18 & 0xffff);
      uStack_ca = (ushort)uVar23;
      uVar23 = (uint)uStack_cc + (uVar23 >> 0x10 & 1) + (uVar21 & 0xffff);
      uStack_cc = (ushort)uVar23;
      uVar23 = (uint)uStack_ce + (uVar23 >> 0x10 & 1) + (uVar13 & 0xffff);
      uStack_ce = (ushort)uVar23;
      uVar23 = (uint)uStack_d0 + (uVar23 >> 0x10 & 1) + (uVar15 & 0xffff);
      uStack_d0 = (ushort)uVar23;
      iVar9 = (uStack_12c & 0xffff) + (uVar23 >> 0x10 & 1) + (uint)uStack_d2;
      uStack_d2 = (ushort)iVar9;
      sStack_d4 = sStack_d4 + ((ushort)((uint)iVar9 >> 0x10) & 1) + (short)uVar10;
      func_0x0001003c7a70(&sStack_d8);
      if (sStack_d4 != 0) break;
      uVar23 = CONCAT22(uStack_d6,sStack_d8);
      auVar2._8_2_ = uStack_d0;
      auVar2._0_8_ = CONCAT26(uStack_d2,(uint6)uVar23);
      auVar2._10_2_ = uStack_ce;
      auStack_c0._12_2_ = uStack_cc;
      auStack_c0._0_12_ = auVar2;
      auStack_c0._14_2_ = uStack_ca;
      uVar24 = (undefined4)(CONCAT26(uStack_d2,(uint6)uVar23) >> 0x20);
      uVar25 = auVar2._8_4_;
      uVar26 = auStack_c0._12_4_;
      uVar20 = uVar20 - 1;
      uStack_b0 = uStack_c8;
      uStack_ac = 0;
      if ((int)uVar20 < 1) break;
      uVar16 = uStack_c8 & 0xffff;
      uVar19 = auStack_c0._8_8_ >> 0x30;
      uVar21 = (uint)uStack_cc;
      uStack_12c = (uint)uStack_d2;
      uVar13 = (uint)uStack_ce;
      uVar15 = (uint)uStack_d0;
      uVar10 = 0;
      uVar17 = 0;
    }
  }
  iVar9 = FUN_1003c7650(auStack_c0);
  if (iVar9 < 0x71) {
    uStack_120 = 2;
    uStack_158 = 0x70;
    cVar5 = emdnorm(auStack_c0,(undefined1)uStack_124,0,0x406e - iVar9);
    if (cVar5 != '\0') {
      uVar4 = auStack_c0._2_2_;
      uVar23 = (uint)(ushort)auStack_c0._2_2_;
      if (uVar20 == 0) {
        iVar9 = 0;
      }
      else {
        iVar9 = 1;
        if ((int)uVar20 < 0) {
          uVar20 = -uVar20;
          iVar9 = -1;
          if (0x1000 < (int)uVar20) {
            sStack_d8 = 0;
            uStack_d6 = 0x7525;
            sStack_d4 = 0;
            uStack_d2 = 0xc460;
            uStack_d0 = 0x5202;
            uStack_ce = 0x8a20;
            uStack_cc = 0x979a;
            uStack_ca = 0xc94c;
            uStack_c8 = 0x804b153f;
            uStack_c4 = 0;
            FUN_1003c70f0(&sStack_d8,auStack_c0);
            uVar23 = (ushort)uVar4 - 0x3526;
            uVar20 = uVar20 - 0x1000;
          }
        }
        puVar14 = &UNK_1019c88a0;
        uVar21 = 1;
        uStack_118 = (char *)CONCAT44(_UNK_1019c87a4,_UNK_1019c87a0);
        uStack_110 = _UNK_1019c87a8;
        uStack_10c = _UNK_1019c87ac;
        do {
          if ((uVar20 & uVar21) != 0) {
            emul(&uStack_118,puVar14,&uStack_118);
          }
          puVar14 = puVar14 + -0x10;
          uVar21 = uVar21 * 2;
        } while ((int)uVar21 < 0x1001);
        sStack_d4 = 0;
        sStack_d8 = (short)uStack_10c._2_2_ >> 0xf;
        uStack_d6 = uStack_10c._2_2_ & 0x7fff;
        uStack_c4 = 0;
        uStack_d2 = (ushort)uStack_10c;
        uStack_d0 = uStack_110._2_2_;
        uStack_ce = (ushort)uStack_110;
        uStack_cc = uStack_118._6_2_;
        uStack_ca = uStack_118._4_2_;
        uStack_c8 = CONCAT22((undefined2)uStack_118,uStack_118._2_2_);
        uVar20 = (uint)uStack_d6;
        if (iVar9 < 0) {
          iVar9 = FUN_1003c70f0();
          uVar23 = uVar23 + (0x3fff - uVar20);
        }
        else {
          iVar9 = FUN_1003c7460(&sStack_d8,auStack_c0);
          uVar23 = (uVar23 - 0x3ffe) + uVar20;
        }
      }
      uStack_158 = 0x70;
      cVar5 = emdnorm(auStack_c0,iVar9 != 0,0,uVar23);
      if (cVar5 != '\0') goto code_r0x0001003c859a;
    }
  }
  else {
    auStack_c0 = ZEXT816(0);
    uStack_b0 = 0;
code_r0x0001003c859a:
    uStack_120 = 1;
    uVar6 = auStack_c0._2_2_;
    if ((short)uStack_fc != 0) {
      uVar6 = auStack_c0._2_2_ | 0x8000;
    }
    *(ushort *)((longlong)puStack_e0 + 0xe) = uVar6;
    *(undefined2 *)((longlong)puStack_e0 + 6) = auStack_c0._12_2_;
    *(undefined2 *)((longlong)puStack_e0 + 4) = auStack_c0._14_2_;
    *(undefined2 *)((longlong)puStack_e0 + 0xc) = auStack_c0._6_2_;
    *(undefined2 *)((longlong)puStack_e0 + 2) = (undefined2)uStack_b0;
    *(undefined2 *)((longlong)puStack_e0 + 10) = auStack_c0._8_2_;
    *(undefined2 *)puStack_e0 = uStack_b0._2_2_;
    *(undefined2 *)(puStack_e0 + 1) = auStack_c0._10_2_;
  }
  goto code_r0x0001003c8607;
  while ((-1 < *pcVar11 && (iVar8 = isdigit(*pcVar11), uVar23 = uVar20, iVar8 != 0))) {
code_r0x0001003c81c0:
    cVar5 = *pcVar11;
    pcVar11 = pcVar11 + 1;
    uVar20 = (int)cVar5 + (uVar23 * 5 + -0x18) * 2;
    if ((uVar20 >> 0xf & 1) != 0) goto code_r0x0001003c8607;
  }
  if (-1 < iVar9) goto code_r0x0001003c812e;
  if (uVar20 != 0) {
    uVar20 = -uVar20;
    uVar19 = (ulonglong)uStack_13c;
    uVar23 = auStack_c0._0_4_;
    uVar24 = auStack_c0._4_4_;
    uVar25 = auStack_c0._8_4_;
    uVar26 = auStack_c0._12_4_;
    uVar21 = uStack_138;
    uVar13 = uStack_134;
    uVar15 = uStack_130;
    uVar16 = uStack_140;
    goto code_r0x0001003c828d;
  }
code_r0x0001003c8607:
  *plStack_f0 = *plStack_f0 + (longlong)((int)pcVar11 - (int)acStack_a8);
DAT_1003c862b:
  FUN_1015efaf0(uStack_48 ^ (ulonglong)auStack_178);
  return;
}

