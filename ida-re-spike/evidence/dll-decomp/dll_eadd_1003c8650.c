// requested: eadd
// resolved: eadd @ 1003c8650


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void eadd(undefined2 *param_1,undefined2 *param_2,undefined8 *param_3,char param_4)

{
  ushort uVar1;
  ushort uVar2;
  ushort uVar3;
  ushort uVar4;
  undefined1 auVar5 [12];
  undefined6 uVar6;
  undefined1 auVar7 [14];
  undefined6 uVar8;
  undefined8 uVar9;
  unkbyte10 Var10;
  undefined1 auVar11 [16];
  char cVar12;
  ushort uVar13;
  int iVar14;
  longlong lVar15;
  ushort uVar16;
  short sVar17;
  ushort uVar18;
  int iVar19;
  uint uVar20;
  uint uVar21;
  ushort uVar22;
  undefined8 uVar23;
  uint uVar24;
  ushort uVar25;
  undefined2 uVar26;
  uint uVar27;
  ushort uVar28;
  ushort uVar29;
  undefined4 uVar30;
  undefined4 uVar31;
  uint uVar32;
  ushort uVar33;
  undefined4 uVar34;
  undefined4 uVar35;
  undefined1 auStack_b8 [32];
  undefined4 uStack_98;
  bool bStack_88;
  ushort uStack_86;
  ushort uStack_84;
  ushort uStack_82;
  short sStack_80;
  uint uStack_7c;
  uint uStack_78;
  undefined8 uStack_70;
  undefined1 auStack_68 [16];
  undefined4 uStack_58;
  ushort uStack_54;
  ushort uStack_50;
  ushort uStack_4e;
  ushort auStack_4c [4];
  ushort uStack_44;
  ushort uStack_42;
  undefined4 uStack_40;
  ushort uStack_3c;
  ulonglong uStack_38;
  
                    /* 0x3c8650  382  eadd */
  uStack_38 = _DAT_101fb7140 ^ (ulonglong)auStack_b8;
  uVar18 = param_1[6];
  uVar13 = param_1[7];
  uVar28 = param_2[5];
  uVar29 = param_2[4];
  uVar25 = param_2[3];
  uVar27 = (uint)(ushort)param_2[1];
  auStack_4c[1] = uVar18;
  uVar1 = param_1[5];
  auStack_4c[2] = uVar1;
  uVar2 = param_1[4];
  auStack_4c[3] = uVar2;
  uVar3 = param_1[3];
  uStack_44 = uVar3;
  uVar4 = param_1[2];
  uStack_42 = uVar4;
  uStack_7c = (uint)(ushort)param_1[1];
  uVar33 = param_2[7];
  uStack_40 = CONCAT22(*param_1,param_1[1]);
  uVar20 = uStack_40;
  uStack_50 = (short)uVar13 >> 0xf;
  uVar24 = (uint)uStack_50;
  uVar16 = uVar33 & 0x7fff;
  uStack_84 = param_2[6];
  auVar7._2_8_ = auStack_68._8_8_;
  auVar7._0_2_ = uStack_84;
  auVar7._10_4_ = 0;
  auStack_68._0_14_ = auVar7 << 0x30;
  uStack_82 = param_2[2];
  uVar22 = (short)uVar33 >> 0xf;
  auStack_68._14_2_ = uStack_82;
  uStack_4e = uVar13 & 0x7fff;
  auStack_4c[0] = 0;
  uStack_3c = 0;
  auStack_68._0_4_ = CONCAT22(uVar33,uVar22) & 0x7fffffff;
  auStack_68._8_2_ = uVar28;
  auStack_68._10_2_ = uVar29;
  auStack_68._12_2_ = uVar25;
  uStack_58 = CONCAT22(*param_2,param_2[1]);
  uVar21 = uStack_58;
  uStack_54 = 0;
  if (param_4 != '\0') {
    uVar22 = ~uVar22;
    auStack_68._0_2_ = uVar22;
  }
  uStack_78 = (uint)uVar16;
  iVar19 = (uVar13 & 0x7fff) - uStack_78;
  uVar32 = auStack_68._0_4_;
  iVar14 = auStack_68._4_4_;
  uVar33 = auStack_68._6_2_;
  if (iVar19 < 1) {
    uVar21 = CONCAT22(uVar13,uStack_50) & 0x7fffffff;
    iVar14 = (uint)uVar18 << 0x10;
    uVar30 = CONCAT22(uVar2,uVar1);
    uVar31 = CONCAT22(uVar4,uVar3);
    uStack_70 = auStack_68._0_8_;
    uVar34 = auStack_68._8_4_;
    uVar35 = auStack_68._12_4_;
    auVar11 = auStack_68;
  }
  else {
    uVar32 = CONCAT22(uVar13,uStack_50) & 0x7fffffff;
    uStack_70 = CONCAT26(uVar18,(uint6)uVar32);
    auVar5._8_2_ = uVar1;
    auVar5._0_8_ = uStack_70;
    auVar5._10_2_ = uVar2;
    auVar11._12_2_ = uVar3;
    auVar11._0_12_ = auVar5;
    auVar11._14_2_ = uVar4;
    uVar22 = (ushort)uVar32;
    uStack_58 = uStack_40;
    uVar16 = (ushort)(uVar32 >> 0x10);
    iVar19 = -iVar19;
    uStack_78 = (uint)uVar16;
    auStack_4c[2] = auStack_68._8_2_;
    uStack_40 = uVar21;
    uStack_50 = auStack_68._0_2_;
    uStack_4e = auStack_68._2_2_;
    auStack_4c[0] = auStack_68._4_2_;
    auStack_4c[3] = auStack_68._10_2_;
    uStack_44 = auStack_68._12_2_;
    uStack_42 = auStack_68._14_2_;
    uStack_7c = uVar21;
    uVar21 = auStack_68._0_4_;
    uVar30 = auStack_68._8_4_;
    uVar31 = auStack_68._12_4_;
    uVar34 = auVar5._8_4_;
    uVar35 = auVar11._12_4_;
    uVar28 = uVar1;
    uVar29 = uVar2;
    uVar25 = uVar3;
    uVar27 = uVar20;
    uVar24 = auStack_68._0_4_;
    uStack_84 = uVar18;
    uStack_82 = uVar4;
    auStack_4c[1] = auStack_68._6_2_;
    uVar33 = uVar18;
  }
  auStack_68 = auVar11;
  uVar20 = uStack_58;
  auStack_4c[0] = 0;
  sStack_80 = 0;
  uVar18 = (ushort)uVar24;
  uVar26 = (undefined2)uVar27;
  bStack_88 = false;
  uStack_86 = auStack_4c[2];
  if (iVar19 == 0) {
    iVar19 = 2;
    lVar15 = 0;
    do {
      if (*(ushort *)((longlong)auStack_4c + lVar15) != *(ushort *)(auStack_68 + lVar15 + 4)) {
        if (*(ushort *)((longlong)auStack_4c + lVar15) <= *(ushort *)(auStack_68 + lVar15 + 4))
        goto code_r0x0001003c897a;
        uStack_7c = uStack_58 & 0xffff;
        uVar18 = (ushort)uVar32;
        uVar22 = (ushort)uVar21;
        auStack_4c[2] = (ushort)uVar34;
        auStack_68._4_4_ = iVar14;
        auStack_68._0_4_ = uVar21;
        auStack_68._8_4_ = uVar30;
        auStack_68._12_4_ = uVar31;
        uVar27 = uStack_40 & 0xffff;
        uStack_4e = (ushort)(uVar32 >> 0x10);
        auStack_4c[0] = 0;
        auStack_4c[3] = (ushort)((uint)uVar34 >> 0x10);
        uStack_44 = (ushort)uVar35;
        uStack_42 = (ushort)((uint)uVar35 >> 0x10);
        uVar23 = CONCAT44(iVar14,uVar21);
        uStack_84 = (ushort)((uint)iVar14 >> 0x10);
        uVar13 = (ushort)((uint)uVar31 >> 0x10);
        uVar25 = (ushort)uVar31;
        uVar29 = (ushort)((uint)uVar30 >> 0x10);
        sStack_80 = 0;
        uVar28 = (ushort)uVar30;
        uVar21 = uStack_58;
        uVar20 = uStack_40;
        uStack_58 = uStack_40;
        uStack_50 = uVar18;
        auStack_4c[1] = uVar33;
        goto code_r0x0001003c8983;
      }
      iVar19 = iVar19 + 1;
      lVar15 = lVar15 + 2;
    } while (iVar19 < 0xb);
    if ((uVar18 != uVar22) || (uVar16 == 0)) {
      *param_3 = 0;
      param_3[1] = 0;
      goto code_r0x0001003c88db;
    }
    uVar16 = (ushort)(uStack_78 + 1);
    if (0x7ffe < uStack_78 + 1) goto code_r0x0001003c8b54;
code_r0x0001003c889d:
    uVar18 = uStack_82;
    uVar13 = uStack_84;
  }
  else {
    if (iVar19 < -0x71) goto code_r0x0001003c889d;
    iVar14 = eshift(&uStack_50);
    bStack_88 = iVar14 != 1;
    uStack_7c = uStack_40 & 0xffff;
    uVar18 = uStack_50;
code_r0x0001003c897a:
    uVar23 = uStack_70;
    uVar21 = uStack_40;
    uVar13 = uStack_82;
code_r0x0001003c8983:
    auVar5 = (undefined1  [12])auStack_68._0_12_;
    Var10 = auStack_68._0_10_;
    uVar9 = auStack_68._0_8_;
    uVar8 = auStack_68._0_6_;
    if (uVar18 == uVar22) {
      uVar6 = CONCAT24(uStack_44,CONCAT22(auStack_4c[3],auStack_4c[2]));
      uVar21 = (uVar21 >> 0x10) + (uVar20 >> 0x10);
      uVar20 = (uStack_7c & 0xffff) + (uVar21 >> 0x10) + (uVar27 & 0xffff);
      uStack_58 = CONCAT22((short)uVar21,(short)uVar20);
      uVar21 = (uVar20 >> 0x10 & 1) + (uint)uStack_42 + (uint)auStack_68._14_2_;
      uVar20 = (uVar21 >> 0x10 & 1) + (uint)uStack_44 + (uint)uVar25;
      auStack_68._12_2_ = (short)uVar20;
      auStack_68._0_14_ = CONCAT212(auStack_68._12_2_,auVar5);
      auStack_68._14_2_ = (short)uVar21;
      uVar21 = (uVar20 >> 0x10 & 1) + ((uint)((uint6)uVar6 >> 0x10) & 0xffff) + (uint)uVar29;
      auStack_68._10_2_ = (short)uVar21;
      auStack_68._0_12_ = CONCAT210(auStack_68._10_2_,Var10);
      uVar21 = (uint)uVar28 + (uVar21 >> 0x10 & 1) + (uint)auStack_4c[2];
      auStack_68._8_2_ = (short)uVar21;
      auStack_68._0_10_ = CONCAT28(auStack_68._8_2_,uVar9);
      iVar14 = (uVar21 >> 0x10 & 1) +
               (uint)auStack_4c[1] + (uint)(ushort)((ulonglong)uVar23 >> 0x30);
      auStack_68._6_2_ = (short)iVar14;
      auStack_68._0_8_ = CONCAT26(auStack_68._6_2_,uVar8);
      sVar17 = ((ushort)((uint)iVar14 >> 0x10) & 1) + auStack_4c[0];
      lVar15 = (CONCAT26(uStack_42,uVar6) >> 0x18) << 8;
      uStack_54 = uStack_3c;
    }
    else {
      uStack_54 = (ushort)-(uint)uStack_3c;
      uVar21 = ((uStack_58 >> 0x10) - (-(uint)uStack_3c >> 0x10 & 1)) - (uVar21 >> 0x10);
      uVar20 = ((uVar27 & 0xffff) - (uVar21 >> 0x10 & 1)) - (uStack_7c & 0xffff);
      uStack_58 = CONCAT22((short)uVar21,(short)uVar20);
      uVar20 = ((uint)uVar13 - (uint)uStack_42) - (uVar20 >> 0x10 & 1);
      uVar21 = ((uint)uVar25 - (uint)uStack_44) - (uVar20 >> 0x10 & 1);
      auStack_68._12_2_ = (short)uVar21;
      auStack_68._0_14_ = CONCAT212(auStack_68._12_2_,auVar5);
      auStack_68._14_2_ = (short)uVar20;
      uVar21 = ((uint)uVar29 -
               ((uint)(CONCAT24(uStack_44,CONCAT22(auStack_4c[3],auStack_4c[2])) >> 0x10) & 0xffff))
               - (uVar21 >> 0x10 & 1);
      auStack_68._10_2_ = (short)uVar21;
      auStack_68._0_12_ = CONCAT210(auStack_68._10_2_,Var10);
      uVar21 = ((uint)uVar28 - (uVar21 >> 0x10 & 1)) - (uint)auStack_4c[2];
      auStack_68._8_2_ = (short)uVar21;
      auStack_68._0_10_ = CONCAT28(auStack_68._8_2_,uVar9);
      iVar14 = ((uint)uStack_84 - (uint)auStack_4c[1]) - (uVar21 >> 0x10 & 1);
      auStack_68._6_2_ = (short)iVar14;
      auStack_68._0_8_ = CONCAT26(auStack_68._6_2_,uVar8);
      lVar15 = CONCAT71((uint7)(((ulonglong)CONCAT22(auStack_4c[1],auStack_4c[0]) << 0x20) >> 0x28),
                        1);
      sVar17 = -(((ushort)((uint)iVar14 >> 0x10) & 1) + auStack_4c[0]);
    }
    auStack_68._4_2_ = sStack_80 + sVar17;
    uStack_98 = 0x70;
    uStack_86 = auStack_4c[2];
    cVar12 = emdnorm(auStack_68,bStack_88,lVar15,uStack_78);
    if (cVar12 == '\0') {
code_r0x0001003c8b54:
      *param_3 = 0;
      param_3[1] = 0;
      goto code_r0x0001003c88db;
    }
    uVar26 = (undefined2)uStack_58;
    uVar28 = auStack_68._8_2_;
    uVar29 = auStack_68._10_2_;
    uVar25 = auStack_68._12_2_;
    uVar18 = auStack_68._14_2_;
    uVar13 = auStack_68._6_2_;
    uVar22 = auStack_68._0_2_;
    uVar16 = auStack_68._2_2_;
  }
  if (uVar22 != 0) {
    uVar16 = uVar16 | 0x8000;
  }
  *(ushort *)((longlong)param_3 + 0xe) = uVar16;
  *(ushort *)((longlong)param_3 + 0xc) = uVar13;
  *(undefined2 *)param_3 = uStack_58._2_2_;
  *(ushort *)((longlong)param_3 + 10) = uVar28;
  *(ushort *)(param_3 + 1) = uVar29;
  *(ushort *)((longlong)param_3 + 6) = uVar25;
  *(ushort *)((longlong)param_3 + 4) = uVar18;
  *(undefined2 *)((longlong)param_3 + 2) = uVar26;
code_r0x0001003c88db:
  FUN_1015efaf0(uStack_38 ^ (ulonglong)auStack_b8);
  return;
}

