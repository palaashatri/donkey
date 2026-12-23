// requested: emdnorm
// resolved: emdnorm @ 1003c9100


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void emdnorm(undefined8 *param_1,uint param_2,char param_3,int param_4,int param_5)

{
  ushort *puVar1;
  undefined8 *puVar2;
  short sVar3;
  short sVar4;
  short sVar5;
  short sVar6;
  short sVar7;
  short sVar8;
  short sVar9;
  short sVar10;
  ushort uVar11;
  ushort uVar12;
  ushort uVar13;
  ushort uVar14;
  ushort uVar15;
  ushort uVar16;
  ushort uVar17;
  ushort uVar18;
  ushort uVar19;
  int iVar20;
  uint uVar21;
  short *psVar22;
  ushort uVar23;
  uint uVar24;
  ulonglong uVar25;
  longlong lVar26;
  ushort uVar27;
  ushort uVar28;
  char cVar29;
  longlong lVar30;
  ushort uVar31;
  ushort uVar32;
  ushort uVar33;
  ushort uVar34;
  ushort uVar35;
  ushort uVar36;
  ushort uVar37;
  ushort uVar38;
  ushort uVar39;
  ushort uVar40;
  ushort uVar41;
  ushort uVar42;
  ushort uVar43;
  ushort uVar44;
  ushort uVar45;
  ushort uVar46;
  undefined1 auStack_88 [32];
  char cStack_68;
  uint uStack_64;
  undefined8 uStack_60;
  undefined8 uStack_58;
  undefined4 uStack_50;
  undefined2 uStack_4c;
  ulonglong uStack_48;
  
                    /* 0x3c9100  393  emdnorm */
  uStack_48 = _DAT_101fb7140 ^ (ulonglong)auStack_88;
  cStack_68 = param_3;
  uStack_64 = param_2 & 0xff;
  iVar20 = FUN_1003c7650();
  if ((iVar20 < 0x71) && (param_4 = param_4 - iVar20, param_4 < 0x7fff)) {
    uVar24 = param_2 & 0xff;
    if (param_4 < 0) {
      if (param_4 < -0x70) goto code_r0x0001003c944e;
      iVar20 = eshift(param_1,param_4);
      uStack_64 = param_2 & 0xff;
      if (iVar20 != 1) {
        uStack_64 = 1;
      }
      uVar24 = uStack_64;
    }
    cVar29 = (char)uVar24;
    if (param_5 != 0) {
      uStack_50 = 0;
      uStack_4c = 0;
      uStack_60 = 0;
      uStack_58 = 0;
      if (param_5 == 0x18) {
        lVar30 = 4;
        uStack_58 = 0x100;
        lVar26 = 8;
code_r0x0001003c92a8:
        uVar28 = 0x100;
        uVar27 = 0xff;
        uVar23 = 0x80;
code_r0x0001003c92b7:
        if (param_4 < 1) {
          func_0x0001003c7820(param_1);
        }
        uVar17 = _UNK_1019c89de;
        uVar16 = _UNK_1019c89dc;
        uVar15 = _UNK_1019c89da;
        uVar14 = _UNK_1019c89d8;
        uVar13 = _UNK_1019c89d6;
        uVar12 = _UNK_1019c89d4;
        uVar11 = _UNK_1019c89d2;
        uVar19 = _UNK_1019c89d0;
        uVar24 = (int)lVar30 + 1;
        puVar1 = (ushort *)((longlong)param_1 + lVar30 * 2);
        uVar18 = *(ushort *)((longlong)param_1 + lVar30 * 2) & uVar27;
        if ((uVar24 < 0xb) && (0xf < 0xb - uVar24)) {
          uVar21 = 0xb - uVar24 & 0x8000000f;
          if ((int)uVar21 < 0) {
            uVar21 = (uVar21 - 1 | 0xfffffff0) + 1;
          }
          uVar39 = 0;
          uVar40 = 0;
          uVar41 = 0;
          uVar42 = 0;
          uVar43 = 0;
          uVar44 = 0;
          uVar45 = 0;
          uVar46 = 0;
          uVar31 = 0;
          uVar32 = 0;
          uVar33 = 0;
          uVar34 = 0;
          uVar35 = 0;
          uVar36 = 0;
          uVar37 = 0;
          uVar38 = 0;
          do {
            lVar30 = (longlong)(int)uVar24;
            uVar24 = uVar24 + 0x10;
            psVar22 = (short *)((longlong)param_1 + lVar30 * 2);
            sVar3 = *psVar22;
            sVar4 = psVar22[1];
            sVar5 = psVar22[2];
            sVar6 = psVar22[3];
            sVar7 = psVar22[4];
            sVar8 = psVar22[5];
            sVar9 = psVar22[6];
            sVar10 = psVar22[7];
            puVar2 = (undefined8 *)((longlong)param_1 + lVar30 * 2);
            *puVar2 = 0;
            puVar2[1] = 0;
            uVar39 = uVar39 | ~-(ushort)(sVar3 == 0) & uVar19;
            uVar40 = uVar40 | ~-(ushort)(sVar4 == 0) & uVar11;
            uVar41 = uVar41 | ~-(ushort)(sVar5 == 0) & uVar12;
            uVar42 = uVar42 | ~-(ushort)(sVar6 == 0) & uVar13;
            uVar43 = uVar43 | ~-(ushort)(sVar7 == 0) & uVar14;
            uVar44 = uVar44 | ~-(ushort)(sVar8 == 0) & uVar15;
            uVar45 = uVar45 | ~-(ushort)(sVar9 == 0) & uVar16;
            uVar46 = uVar46 | ~-(ushort)(sVar10 == 0) & uVar17;
            psVar22 = (short *)((longlong)param_1 + lVar30 * 2 + 0x10);
            sVar3 = *psVar22;
            sVar4 = psVar22[1];
            sVar5 = psVar22[2];
            sVar6 = psVar22[3];
            sVar7 = psVar22[4];
            sVar8 = psVar22[5];
            sVar9 = psVar22[6];
            sVar10 = psVar22[7];
            puVar2 = (undefined8 *)((longlong)param_1 + lVar30 * 2 + 0x10);
            *puVar2 = 0;
            puVar2[1] = 0;
            uVar31 = uVar31 | ~-(ushort)(sVar3 == 0) & uVar19;
            uVar32 = uVar32 | ~-(ushort)(sVar4 == 0) & uVar11;
            uVar33 = uVar33 | ~-(ushort)(sVar5 == 0) & uVar12;
            uVar34 = uVar34 | ~-(ushort)(sVar6 == 0) & uVar13;
            uVar35 = uVar35 | ~-(ushort)(sVar7 == 0) & uVar14;
            uVar36 = uVar36 | ~-(ushort)(sVar8 == 0) & uVar15;
            uVar37 = uVar37 | ~-(ushort)(sVar9 == 0) & uVar16;
            uVar38 = uVar38 | ~-(ushort)(sVar10 == 0) & uVar17;
          } while ((int)uVar24 < (int)(0xb - uVar21));
          uVar18 = uVar18 | uVar31 | uVar39 | uVar35 | uVar43 | uVar33 | uVar41 | uVar37 | uVar45 |
                            uVar32 | uVar40 | uVar36 | uVar44 | uVar34 | uVar42 | uVar38 | uVar46;
        }
        if ((int)uVar24 < 0xb) {
          uVar25 = (ulonglong)(0xb - uVar24);
          psVar22 = (short *)((longlong)param_1 + (longlong)(int)uVar24 * 2);
          uVar19 = uVar18;
          do {
            sVar3 = *psVar22;
            *psVar22 = 0;
            uVar18 = uVar19 | 1;
            if (sVar3 == 0) {
              uVar18 = uVar19;
            }
            uVar25 = uVar25 - 1;
            psVar22 = psVar22 + 1;
            uVar19 = uVar18;
          } while (uVar25 != 0);
        }
        *puVar1 = *puVar1 & ~uVar27;
code_r0x0001003c93c8:
        cVar29 = (char)uStack_64;
        param_3 = cStack_68;
      }
      else {
        if (param_5 == 0x35) {
          uVar28 = 0x800;
          uVar23 = 0x400;
          uStack_58 = 0x80000000000;
          lVar30 = 6;
          uVar27 = 0x7ff;
          lVar26 = 0xc;
          goto code_r0x0001003c92b7;
        }
        if (param_5 == 0x38) {
          lVar30 = 6;
          uStack_58 = 0x10000000000;
          lVar26 = 0xc;
          goto code_r0x0001003c92a8;
        }
        uVar23 = 0x8000;
        uVar28 = 1;
        if (param_5 != 0x40) {
          uStack_50 = 0x10000;
          lVar30 = 10;
          uVar27 = 0xffff;
          lVar26 = 0x12;
          uVar23 = 0x8000;
          if (param_5 < 0x40) goto code_r0x0001003c92b7;
          uVar18 = *(ushort *)((longlong)param_1 + 0x14);
          uVar28 = 1;
          uVar23 = 0x8000;
          goto code_r0x0001003c93c8;
        }
        uVar18 = *(ushort *)((longlong)param_1 + 0xe);
        uStack_58 = 0x100000000;
        lVar26 = 0xc;
        lVar30 = 3;
        psVar22 = (short *)(param_1 + 2);
        do {
          sVar3 = *psVar22;
          *psVar22 = 0;
          uVar27 = uVar18 | 1;
          if (sVar3 == 0) {
            uVar27 = uVar18;
          }
          uVar18 = uVar27;
          lVar30 = lVar30 + -1;
          psVar22 = psVar22 + 1;
        } while (lVar30 != 0);
      }
      if ((uVar23 & uVar18) == 0) goto code_r0x0001003c93fd;
      if (uVar18 == uVar23) {
        if (cVar29 == '\0') {
          if ((*(ushort *)(lVar26 + (longlong)param_1) & uVar28) != 0) goto code_r0x0001003c93f0;
        }
        else if (param_3 == '\0') goto code_r0x0001003c93f0;
      }
      else {
code_r0x0001003c93f0:
        func_0x0001003c7010(&uStack_60,param_1);
      }
code_r0x0001003c93fd:
      if ((param_5 < 0x40) && (param_4 < 1)) {
        func_0x0001003c7a70(param_1);
      }
      if (*(short *)((longlong)param_1 + 4) != 0) {
        func_0x0001003c7820(param_1);
        param_4 = param_4 + 1;
      }
    }
    *(undefined2 *)((longlong)param_1 + 0x14) = 0;
    if ((param_4 < 0x7fff) && (0 < param_4)) {
      *(short *)((longlong)param_1 + 2) = (short)param_4;
      goto code_r0x0001003c945d;
    }
  }
code_r0x0001003c944e:
  *param_1 = 0;
  param_1[1] = 0;
  *(undefined4 *)(param_1 + 2) = 0;
  *(undefined2 *)((longlong)param_1 + 0x14) = 0;
code_r0x0001003c945d:
  FUN_1015efaf0(uStack_48 ^ (ulonglong)auStack_88);
  return;
}

