// requested: realtoasc
// resolved: realtoasc @ 1003c98c0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void realtoasc(longlong param_1,ulonglong param_2,undefined8 *param_3,ulonglong param_4)

{
  ushort *puVar1;
  code *pcVar2;
  undefined1 auVar3 [16];
  undefined1 auVar4 [12];
  unkbyte10 Var5;
  undefined4 uVar6;
  undefined1 auVar7 [16];
  undefined2 uVar8;
  char *pcVar9;
  byte bVar10;
  short sVar11;
  ushort uVar12;
  uint uVar13;
  uint uVar14;
  ushort *puVar15;
  int iVar16;
  int iVar17;
  uint uVar18;
  char *pcVar19;
  ushort uVar20;
  longlong lVar21;
  ushort uVar22;
  ulonglong uVar23;
  longlong lVar24;
  char cVar25;
  undefined2 uVar26;
  uint uVar27;
  undefined2 *puVar28;
  byte *pbVar29;
  longlong lVar30;
  ulonglong uVar31;
  ushort uVar32;
  ushort uVar33;
  ushort uVar34;
  uint uVar35;
  undefined *puVar36;
  bool bVar37;
  undefined8 extraout_XMM0_Qb;
  undefined1 auVar38 [16];
  undefined8 extraout_XMM0_Qb_00;
  ushort extraout_XMM0_Wh;
  ushort extraout_XMM0_Wh_00;
  undefined1 auStack_1a8 [32];
  undefined4 *puStack_188;
  undefined4 *puStack_180;
  ushort uStack_178;
  undefined8 uStack_168;
  undefined8 uStack_160;
  ushort uStack_158;
  uint uStack_154;
  undefined1 auStack_150 [16];
  undefined4 uStack_140;
  short sStack_138;
  undefined2 uStack_128;
  undefined2 uStack_126;
  undefined2 uStack_124;
  undefined2 uStack_122;
  undefined2 uStack_120;
  undefined2 uStack_11e;
  short sStack_11c;
  ushort uStack_11a;
  uint uStack_118;
  uint uStack_114;
  ulonglong uStack_110;
  char *pcStack_108;
  longlong lStack_100;
  undefined1 auStack_f8 [16];
  uint uStack_e8;
  ushort uStack_e4;
  undefined1 auStack_d8 [16];
  uint uStack_c8;
  ushort uStack_c4;
  undefined1 auStack_b8 [16];
  undefined4 uStack_a8;
  undefined2 uStack_a4;
  undefined4 uStack_98;
  ulonglong uStack_68;
  
                    /* 0x3c98c0  1501  realtoasc */
  uStack_68 = _DAT_101fb7140 ^ (ulonglong)auStack_1a8;
  uStack_110 = param_2;
  lStack_100 = param_1;
  if ((longlong)param_2 < 0) {
    if (under_debugger == '\0') {
      interr(0x4c9);
      pcVar2 = (code *)swi(3);
      (*pcVar2)();
      return;
    }
    pcVar2 = (code *)swi(3);
    (*pcVar2)();
    return;
  }
  uVar12 = *(ushort *)((longlong)param_3 + 0xe);
  if (((uVar12 & 0x7fff) != 0) && ((uVar12 & 0x7fff) == 0x7fff)) {
    puVar15 = (ushort *)((longlong)param_3 + 0xc);
    if ((*puVar15 & 0x7fff) == 0) {
      iVar16 = 1;
      do {
        puVar1 = puVar15 + -1;
        puVar15 = puVar15 + -1;
        if (*puVar1 != 0) goto code_r0x0001003c99a0;
        iVar16 = iVar16 + 1;
      } while (iVar16 < 7);
      uVar13 = (uint)((uVar12 & 0x8000) != 0);
      if (uVar13 == 0xfffffffd) goto DAT_1003ca74c;
      if (uVar13 != 0xffffffff) {
        if (uVar13 == 0) {
          qstrncpy(param_1,&UNK_1019c89a4,param_2);
          goto DAT_1003ca74c;
        }
        if (uVar13 == 1) {
          qstrncpy(param_1,&UNK_1019c89ac,param_2);
          goto DAT_1003ca74c;
        }
        goto code_r0x0001003c99bc;
      }
    }
code_r0x0001003c99a0:
    qstrncpy(param_1,&UNK_1019c18c8,param_2);
    goto DAT_1003ca74c;
  }
code_r0x0001003c99bc:
  uStack_114 = (uint)(param_4 >> 8) & 0xff;
  uVar31 = param_4 >> 0x10 & 0xff;
  uStack_154 = (uint)uVar31;
  if (((char)(param_4 >> 0x10) != '\0') &&
     ((uStack_114 < uStack_154 + 3 || (param_2 <= uStack_114 + 3)))) {
    uStack_114 = 0;
    uVar31 = 0;
    uStack_154 = 0;
  }
  uStack_168 = *param_3;
  uStack_118 = (uint)param_4 & 0xff;
  uVar13 = 0;
  if (0x21 < uStack_118) {
    uStack_118 = 0x21;
  }
  uStack_128 = (undefined2)_UNK_1019c87a0;
  uStack_126 = (undefined2)((uint)_UNK_1019c87a0 >> 0x10);
  uStack_124 = (undefined2)_UNK_1019c87a4;
  uStack_122 = (undefined2)((uint)_UNK_1019c87a4 >> 0x10);
  uStack_120 = (undefined2)_UNK_1019c87a8;
  uStack_11e = (undefined2)((uint)_UNK_1019c87a8 >> 0x10);
  sStack_11c = (short)_UNK_1019c87ac;
  uStack_11a = (ushort)((uint)_UNK_1019c87ac >> 0x10);
  uVar23 = param_3[1];
  if ((uVar23 & 0x8000000000000000) == 0) {
    uStack_160._6_2_ = (ushort)((uint)*(undefined4 *)((longlong)param_3 + 0xc) >> 0x10);
    uVar12 = uStack_160._6_2_;
    uStack_160 = param_3[1];
  }
  else {
    uVar12 = (ushort)(uVar23 >> 0x30);
    uStack_160._0_6_ = (undefined6)param_3[1];
    uStack_160 = CONCAT26(uVar12,(undefined6)uStack_160) & 0x7fffffffffffffff;
    uVar12 = uVar12 & 0x7fff;
  }
  pcStack_108 = "-";
  if ((uVar23 & 0x8000000000000000) == 0) {
    pcStack_108 = "";
  }
  if (uVar12 == 0) {
    if ((int)uVar31 == 0) {
      qsnprintf(param_1,param_2,&UNK_1019c89b4,pcStack_108);
      goto DAT_1003ca74c;
    }
    uStack_98 = 0x302e30;
  }
  else {
    iVar16 = ecmp(&UNK_1019c87a0,&uStack_168);
    if (iVar16 == 0) {
code_r0x0001003c9c9e:
      uVar12 = uStack_160._6_2_;
    }
    else {
      if (iVar16 < 0) {
        puVar36 = &UNK_1019c8860;
        auStack_d8._8_8_ = uStack_160;
        auStack_d8._0_8_ = uStack_168;
        auStack_d8._14_2_ = 0x406e;
        uVar14 = 0x10;
        do {
          ediv(auStack_d8,puVar36,&uStack_128);
          sVar11 = sStack_11c;
          lVar21 = CONCAT26(uStack_122,CONCAT24(uStack_124,CONCAT22(uStack_126,uStack_128)));
          auVar4._8_2_ = uStack_120;
          auVar4._0_8_ = lVar21;
          auVar4._10_2_ = uStack_11e;
          auVar3._12_2_ = sStack_11c;
          auVar3._0_12_ = auVar4;
          auVar3._14_2_ = uStack_11a;
          auStack_f8 = auVar3;
          if ((uStack_11a & 0x7fff) < 0x3fff) {
            auStack_b8 = ZEXT816(0);
code_r0x0001003c9b96:
            if (auVar3._8_8_ < 0) {
              lVar24 = 0;
              do {
                if (*(short *)(auStack_f8 + lVar24) != *(short *)(auStack_b8 + lVar24)) {
                  eadd(auStack_b8,&UNK_1019c87a0,auStack_b8,1);
                  break;
                }
                lVar24 = lVar24 + 2;
              } while (lVar24 < 0xe);
            }
          }
          else {
            auStack_b8 = auVar3;
            uVar35 = 0x406e - (uStack_11a & 0x7fff);
            if (0 < (int)uVar35) {
              puVar15 = (ushort *)auStack_b8;
              if (0xf < (int)uVar35) {
                uVar31 = (ulonglong)(uVar35 >> 4);
                lVar24 = uVar31 * 2;
                uVar35 = uVar35 + (uVar35 >> 4) * -0x10;
                puVar28 = (undefined2 *)auStack_b8;
                for (; uVar31 != 0; uVar31 = uVar31 - 1) {
                  *puVar28 = 0;
                  puVar28 = puVar28 + 1;
                }
                puVar15 = (ushort *)(auStack_b8 + lVar24);
              }
              *puVar15 = *puVar15 & *(ushort *)(&UNK_1019c8980 + (longlong)(int)uVar35 * 2);
              goto code_r0x0001003c9b96;
            }
          }
          if (lVar21 == auStack_b8._0_8_) {
            if (auVar4._8_4_ == auStack_b8._8_4_) {
              if (sVar11 == auStack_b8._12_2_) {
                uVar13 = uVar13 + uVar14;
                auStack_d8 = auVar3;
              }
            }
          }
          auVar3 = auStack_d8;
          puVar36 = puVar36 + 0x10;
          uVar14 = uVar14 >> 1;
        } while (uVar14 != 0);
        puVar36 = &UNK_1019c87e0;
        uVar14 = 0x1000;
        uVar31 = (ulonglong)uStack_154;
        auStack_d8._14_2_ = auStack_d8._14_2_ + uStack_160._6_2_ + -0x406e;
        auVar38 = auStack_d8;
        auStack_d8._0_8_ = auVar3._0_8_;
        auStack_d8._8_8_ = auVar38._8_8_;
        uStack_168 = auStack_d8._0_8_;
        uStack_160 = auStack_d8._8_8_;
        uStack_128 = (undefined2)_UNK_1019c87a0;
        uStack_126 = (undefined2)((uint)_UNK_1019c87a0 >> 0x10);
        uStack_124 = (undefined2)_UNK_1019c87a4;
        uStack_122 = (undefined2)((uint)_UNK_1019c87a4 >> 0x10);
        uStack_120 = (undefined2)_UNK_1019c87a8;
        uStack_11e = (undefined2)((uint)_UNK_1019c87a8 >> 0x10);
        sStack_11c = (short)_UNK_1019c87ac;
        uStack_11a = (ushort)((uint)_UNK_1019c87ac >> 0x10);
        auStack_d8 = auVar38;
        do {
          iVar16 = ecmp(&UNK_1019c88a0,auStack_d8);
          if (0 < iVar16) break;
          iVar16 = ecmp(puVar36,auStack_d8);
          if (iVar16 < 1) {
            ediv(auStack_d8,puVar36,auStack_d8);
            emul(&uStack_128,puVar36,&uStack_128);
            uVar13 = uVar13 + uVar14;
          }
          puVar36 = puVar36 + 0x10;
          uVar14 = uVar14 >> 1;
        } while (uVar14 != 0);
        goto code_r0x0001003c9c9e;
      }
      if (uStack_160._6_2_ == 0) {
        uVar12 = 0;
        if ((uStack_160 & 0x800000000000) == 0) {
          do {
            emul(&uStack_168,&UNK_1019c88a0,&uStack_168);
            uVar13 = uVar13 - 1;
          } while ((uStack_160 & 0x800000000000) == 0);
          uVar12 = uStack_160._6_2_;
        }
      }
      else {
        auStack_150._6_2_ = uStack_160._4_2_;
        auStack_150._0_4_ = CONCAT22(uStack_160._6_2_,(short)uStack_160._6_2_ >> 0xf) & 0x7fffffff;
        uVar14 = (uint)(ushort)uStack_160;
        iVar16 = 0;
        auStack_150._4_2_ = 0;
        sStack_138 = 0;
        uStack_178 = (ushort)uStack_168;
        uStack_140 = CONCAT22((ushort)uStack_168,uStack_168._2_2_);
        auStack_150._8_2_ = uStack_160._2_2_;
        auStack_150._10_2_ = (ushort)uStack_160;
        auStack_150._12_2_ = uStack_168._6_2_;
        auStack_150._14_2_ = uStack_168._4_2_;
        uVar22 = uStack_160._2_2_;
        uVar33 = uStack_168._6_2_;
        uVar34 = uStack_168._4_2_;
        uVar32 = uStack_160._4_2_;
        uStack_154 = (uint)uStack_168._2_2_;
        while( true ) {
          uVar23 = (ulonglong)uVar32;
          uStack_e4 = 0;
          uStack_158 = uVar34;
          auStack_f8 = auStack_150;
          uStack_e8 = uStack_140;
          func_0x0001003c7820(auStack_f8);
          auVar38._0_8_ = func_0x0001003c7820(auStack_f8);
          auVar3 = auStack_f8;
          uVar32 = (ushort)uVar23;
          auVar38._8_8_ = extraout_XMM0_Qb;
          uVar27 = (uStack_e8 >> 0x10) + (uint)uStack_178;
          uVar35 = (uStack_e8 & 0xffff) + (uVar27 >> 0x10) + (uStack_154 & 0xffff);
          uStack_e8 = CONCAT22((short)uVar27,(short)uVar35);
          uVar27 = (uint)(ushort)auStack_f8._14_2_ + (uVar35 >> 0x10 & 1) + (uint)uVar34;
          uVar8 = auStack_f8._10_2_;
          uVar35 = (uint)(ushort)auStack_f8._12_2_ + (uVar27 >> 0x10 & 1) + (uint)uVar33;
          auStack_f8._12_2_ = (short)uVar35;
          auStack_f8._14_2_ = (short)uVar27;
          auVar7 = auStack_f8;
          auStack_f8._8_2_ = auVar3._8_2_;
          uVar26 = auStack_f8._8_2_;
          uVar35 = (uint)(ushort)uVar8 + (uVar35 >> 0x10 & 1) + uVar14;
          auStack_f8._12_4_ = auVar7._12_4_;
          auStack_f8._0_10_ = auVar3._0_10_;
          auStack_f8._10_2_ = (short)uVar35;
          auVar7 = auStack_f8;
          uVar35 = (uint)(ushort)uVar26 + (uVar35 >> 0x10 & 1) + (uint)uVar22;
          auStack_f8._6_2_ = auVar3._6_2_;
          uVar26 = auStack_f8._6_2_;
          auStack_f8._10_6_ = auVar7._10_6_;
          auStack_f8._0_8_ = auVar3._0_8_;
          auStack_f8._8_2_ = (short)uVar35;
          auVar7 = auStack_f8;
          iVar17 = (uVar35 >> 0x10 & 1) + (uint)(ushort)uVar26 + ((uint)uVar23 & 0xffff);
          auStack_f8._4_2_ = auVar3._4_2_;
          auStack_f8._8_8_ = auVar7._8_8_;
          auStack_f8._6_2_ = (short)iVar17;
          sVar11 = auStack_f8._4_2_ + ((ushort)((uint)iVar17 >> 0x10) & 1) + sStack_138;
          auStack_f8._2_2_ = auVar3._2_2_;
          uVar12 = auStack_f8._2_2_ + 3;
          auStack_f8._4_2_ = sVar11;
          auStack_f8._0_2_ = auVar3._0_2_;
          auStack_f8._2_2_ = uVar12;
          while (sVar11 != 0) {
            auVar38._0_8_ = func_0x0001003c7820(auStack_f8);
            uVar32 = (ushort)uVar23;
            auVar38._8_8_ = extraout_XMM0_Qb_00;
            uVar12 = auStack_f8._2_2_ + 1;
            sVar11 = auStack_f8._4_2_;
            auStack_f8._2_2_ = uVar12;
          }
          if ((uStack_e4 != 0) || (0x3ffe < uVar12)) {
            uVar26 = (undefined2)uStack_154;
            uVar20 = uStack_178;
            uVar34 = uStack_158;
            goto code_r0x0001003ca004;
          }
          iVar16 = iVar16 + 1;
          uVar13 = uVar13 - 1;
          uVar33 = auStack_f8._12_2_;
          uVar14 = (uint)auStack_f8._10_2_;
          uVar22 = auStack_f8._8_2_;
          uVar32 = auStack_f8._6_2_;
          uVar34 = auStack_f8._14_2_;
          uStack_140._2_2_ = (ushort)(uStack_e8 >> 0x10);
          auStack_150 = auStack_f8;
          uStack_140 = uStack_e8;
          if (0x21 < iVar16) break;
          uStack_178 = uStack_140._2_2_;
          sStack_138 = auStack_f8._4_2_;
          uStack_154 = uStack_e8;
        }
        uStack_140._0_2_ = (undefined2)uStack_e8;
        auVar38 = auStack_f8;
        uVar20 = uStack_140._2_2_;
        uVar26 = (undefined2)uStack_140;
code_r0x0001003ca004:
        uVar12 = auVar38._2_2_;
        if (auVar38._0_2_ != 0) {
          uVar12 = uVar12 | 0x8000;
        }
        uStack_160 = CONCAT44(CONCAT22(uVar12,uVar32),CONCAT22(uVar22,(short)uVar14));
        uStack_168 = CONCAT62(CONCAT24(uVar33,CONCAT22(uVar34,uVar26)),uVar20);
      }
      lVar21 = 0;
      iVar16 = -0x1000;
      uStack_128 = (undefined2)_UNK_1019c87a0;
      uStack_126 = (undefined2)((uint)_UNK_1019c87a0 >> 0x10);
      uStack_124 = (undefined2)_UNK_1019c87a4;
      uStack_122 = (undefined2)((uint)_UNK_1019c87a4 >> 0x10);
      uStack_120 = (undefined2)_UNK_1019c87a8;
      uStack_11e = (undefined2)((uint)_UNK_1019c87a8 >> 0x10);
      sStack_11c = (short)_UNK_1019c87ac;
      uStack_11a = (ushort)((uint)_UNK_1019c87ac >> 0x10);
      auStack_b8._8_8_ = uStack_160;
      auStack_b8._0_8_ = uStack_168;
      iVar17 = ecmp(&UNK_1019c87a0,auStack_b8);
      while (0 < iVar17) {
        iVar17 = ecmp(&UNK_1019c88b0 + lVar21,auStack_b8);
        if (-1 < iVar17) {
          emul(auStack_b8,&UNK_1019c87e0 + lVar21,auStack_b8);
          emul(&uStack_128,&UNK_1019c87e0 + lVar21,&uStack_128);
          uVar13 = uVar13 + iVar16;
        }
        iVar16 = iVar16 / 2;
        if (iVar16 == 0) break;
        lVar21 = lVar21 + 0x10;
        iVar17 = ecmp(&UNK_1019c87a0,auStack_b8);
      }
      ediv(&UNK_1019c87a0,&uStack_128,&uStack_128);
    }
    Var5 = CONCAT28(uStack_124,
                    CONCAT26(uStack_122,CONCAT24(uStack_120,CONCAT22(uStack_11e,sStack_11c))));
    uStack_140 = CONCAT22(uStack_128,uStack_126);
    uStack_a8 = uStack_140;
    auStack_150._0_4_ = CONCAT22(uStack_11a,(short)uStack_11a >> 0xf) & 0x7fffffff;
    auStack_150._4_2_ = 0;
    auStack_150._6_10_ = Var5;
    auStack_b8._0_8_ = auStack_150._0_8_;
    auStack_150._8_8_ = SUB108((unkuint10)Var5 >> 0x10,0);
    auStack_b8._8_8_ = auStack_150._8_8_;
    auStack_150._0_8_ = (uStack_160 >> 0x20) << 0x30;
    auStack_150._8_2_ = uStack_160._2_2_;
    auStack_150._10_2_ = (ushort)uStack_160;
    auStack_150._12_2_ = uStack_168._6_2_;
    auStack_150._14_2_ = uStack_168._4_2_;
    auVar3 = auStack_150;
    uStack_140 = CONCAT22((ushort)uStack_168,uStack_168._2_2_);
    auStack_150._0_4_ = CONCAT22(uVar12,(short)uVar12 >> 0xf) & 0x7fffffff;
    auVar38 = auStack_150;
    auStack_150._8_8_ = auVar3._8_8_;
    uStack_c8 = uStack_140;
    uStack_a4 = 0;
    auStack_d8._8_8_ = auStack_150._8_8_;
    auStack_d8._0_8_ = auStack_150._0_8_;
    uStack_c4 = 0;
    auStack_150 = auVar38;
    sVar11 = FUN_1003c72e0(auStack_b8,auStack_d8);
    iVar16 = 2;
    uVar6 = uStack_98;
    if (sVar11 == 10) {
      cVar25 = '\x01';
      uVar13 = uVar13 + 1;
    }
    else {
      while (cVar25 = (char)sVar11, sVar11 == 0) {
        uStack_98._2_2_ = (undefined2)((uint)uVar6 >> 0x10);
        iVar17 = 2;
        lVar21 = 0;
        while (*(short *)(auStack_d8 + lVar21 + 4) == *(short *)(&UNK_1019c87c4 + lVar21)) {
          iVar17 = iVar17 + 1;
          lVar21 = lVar21 + 2;
          if (10 < iVar17) goto code_r0x0001003ca25c;
        }
        uStack_98 = uVar6;
        func_0x0001003c7a70(auStack_d8);
        uStack_e8 = uStack_c8;
        uStack_e4 = 0;
        auStack_f8 = auStack_d8;
        func_0x0001003c7a70(auStack_f8);
        func_0x0001003c7a70(auStack_f8);
        auVar3 = auStack_d8;
        uVar14 = (uint)uStack_c4;
        uStack_c4 = (ushort)(uVar14 + uStack_e4);
        uVar14 = (uStack_c8 >> 0x10) + (uVar14 + uStack_e4 >> 0x10) + (uStack_e8 >> 0x10);
        uVar35 = (uStack_c8 & 0xffff) + (uVar14 >> 0x10 & 1) + (uStack_e8 & 0xffff);
        uStack_c8 = CONCAT22((short)uVar14,(short)uVar35);
        uVar14 = (uint)extraout_XMM0_Wh + (uVar35 >> 0x10 & 1) + (uint)(ushort)auStack_f8._14_2_;
        uVar26 = auStack_d8._10_2_;
        uVar35 = (uint)(ushort)auStack_d8._12_2_ + (uVar14 >> 0x10 & 1) +
                 (uint)(ushort)auStack_f8._12_2_;
        auStack_d8._12_2_ = (short)uVar35;
        auStack_d8._14_2_ = (short)uVar14;
        auVar38 = auStack_d8;
        auStack_d8._8_2_ = auVar3._8_2_;
        uVar8 = auStack_d8._8_2_;
        uVar14 = (uint)(ushort)uVar26 + (uVar35 >> 0x10 & 1) + (uint)(ushort)auStack_f8._10_2_;
        auStack_d8._12_4_ = auVar38._12_4_;
        auStack_d8._0_10_ = auVar3._0_10_;
        auStack_d8._10_2_ = (short)uVar14;
        auVar38 = auStack_d8;
        auStack_d8._6_2_ = auVar3._6_2_;
        uVar26 = auStack_d8._6_2_;
        uVar14 = (uint)(ushort)uVar8 + (uVar14 >> 0x10 & 1) + (uint)(ushort)auStack_f8._8_2_;
        auStack_d8._10_6_ = auVar38._10_6_;
        auStack_d8._0_8_ = auVar3._0_8_;
        auStack_d8._8_2_ = (short)uVar14;
        iVar17 = (uint)(ushort)uVar26 + (uVar14 >> 0x10 & 1) + (uint)(ushort)auStack_f8._6_2_;
        auStack_d8._6_2_ = (short)iVar17;
        auStack_d8._4_2_ = auVar3._4_2_;
        auStack_d8._0_4_ = auVar3._0_4_;
        auStack_d8._4_2_ =
             auStack_d8._4_2_ + ((ushort)((uint)iVar17 >> 0x10) & 1) + auStack_f8._4_2_;
        sVar11 = FUN_1003c72e0(auStack_b8,auStack_d8);
        uVar13 = uVar13 - 1;
        uVar6 = uStack_98;
      }
    }
code_r0x0001003ca25c:
    uStack_98 = CONCAT22(uStack_98._2_2_,0x2e00);
    uVar23 = (ulonglong)(uStack_118 + 1);
    uStack_98 = CONCAT31(uStack_98._1_3_,cVar25 + '0');
    pcVar9 = (char *)((longlong)&uStack_98 + 2);
    do {
      pcVar19 = pcVar9;
      func_0x0001003c7a70(auStack_d8);
      uStack_e8 = uStack_c8;
      uStack_e4 = 0;
      auStack_f8 = auStack_d8;
      func_0x0001003c7a70(auStack_f8);
      func_0x0001003c7a70(auStack_f8);
      auVar3 = auStack_d8;
      uVar14 = (uint)uStack_c4;
      uStack_c4 = (ushort)(uVar14 + uStack_e4);
      uVar14 = (uStack_c8 >> 0x10) + (uVar14 + uStack_e4 >> 0x10) + (uStack_e8 >> 0x10);
      uVar35 = (uStack_c8 & 0xffff) + (uVar14 >> 0x10 & 1) + (uStack_e8 & 0xffff);
      uStack_c8 = CONCAT22((short)uVar14,(short)uVar35);
      uVar14 = (uint)extraout_XMM0_Wh_00 + (uVar35 >> 0x10 & 1) + (uint)(ushort)auStack_f8._14_2_;
      uVar26 = auStack_d8._10_2_;
      uVar35 = (uint)(ushort)auStack_d8._12_2_ + (uVar14 >> 0x10 & 1) +
               (uint)(ushort)auStack_f8._12_2_;
      auStack_d8._12_2_ = (short)uVar35;
      auStack_d8._14_2_ = (short)uVar14;
      auVar38 = auStack_d8;
      auStack_d8._8_2_ = auVar3._8_2_;
      uVar8 = auStack_d8._8_2_;
      uVar14 = (uint)(ushort)uVar26 + (uVar35 >> 0x10 & 1) + (uint)(ushort)auStack_f8._10_2_;
      auStack_d8._12_4_ = auVar38._12_4_;
      auStack_d8._0_10_ = auVar3._0_10_;
      auStack_d8._10_2_ = (short)uVar14;
      auVar38 = auStack_d8;
      auStack_d8._6_2_ = auVar3._6_2_;
      uVar26 = auStack_d8._6_2_;
      uVar14 = (uint)(ushort)uVar8 + (uVar14 >> 0x10 & 1) + (uint)(ushort)auStack_f8._8_2_;
      auStack_d8._10_6_ = auVar38._10_6_;
      auStack_d8._0_8_ = auVar3._0_8_;
      auStack_d8._8_2_ = (short)uVar14;
      iVar17 = (uint)(ushort)uVar26 + (uVar14 >> 0x10 & 1) + (uint)(ushort)auStack_f8._6_2_;
      auStack_d8._6_2_ = (short)iVar17;
      auStack_d8._4_2_ = auVar3._4_2_;
      auStack_d8._0_4_ = auVar3._0_4_;
      auStack_d8._4_2_ = auStack_d8._4_2_ + ((ushort)((uint)iVar17 >> 0x10) & 1) + auStack_f8._4_2_;
      uVar12 = FUN_1003c72e0(auStack_b8,auStack_d8);
      *pcVar19 = (char)uVar12 + '0';
      uVar23 = uVar23 - 1;
      pcVar9 = pcVar19 + 1;
    } while (uVar23 != 0);
    if (4 < uVar12) {
      if (uVar12 == 5) {
        lVar21 = 0;
        do {
          if (*(short *)(auStack_d8 + lVar21 + 4) != *(short *)(&UNK_1019c87c4 + lVar21))
          goto code_r0x0001003ca3c7;
          iVar16 = iVar16 + 1;
          lVar21 = lVar21 + 2;
        } while (iVar16 < 0xb);
        if ((pcVar19[-1] & 1U) == 0) goto code_r0x0001003ca404;
      }
code_r0x0001003ca3c7:
      pbVar29 = (byte *)(pcVar19 + -1);
      bVar10 = pcVar19[-1];
      while ((bVar10 & 0x7f) != 0x2e) {
        bVar10 = (bVar10 & 0x7f) + 1;
        *pbVar29 = bVar10;
        if (bVar10 < 0x3a) goto code_r0x0001003ca404;
        *pbVar29 = 0x30;
        pbVar29 = pbVar29 + -1;
        bVar10 = *pbVar29;
      }
      bVar10 = pbVar29[-1];
      pbVar29[-1] = (byte)((char)bVar10 + 1);
      if (0x39 < (char)bVar10 + 1) {
        uVar13 = uVar13 + 1;
        pbVar29[-1] = 0x31;
      }
    }
code_r0x0001003ca404:
    cVar25 = pcVar19[-1];
    while (cVar25 == '0') {
      cVar25 = pcVar19[-2];
      pcVar19 = pcVar19 + -1;
    }
    if (pcVar19[-1] == '.') {
      *pcVar19 = '0';
      pcVar19 = pcVar19 + 1;
    }
    *pcVar19 = '\0';
  }
  lVar21 = lStack_100;
  uVar35 = (uint)uVar31;
  uVar23 = 0;
  uVar14 = 0;
  if (uStack_114 == 0) {
code_r0x0001003ca6b5:
    uVar35 = uVar14;
    uVar31 = uStack_110;
    puStack_188 = &uStack_98;
    iVar16 = qsnprintf(lVar21 + uVar23,uStack_110 - uVar23,&UNK_1019993f4,pcStack_108);
    lVar24 = uVar23 + (longlong)iVar16;
  }
  else {
    uVar27 = uStack_114;
    if (uVar35 != 0) {
      uVar27 = ((uStack_114 + ((int)~uVar13 >> 0x1f)) - uVar35) - 2;
    }
    uVar14 = -uVar13;
    if ((int)-uVar13 < 0) {
      uVar14 = uVar13;
    }
    if ((uVar14 == 0) || (uVar27 < uVar14)) {
      uVar14 = uVar35;
      if (uVar35 != 0) {
        uVar14 = func_0x0001015f0e20((longlong)&uStack_98 + 2);
        if (uVar35 < uVar14) {
          do {
            uVar14 = (uint)uVar31;
            if (*(char *)((longlong)&uStack_98 + (longlong)(int)uVar14 + 1) != '0') break;
            uVar18 = uVar14 - 1;
            uVar31 = (ulonglong)uVar18;
            uVar14 = 0;
          } while (uVar18 != 0);
          if (0x2f < (longlong)(int)uVar14 + 2U) goto DAT_1003ca77b;
          *(undefined1 *)((longlong)&uStack_98 + (longlong)(int)uVar14 + 2) = 0;
        }
        uVar14 = uVar35 - uVar14;
        if (uVar27 != 0) {
          if ((int)uVar13 < 0) {
            uVar27 = uVar27 - 1;
            if (uVar27 == 0) goto code_r0x0001003ca6b5;
          }
          uVar23 = (ulonglong)uVar27;
          func_0x0001015f0dcc(lVar21,0x20,uVar27);
          *(undefined1 *)(uVar23 + lVar21) = 0;
        }
      }
      goto code_r0x0001003ca6b5;
    }
    if ((uStack_98._2_1_ == '0') && (uStack_98._3_1_ == '\0')) {
      uStack_98._0_2_ = (ushort)(byte)uStack_98;
    }
    else {
      lVar24 = func_0x0001015f0e20((longlong)&uStack_98 + 2);
      func_0x0001015f0dc6((longlong)&uStack_98 + 1,(longlong)&uStack_98 + 2,lVar24 + 1);
    }
    if (uVar35 != 0) {
      uVar18 = uVar14;
      if ((int)uVar13 < 1) {
        uVar18 = 1;
      }
      uVar27 = uVar27 - uVar18;
      if (uVar27 != 0) {
        func_0x0001015f0dcc(lVar21,0x20,uVar27);
        *(undefined1 *)(lVar21 + (ulonglong)uVar27) = 0;
        uVar23 = (ulonglong)uVar27;
      }
    }
    if ((int)uVar13 < 1) {
      if (*pcStack_108 != '\0') {
        *(char *)(lVar21 + uVar23) = *pcStack_108;
        uVar23 = uVar23 + 1;
      }
      *(undefined1 *)(lVar21 + uVar23) = 0x30;
      *(undefined1 *)(uVar23 + 1 + lVar21) = 0x2e;
      lVar24 = uVar23 + 2;
      if ((uVar35 == 0) || ((int)uVar14 <= (int)uVar35)) {
        iVar16 = uVar14 - 1;
        if (iVar16 == 0) {
          if (uVar35 != 0) goto code_r0x0001003ca5e2;
        }
        else {
          func_0x0001015f0dcc(lVar21 + lVar24,0x30,(longlong)iVar16);
          lVar24 = lVar24 + iVar16;
          if (uVar35 != 0) {
            uVar31 = (ulonglong)(uVar35 - iVar16);
code_r0x0001003ca5e2:
            uVar23 = func_0x0001015f0e20(&uStack_98);
            uVar35 = (uint)uVar31;
            if (uVar35 < (uint)uVar23) {
              if (0x2f < uVar35) {
DAT_1003ca77b:
                FUN_1015f04b0();
                pcVar2 = (code *)swi(3);
                (*pcVar2)();
                return;
              }
              *(undefined1 *)((longlong)&uStack_98 + uVar31) = 0;
              uVar23 = uVar31;
            }
            uVar35 = uVar35 - (int)uVar23;
          }
        }
        uVar13 = 0;
        goto code_r0x0001003ca60d;
      }
      uVar13 = 0;
      uVar31 = uStack_110;
    }
    else {
      uVar13 = func_0x0001015f0e20(&uStack_98);
      uVar27 = uVar35;
      if (uVar14 < uVar13) {
        if (uVar35 != 0) {
          uVar13 = uVar13 + (-1 - uVar14);
          if (uVar35 < uVar13) {
            if (0x2f < (longlong)(int)(uVar14 + uVar35) + 1U) goto DAT_1003ca77b;
            *(undefined1 *)((longlong)&uStack_98 + (longlong)(int)(uVar14 + uVar35) + 1) = 0;
            uVar13 = uVar35;
          }
          uVar27 = uVar35 - uVar13;
        }
        uVar13 = uVar14 + 1;
      }
      puStack_180 = &uStack_98;
      puStack_188 = (undefined4 *)CONCAT44(puStack_188._4_4_,uVar13);
      iVar16 = qsnprintf(lVar21 + uVar23,uStack_110 - uVar23,&UNK_1019c89bc,pcStack_108);
      lVar24 = uVar23 + (longlong)iVar16;
      bVar37 = uVar35 == 0;
      uVar35 = uVar27;
      if ((bVar37) && (*(char *)((longlong)&uStack_98 + (ulonglong)uVar13) == (char)uVar31)) {
        uVar35 = uVar27 + 1;
      }
      if (uVar13 <= uVar14) {
        lVar30 = (longlong)(int)((uVar14 - uVar13) + 1);
        func_0x0001015f0dcc(lVar21 + lVar24,0x30,lVar30);
        lVar24 = lVar24 + lVar30;
      }
      *(undefined1 *)(lVar21 + lVar24) = 0x2e;
      lVar24 = lVar24 + 1;
code_r0x0001003ca60d:
      uVar31 = uStack_110;
      iVar16 = qsnprintf(lVar21 + lVar24,uStack_110 - lVar24,&UNK_10198f5c4,
                         (longlong)&uStack_98 + (ulonglong)uVar13);
      lVar24 = lVar24 + iVar16;
      uVar13 = 0;
    }
  }
  if (uVar35 != 0) {
    uVar14 = (int)uVar31 - (int)lVar24;
    if (uVar14 < uVar35) {
      uVar35 = uVar14;
      if (uVar14 == 0) goto code_r0x0001003ca717;
    }
    func_0x0001015f0dcc(lVar21 + lVar24,0x30,(longlong)(int)uVar35);
    lVar24 = lVar24 + (int)uVar35;
    *(undefined1 *)(lVar24 + lVar21) = 0;
    uVar31 = uStack_110;
  }
code_r0x0001003ca717:
  if (uVar13 != 0) {
    qsnprintf(lVar21 + lVar24,uVar31 - lVar24,&UNK_1019c89c4,uVar13);
  }
DAT_1003ca74c:
  FUN_1015efaf0(uStack_68 ^ (ulonglong)auStack_1a8);
  return;
}

