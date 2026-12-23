// requested: diff_metadata
// resolved: diff_metadata @ 100398210


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */
/* WARNING: Restarted to delay deadcode elimination for space: stack */

void diff_metadata(longlong *param_1,undefined8 *param_2,undefined8 *param_3,ulonglong param_4)

{
  undefined4 *puVar1;
  char cVar2;
  char cVar3;
  undefined1 uVar4;
  undefined4 uVar5;
  undefined4 uVar6;
  code *pcVar7;
  undefined8 uVar8;
  undefined8 uVar9;
  longlong *plVar10;
  undefined4 uVar11;
  int iVar12;
  int iVar13;
  longlong lVar14;
  undefined *puVar15;
  int *piVar16;
  int *piVar17;
  int *piVar18;
  undefined1 *puVar19;
  ulonglong uVar20;
  ulonglong uVar21;
  undefined8 *puVar22;
  undefined **ppuVar23;
  undefined *puVar24;
  undefined8 *puVar25;
  undefined4 *puVar26;
  ulonglong uVar27;
  undefined1 *puVar28;
  uint uVar29;
  longlong *plVar30;
  longlong lVar31;
  undefined **ppuVar32;
  undefined *puVar33;
  ulonglong uVar34;
  int *piVar35;
  int *piVar36;
  longlong lVar37;
  longlong lVar38;
  bool bVar39;
  longlong *aplStack_1180 [2];
  longlong alStack_1170 [3];
  char acStack_1158 [8];
  undefined *puStack_1150;
  longlong lStack_1148;
  longlong lStack_1140;
  undefined *puStack_1138;
  longlong lStack_1130;
  char acStack_1120 [8];
  undefined *puStack_1118;
  longlong lStack_1110;
  undefined *puStack_1100;
  longlong lStack_10f8;
  longlong alStack_10e8 [3];
  undefined *puStack_10d0;
  longlong lStack_10c8;
  undefined *puStack_10b8;
  longlong lStack_10b0;
  undefined8 uStack_10a0;
  undefined8 uStack_1098;
  undefined8 uStack_1090;
  undefined8 uStack_1088;
  longlong alStack_1080 [7];
  undefined1 *puStack_1048;
  ulonglong uStack_1040;
  undefined1 auStack_1038 [4080];
  ulonglong uStack_48;
  undefined8 uStack_40;
  
                    /* 0x398210  334  diff_metadata */
  uStack_40 = &UNK_100398232;
  lVar14 = FUN_1015f0350();
  lVar14 = -lVar14;
  puVar28 = auStack_1038 + lVar14 + 0x1000;
  uStack_48 = _DAT_101fb7140 ^ (ulonglong)(auStack_1038 + lVar14 + 0x1000);
  *(longlong **)((longlong)aplStack_1180 + lVar14 + 0x11b0) = param_1;
  if ((param_4 & 1) != 0) {
    *(undefined **)((longlong)&uStack_40 + lVar14) = &UNK_100398262;
    iVar12 = score_metadata(param_2);
    *(undefined **)((longlong)&uStack_40 + lVar14) = &UNK_10039826c;
    iVar13 = score_metadata(param_3);
    puVar28 = auStack_1038 + lVar14 + 0x1000;
    if (iVar12 != iVar13) {
      pcVar7 = *(code **)(*param_1 + 8);
      *(undefined **)((longlong)&uStack_40 + lVar14) = &UNK_100398282;
      (*pcVar7)(param_1,iVar12,iVar13);
      puVar28 = auStack_1038 + lVar14 + 0x1000;
    }
  }
  puVar22 = (undefined8 *)0x0;
  if (1 < (ulonglong)param_2[1]) {
    puVar22 = param_2;
  }
  puVar25 = (undefined8 *)0x0;
  if (1 < (ulonglong)param_3[1]) {
    puVar25 = param_3;
  }
  if (puVar22 == (undefined8 *)0x0) {
    bVar39 = puVar25 == (undefined8 *)0x0;
code_r0x0001003982d2:
    if (!bVar39) goto code_r0x0001003982d4;
  }
  else {
    if (puVar25 != (undefined8 *)0x0) {
      puVar24 = &UNK_10198c24b;
      if (puVar25[1] != 0) {
        puVar24 = (undefined *)*puVar25;
      }
      puVar33 = &UNK_10198c24b;
      if (puVar22[1] != 0) {
        puVar33 = (undefined *)*puVar22;
      }
      *(undefined **)(puVar28 + -8) = &UNK_1003982d0;
      iVar12 = func_0x0001015f0e32(puVar33,puVar24);
      bVar39 = iVar12 == 0;
      goto code_r0x0001003982d2;
    }
code_r0x0001003982d4:
    pcVar7 = *(code **)(*param_1 + 0x10);
    *(undefined **)(puVar28 + -8) = &UNK_1003982e3;
    (*pcVar7)(param_1,puVar22,puVar25);
  }
  *(undefined **)(puVar28 + -8) = &UNK_1003982f0;
  FUN_1003969e0(alStack_10e8,param_2 + 4);
  *(undefined **)(puVar28 + -8) = &UNK_1003982fe;
  FUN_1003969e0(alStack_1170,param_3 + 4);
  aplStack_1180[0] = alStack_10e8;
  aplStack_1180[1] = alStack_1170;
  *(code **)(puVar28 + 0x20) = FUN_100048e50;
  *(undefined **)(puVar28 + -8) = &UNK_100398336;
  FUN_1015efb3c(acStack_1158,0x38,2,&UNK_100396b20);
  *(undefined8 *)(puVar28 + 0x70) = 0;
  *(undefined8 *)(puVar28 + 0x78) = 0;
  if ((*(longlong *)(alStack_10e8[0] + 0x10) != 0) && (*(longlong *)(alStack_10e8[0] + 0x18) != 0))
  {
    uVar9 = *(undefined8 *)(alStack_10e8[0] + 0x10);
    uVar8 = *(undefined8 *)(alStack_10e8[0] + 0x18);
    *(undefined8 *)(puVar28 + 0x70) = uVar9;
    *(undefined8 *)(puVar28 + 0x78) = uVar8;
    uVar8 = *(undefined8 *)(alStack_10e8[0] + 0x18);
    *(undefined **)(puVar28 + -8) = &UNK_100398376;
    extract_type_from_metadata(acStack_1158,uVar9,uVar8);
  }
  if ((*(longlong *)(alStack_1170[0] + 0x10) != 0) && (*(longlong *)(alStack_1170[0] + 0x18) != 0))
  {
    uVar9 = *(undefined8 *)(alStack_1170[0] + 0x10);
    uVar8 = *(undefined8 *)(alStack_1170[0] + 0x18);
    *(undefined **)(puVar28 + -8) = &UNK_1003983a3;
    extract_type_from_metadata(acStack_1120,uVar9,uVar8);
  }
  if (acStack_1158[0] == acStack_1120[0]) {
    puVar24 = &UNK_101996a78;
    if (lStack_1110 != 0) {
      puVar24 = puStack_1118;
    }
    puVar33 = &UNK_101996a78;
    if (lStack_1148 != 0) {
      puVar33 = puStack_1150;
    }
    *(undefined **)(puVar28 + -8) = &UNK_1003983d2;
    iVar12 = func_0x0001015f0e32(puVar33,puVar24);
    if (iVar12 == 0) {
      puVar24 = &UNK_101996a78;
      if (lStack_10f8 != 0) {
        puVar24 = puStack_1100;
      }
      puVar33 = &UNK_101996a78;
      if (lStack_1130 != 0) {
        puVar33 = puStack_1138;
      }
      *(undefined **)(puVar28 + -8) = &UNK_1003983f5;
      iVar12 = func_0x0001015f0e32(puVar33,puVar24);
      if (iVar12 == 0) goto code_r0x00010039840b;
    }
  }
  pcVar7 = *(code **)(*param_1 + 0x18);
  *(undefined **)(puVar28 + -8) = &UNK_10039840a;
  (*pcVar7)(param_1,acStack_1158,acStack_1120);
code_r0x00010039840b:
  *(undefined **)(puVar28 + -8) = &UNK_100398422;
  FUN_1015efbac(acStack_1158,0x38,2,FUN_100048e50);
  *(undefined8 *)(puVar28 + 0x60) = 1;
  iVar12 = 1;
  *(undefined4 *)(puVar28 + 0x58) = 1;
  do {
    lVar31 = 0;
    *(code **)(puVar28 + 0x20) = FUN_10002a820;
    *(undefined **)(puVar28 + -8) = &UNK_100398461;
    FUN_1015efb3c(&puStack_10d0,0x18,2,&UNK_10002a520);
    *(undefined2 *)(puVar28 + 0x30) = 0;
    uStack_10a0 = 0;
    uStack_1098 = 0;
    uStack_1090 = 0;
    uStack_1088 = 0;
    lVar14 = 0x30;
    if (iVar12 != 0) {
      lVar14 = 0x40;
    }
    *(longlong *)(puVar28 + 0x50) = lVar14;
    ppuVar32 = &puStack_10d0;
    plVar30 = &uStack_10a0;
    do {
      lVar37 = *aplStack_1180[lVar31];
      if ((*(longlong *)(lVar37 + lVar14) != 0) && (*(longlong *)(lVar37 + 8 + lVar14) != 0)) {
        puVar26 = (undefined4 *)(lVar37 + lVar14);
        uVar5 = puVar26[1];
        uVar6 = puVar26[2];
        uVar11 = puVar26[3];
        *(undefined4 *)plVar30 = *puVar26;
        *(undefined4 *)((longlong)plVar30 + 4) = uVar5;
        *(undefined4 *)(plVar30 + 1) = uVar6;
        *(undefined4 *)((longlong)plVar30 + 0xc) = uVar11;
        lVar14 = *plVar30;
        lVar37 = plVar30[1] - lVar14;
        puVar24 = ppuVar32[1] + -1;
        if (ppuVar32[1] == (undefined *)0x0) {
          puVar24 = (undefined *)0x0;
        }
        puVar33 = puVar24 + lVar37 + 1;
        if (ppuVar32[2] < puVar33) {
          puVar15 = *ppuVar32;
          *(undefined **)(puVar28 + -8) = &UNK_1003984f8;
          puVar15 = (undefined *)qvector_reserve(ppuVar32,puVar15,puVar33,1);
          *ppuVar32 = puVar15;
        }
        ppuVar32[1] = puVar33;
        (puVar24 + lVar37)[(longlong)*ppuVar32] = 0;
        puVar33 = *ppuVar32;
        *(undefined **)(puVar28 + -8) = &UNK_10039851b;
        func_0x0001015f0dc6(puVar33 + (longlong)puVar24,lVar14,lVar37);
        puVar28[lVar31 + 0x30] = 1;
        lVar14 = *(longlong *)(puVar28 + 0x50);
      }
      lVar31 = lVar31 + 1;
      plVar30 = plVar30 + 2;
      ppuVar32 = ppuVar32 + 3;
    } while (lVar31 < 2);
    cVar2 = puVar28[0x30];
    cVar3 = puVar28[0x31];
    if (cVar2 == cVar3) {
      puVar24 = &UNK_10198c24b;
      if (lStack_10b0 != 0) {
        puVar24 = puStack_10b8;
      }
      puVar33 = &UNK_10198c24b;
      if (lStack_10c8 != 0) {
        puVar33 = puStack_10d0;
      }
      *(undefined **)(puVar28 + -8) = &UNK_100398572;
      iVar12 = func_0x0001015f0e32(puVar33,puVar24);
      if (iVar12 != 0) goto code_r0x000100398576;
    }
    else {
code_r0x000100398576:
      ppuVar32 = &puStack_10b8;
      if (cVar3 == '\0') {
        ppuVar32 = (undefined **)0x0;
      }
      ppuVar23 = &puStack_10d0;
      if (cVar2 == '\0') {
        ppuVar23 = (undefined **)0x0;
      }
      pcVar7 = *(code **)(**(longlong **)(puVar28 + 0x68) + 0x20);
      *(undefined **)(puVar28 + -8) = &UNK_1003985a2;
      (*pcVar7)(*(longlong **)(puVar28 + 0x68),ppuVar23,ppuVar32,*(int *)(puVar28 + 0x58) != 0);
    }
    *(undefined **)(puVar28 + -8) = &UNK_1003985be;
    FUN_1015efbac(&puStack_10d0,0x18,2,FUN_10002a820);
    iVar12 = *(int *)(puVar28 + 0x58) + -1;
    *(int *)(puVar28 + 0x58) = iVar12;
  } while (-1 < iVar12);
  uVar34 = 1;
  do {
    *(code **)(puVar28 + 0x20) = FUN_100048c30;
    *(undefined **)(puVar28 + -8) = &UNK_100398610;
    FUN_1015efb3c(acStack_1158,0x18,2,&UNK_10002a520);
    piVar16 = (int *)0x0;
    *(undefined8 *)(puVar28 + 0x38) = 0;
    *(undefined8 *)(puVar28 + 0x40) = 0;
    *(undefined8 *)(puVar28 + 0x48) = 0;
    *(undefined8 *)(puVar28 + 0x70) = 0;
    *(undefined8 *)(puVar28 + 0x78) = 0;
    lVar14 = 0;
    *(undefined8 *)(puVar28 + 0x58) = 0;
    lVar31 = 0x50;
    if ((int)uVar34 != 0) {
      lVar31 = 0x60;
    }
    *(longlong *)(puVar28 + 0x50) = lVar31;
    do {
      lVar37 = *aplStack_1180[lVar14];
      if ((*(longlong *)(lVar37 + lVar31) != 0) && (*(longlong *)(lVar37 + 8 + lVar31) != 0)) {
        puVar26 = (undefined4 *)(lVar37 + lVar31);
        uVar5 = puVar26[1];
        uVar6 = puVar26[2];
        uVar11 = puVar26[3];
        puVar1 = (undefined4 *)(puVar28 + lVar14 * 0x10 + 0x70);
        *puVar1 = *puVar26;
        puVar1[1] = uVar5;
        puVar1[2] = uVar6;
        puVar1[3] = uVar11;
        uVar8 = *(undefined8 *)(puVar28 + lVar14 * 0x10 + 0x70);
        *(undefined **)(puVar28 + -8) = &UNK_1003986a2;
        extract_insn_cmts_from_metadata(alStack_1170 + lVar14 * 3 + 3,uVar8);
        if ((lVar14 == 0) && (*(undefined **)(puVar28 + 0x48) < puStack_1150)) {
          *(undefined **)(puVar28 + -8) = &UNK_1003986c7;
          piVar16 = (int *)qvector_reserve(puVar28 + 0x38,*(undefined8 *)(puVar28 + 0x38),
                                           puStack_1150,0x18);
          *(int **)(puVar28 + 0x38) = piVar16;
        }
        else {
          piVar16 = *(int **)(puVar28 + 0x38);
        }
        lVar31 = (longlong)*(int *)(acStack_1120 + lVar14 * 0x18 + -0x30);
        if (0 < lVar31) {
          lVar37 = 0;
          do {
            uVar21 = 0;
            lVar38 = alStack_1170[lVar14 * 3 + 3];
            iVar12 = *(int *)(lVar38 + 4 + lVar37);
            iVar13 = *(int *)(lVar38 + lVar37);
            uVar34 = *(ulonglong *)(puVar28 + 0x40);
            if (uVar34 != 0) {
              piVar35 = piVar16;
              do {
                if ((*piVar35 == iVar13) && (piVar35[1] == iVar12)) {
                  if (piVar35 != (int *)0x0) goto code_r0x00010039878e;
                  break;
                }
                uVar21 = uVar21 + 1;
                piVar35 = piVar35 + 6;
              } while (uVar21 < uVar34);
            }
            if (*(ulonglong *)(puVar28 + 0x48) < uVar34 + 1) {
              *(undefined **)(puVar28 + -8) = &UNK_10039875a;
              piVar16 = (int *)qvector_reserve(puVar28 + 0x38,piVar16,uVar34 + 1,0x18);
              *(int **)(puVar28 + 0x38) = piVar16;
              uVar34 = *(ulonglong *)(puVar28 + 0x40);
            }
            piVar35 = piVar16 + uVar34 * 6;
            piVar35[0] = -1;
            piVar35[1] = -1;
            piVar35[2] = 0;
            piVar35[3] = 0;
            piVar35[4] = 0;
            piVar35[5] = 0;
            *(longlong *)(puVar28 + 0x40) = *(longlong *)(puVar28 + 0x40) + 1;
            *piVar35 = iVar13;
            piVar35[1] = iVar12;
code_r0x00010039878e:
            *(longlong *)(piVar35 + lVar14 * 2 + 2) = lVar37 + 8 + lVar38;
            lVar37 = lVar37 + 0x20;
            lVar31 = lVar31 + -1;
            piVar16 = *(int **)(puVar28 + 0x38);
          } while (lVar31 != 0);
          lVar14 = *(longlong *)(puVar28 + 0x58);
        }
        lVar31 = *(longlong *)(puVar28 + 0x50);
      }
      lVar14 = lVar14 + 1;
      *(longlong *)(puVar28 + 0x58) = lVar14;
    } while (lVar14 < 2);
    piVar35 = piVar16 + *(longlong *)(puVar28 + 0x40) * 6;
    lVar14 = ((longlong)piVar35 - (longlong)piVar16) / 6 +
             ((longlong)piVar35 - (longlong)piVar16 >> 0x3f);
    lVar14 = (lVar14 >> 2) - (lVar14 >> 0x3f);
    uVar4 = puVar28[0x30];
    if (lVar14 < 0x21) {
      *(undefined **)(puVar28 + -8) = &UNK_100398815;
      FUN_100396240(piVar16,piVar35,uVar4);
    }
    else {
      uVar21 = lVar14 - lVar14 / 2;
      uVar34 = 0x7fffffffffffffff;
      if ((longlong)uVar21 < 0x7fffffffffffffff) {
        uVar34 = uVar21;
      }
      if (0xaa < uVar21) {
        if ((uVar34 < 0xaaaaaaaaaaaaaab) && (0 < (longlong)uVar34)) {
          do {
            *(undefined **)(puVar28 + -8) = &UNK_100398884;
            puVar19 = (undefined1 *)FUN_1015f0a0c(uVar34 * 0x18,&UNK_101d44ba0);
            if (puVar19 != (undefined1 *)0x0) {
              if (uVar34 < 0xab) goto code_r0x000100398898;
              goto code_r0x0001003988ac;
            }
            uVar34 = uVar34 >> 1;
          } while (uVar34 != 0);
        }
        puVar19 = (undefined1 *)0x0;
code_r0x000100398898:
        *(undefined **)(puVar28 + -8) = &UNK_1003988a0;
        func_0x0001015f0a04(puVar19);
        uVar21 = 0xaa;
      }
      uVar34 = uVar21;
      puVar19 = auStack_1038;
code_r0x0001003988ac:
      puVar28[0x28] = uVar4;
      *(ulonglong *)(puVar28 + 0x20) = uVar34;
      *(undefined **)(puVar28 + -8) = &UNK_1003988d4;
      puStack_1048 = puVar19;
      uStack_1040 = uVar34;
      FUN_100396630(piVar16,piVar35,lVar14,puVar19);
      if (0xaa < uStack_1040) {
        *(undefined **)(puVar28 + -8) = &UNK_1003988ee;
        func_0x0001015f0a04(puStack_1048);
      }
    }
    lVar37 = 0;
    lVar14 = *(longlong *)(puVar28 + 0x40);
    lVar31 = *(longlong *)(puVar28 + 0x38);
    if (lVar14 != 0) {
      uVar8 = *(undefined8 *)(puVar28 + 0x60);
      do {
        puVar22 = *(undefined8 **)(lVar31 + 0x10 + lVar37);
        puVar25 = *(undefined8 **)(lVar31 + 8 + lVar37);
        if (puVar25 == (undefined8 *)0x0) {
          bVar39 = puVar22 == (undefined8 *)0x0;
code_r0x000100398967:
          if (!bVar39) goto code_r0x000100398969;
        }
        else {
          if (puVar22 != (undefined8 *)0x0) {
            puVar24 = &UNK_10198c24b;
            if (puVar22[1] != 0) {
              puVar24 = (undefined *)*puVar22;
            }
            puVar33 = &UNK_10198c24b;
            if (puVar25[1] != 0) {
              puVar33 = (undefined *)*puVar25;
            }
            *(undefined **)(puVar28 + -8) = &UNK_100398965;
            iVar12 = func_0x0001015f0e32(puVar33,puVar24);
            bVar39 = iVar12 == 0;
            goto code_r0x000100398967;
          }
code_r0x000100398969:
          lVar38 = **(longlong **)(puVar28 + 0x68);
          puVar28[0x28] = (int)uVar8 != 0;
          *(undefined8 **)(puVar28 + 0x20) = puVar22;
          uVar5 = *(undefined4 *)(lVar31 + 4 + lVar37);
          uVar6 = *(undefined4 *)(lVar31 + lVar37);
          pcVar7 = *(code **)(lVar38 + 0x28);
          *(undefined **)(puVar28 + -8) = &UNK_100398991;
          (*pcVar7)(*(longlong **)(puVar28 + 0x68),uVar6,uVar5,puVar25);
          lVar31 = *(longlong *)(puVar28 + 0x38);
        }
        lVar37 = lVar37 + 0x18;
        lVar14 = lVar14 + -1;
      } while (lVar14 != 0);
    }
    if (lVar31 != 0) {
      *(undefined8 *)(puVar28 + 0x40) = 0;
      *(undefined **)(puVar28 + -8) = &UNK_1003989b6;
      func_0x0001003afc60(lVar31);
      *(undefined8 *)(puVar28 + 0x38) = 0;
      *(undefined8 *)(puVar28 + 0x48) = 0;
    }
    *(undefined **)(puVar28 + -8) = &UNK_1003989db;
    FUN_1015efbac(acStack_1158,0x18,2,FUN_100048c30);
    uVar8 = *(undefined8 *)(puVar28 + 0x60);
    uVar34 = (ulonglong)((int)uVar8 - 1U);
    *(ulonglong *)(puVar28 + 0x60) = uVar34;
  } while (-1 < (int)((int)uVar8 - 1U));
  *(code **)(puVar28 + 0x20) = FUN_1001bea10;
  *(undefined **)(puVar28 + -8) = &UNK_100398a22;
  FUN_1015efb3c(acStack_1158,0x18,2,&UNK_10002a520);
  piVar16 = (int *)0x0;
  *(undefined8 *)(puVar28 + 0x38) = 0;
  *(undefined8 *)(puVar28 + 0x40) = 0;
  *(undefined8 *)(puVar28 + 0x48) = 0;
  *(undefined8 *)(puVar28 + 0x70) = 0;
  *(undefined8 *)(puVar28 + 0x78) = 0;
  lVar14 = 0;
  *(undefined8 *)(puVar28 + 0x50) = 0;
  do {
    *(longlong *)(puVar28 + 0x58) = lVar14 * 8;
    lVar31 = *aplStack_1180[lVar14];
    if ((*(longlong *)(lVar31 + 0x70) != 0) && (*(longlong *)(lVar31 + 0x78) != 0)) {
      uVar5 = *(undefined4 *)(lVar31 + 0x74);
      uVar6 = *(undefined4 *)(lVar31 + 0x78);
      uVar11 = *(undefined4 *)(lVar31 + 0x7c);
      puVar26 = (undefined4 *)(puVar28 + lVar14 * 0x10 + 0x70);
      *puVar26 = *(undefined4 *)(lVar31 + 0x70);
      puVar26[1] = uVar5;
      puVar26[2] = uVar6;
      puVar26[3] = uVar11;
      uVar8 = *(undefined8 *)(puVar28 + lVar14 * 0x10 + 0x70);
      *(undefined **)(puVar28 + -8) = &UNK_100398ab0;
      extract_extra_cmts_from_metadata(alStack_1170 + lVar14 * 3 + 3,uVar8);
      if ((lVar14 == 0) && (*(undefined **)(puVar28 + 0x48) < puStack_1150)) {
        *(undefined **)(puVar28 + -8) = &UNK_100398ad5;
        piVar16 = (int *)qvector_reserve(puVar28 + 0x38,*(undefined8 *)(puVar28 + 0x38),puStack_1150
                                         ,0x28);
        *(int **)(puVar28 + 0x38) = piVar16;
      }
      else {
        piVar16 = *(int **)(puVar28 + 0x38);
      }
      lVar31 = (longlong)*(int *)(acStack_1120 + lVar14 * 0x18 + -0x30);
      if (0 < lVar31) {
        lVar37 = lVar14 * 8 + 0x18;
        *(longlong *)(puVar28 + 0x60) = lVar37;
        lVar38 = 0;
        do {
          uVar21 = 0;
          piVar35 = (int *)(alStack_1170[lVar14 * 3 + 3] + lVar38);
          iVar12 = piVar35[1];
          iVar13 = *piVar35;
          uVar34 = *(ulonglong *)(puVar28 + 0x40);
          if (uVar34 != 0) {
            piVar17 = piVar16;
            do {
              if ((*piVar17 == iVar13) && (piVar17[1] == iVar12)) {
                if (piVar17 != (int *)0x0) goto code_r0x000100398ba6;
                break;
              }
              uVar21 = uVar21 + 1;
              piVar17 = piVar17 + 10;
            } while (uVar21 < uVar34);
          }
          if (*(ulonglong *)(puVar28 + 0x48) < uVar34 + 1) {
            *(undefined **)(puVar28 + -8) = &UNK_100398b6a;
            piVar16 = (int *)qvector_reserve(puVar28 + 0x38,piVar16,uVar34 + 1,0x28);
            *(int **)(puVar28 + 0x38) = piVar16;
            uVar34 = *(ulonglong *)(puVar28 + 0x40);
            lVar37 = *(longlong *)(puVar28 + 0x60);
          }
          piVar17 = piVar16 + uVar34 * 10;
          piVar17[0] = -1;
          piVar17[1] = -1;
          piVar17[2] = 0;
          piVar17[3] = 0;
          piVar17[4] = 0;
          piVar17[5] = 0;
          piVar17[6] = 0;
          piVar17[7] = 0;
          piVar17[8] = 0;
          piVar17[9] = 0;
          *(longlong *)(puVar28 + 0x40) = *(longlong *)(puVar28 + 0x40) + 1;
          *piVar17 = iVar13;
          piVar17[1] = iVar12;
code_r0x000100398ba6:
          *(int **)(*(longlong *)(puVar28 + 0x58) + 8 + (longlong)piVar17) = piVar35 + 2;
          *(int **)(lVar37 + (longlong)piVar17) = piVar35 + 8;
          lVar38 = lVar38 + 0x38;
          lVar31 = lVar31 + -1;
          piVar16 = *(int **)(puVar28 + 0x38);
        } while (lVar31 != 0);
        lVar14 = *(longlong *)(puVar28 + 0x50);
      }
    }
    lVar14 = lVar14 + 1;
    *(longlong *)(puVar28 + 0x50) = lVar14;
  } while (lVar14 < 2);
  piVar35 = piVar16 + *(longlong *)(puVar28 + 0x40) * 10;
  lVar14 = ((longlong)piVar35 - (longlong)piVar16) / 0x28;
  if (lVar14 < 0x21) {
    *(undefined **)(puVar28 + -8) = &UNK_100398c2e;
    FUN_100396370(piVar16,piVar35,puVar28[0x30]);
  }
  else {
    uVar21 = lVar14 - lVar14 / 2;
    uVar34 = 0x7fffffffffffffff;
    if ((longlong)uVar21 < 0x7fffffffffffffff) {
      uVar34 = uVar21;
    }
    if (0x66 < uVar21) {
      if ((uVar34 < 0x666666666666667) && (0 < (longlong)uVar34)) {
        do {
          *(undefined **)(puVar28 + -8) = &UNK_100398c94;
          puVar19 = (undefined1 *)FUN_1015f0a0c(uVar34 * 0x28,&UNK_101d44ba0);
          if (puVar19 != (undefined1 *)0x0) {
            if (uVar34 < 0x67) goto code_r0x000100398cab;
            puStack_1048 = puVar19;
            goto code_r0x000100398cc6;
          }
          uVar34 = uVar34 >> 1;
        } while (uVar34 != 0);
      }
      puVar19 = (undefined1 *)0x0;
code_r0x000100398cab:
      *(undefined **)(puVar28 + -8) = &UNK_100398cb3;
      func_0x0001015f0a04(puVar19);
      uVar21 = 0x66;
    }
    uVar34 = uVar21;
    puStack_1048 = auStack_1038;
code_r0x000100398cc6:
    uStack_1040 = uVar34;
    puVar28[0x28] = puVar28[0x30];
    *(ulonglong *)(puVar28 + 0x20) = uVar34;
    *(undefined **)(puVar28 + -8) = &UNK_100398ce9;
    FUN_100396740(piVar16,piVar35,lVar14);
    if (0x66 < uStack_1040) {
      *(undefined **)(puVar28 + -8) = &UNK_100398d00;
      func_0x0001015f0a04(puStack_1048);
    }
  }
  lVar31 = 0;
  lVar14 = *(longlong *)(puVar28 + 0x40);
  if (lVar14 != 0) {
    do {
      puVar26 = (undefined4 *)(*(longlong *)(puVar28 + 0x38) + lVar31);
      puVar22 = *(undefined8 **)(puVar26 + 4);
      puVar25 = *(undefined8 **)(puVar26 + 2);
      if (puVar25 == (undefined8 *)0x0) {
        bVar39 = puVar22 == (undefined8 *)0x0;
code_r0x000100398d79:
        if (!bVar39) goto code_r0x000100398d7b;
        plVar30 = *(longlong **)(puVar28 + 0x68);
      }
      else {
        if (puVar22 != (undefined8 *)0x0) {
          puVar24 = &UNK_10198c24b;
          if (puVar22[1] != 0) {
            puVar24 = (undefined *)*puVar22;
          }
          puVar33 = &UNK_10198c24b;
          if (puVar25[1] != 0) {
            puVar33 = (undefined *)*puVar25;
          }
          *(undefined **)(puVar28 + -8) = &UNK_100398d77;
          iVar12 = func_0x0001015f0e32(puVar33,puVar24);
          bVar39 = iVar12 == 0;
          goto code_r0x000100398d79;
        }
code_r0x000100398d7b:
        plVar30 = *(longlong **)(puVar28 + 0x68);
        lVar37 = *plVar30;
        puVar28[0x28] = 1;
        *(undefined8 **)(puVar28 + 0x20) = puVar22;
        uVar5 = puVar26[1];
        uVar6 = *puVar26;
        pcVar7 = *(code **)(lVar37 + 0x30);
        *(undefined **)(puVar28 + -8) = &UNK_100398d9d;
        (*pcVar7)(plVar30,uVar6,uVar5,puVar25);
      }
      puVar22 = *(undefined8 **)(puVar26 + 8);
      puVar25 = *(undefined8 **)(puVar26 + 6);
      if (puVar25 == (undefined8 *)0x0) {
        bVar39 = puVar22 == (undefined8 *)0x0;
code_r0x000100398ddc:
        if (!bVar39) goto code_r0x000100398dde;
      }
      else {
        if (puVar22 != (undefined8 *)0x0) {
          puVar24 = &UNK_10198c24b;
          if (puVar22[1] != 0) {
            puVar24 = (undefined *)*puVar22;
          }
          puVar33 = &UNK_10198c24b;
          if (puVar25[1] != 0) {
            puVar33 = (undefined *)*puVar25;
          }
          *(undefined **)(puVar28 + -8) = &UNK_100398dda;
          iVar12 = func_0x0001015f0e32(puVar33,puVar24);
          bVar39 = iVar12 == 0;
          goto code_r0x000100398ddc;
        }
code_r0x000100398dde:
        lVar37 = *plVar30;
        puVar28[0x28] = 0;
        *(undefined8 **)(puVar28 + 0x20) = puVar22;
        uVar5 = puVar26[1];
        uVar6 = *puVar26;
        pcVar7 = *(code **)(lVar37 + 0x30);
        *(undefined **)(puVar28 + -8) = &UNK_100398dfb;
        (*pcVar7)(plVar30,uVar6,uVar5,puVar25);
      }
      lVar31 = lVar31 + 0x28;
      lVar14 = lVar14 + -1;
    } while (lVar14 != 0);
  }
  if (*(longlong *)(puVar28 + 0x38) != 0) {
    *(undefined8 *)(puVar28 + 0x40) = 0;
    *(undefined **)(puVar28 + -8) = &UNK_100398e20;
    func_0x0001003afc60();
    *(undefined8 *)(puVar28 + 0x38) = 0;
    *(undefined8 *)(puVar28 + 0x48) = 0;
  }
  *(undefined **)(puVar28 + -8) = &UNK_100398e45;
  FUN_1015efbac(acStack_1158,0x18,2,FUN_1001bea10);
  *(code **)(puVar28 + 0x20) = FUN_10002a870;
  *(undefined **)(puVar28 + -8) = &UNK_100398e6c;
  FUN_1015efb3c(acStack_1158,0x18,2,&UNK_10002a520);
  piVar16 = (int *)0x0;
  *(undefined8 *)(puVar28 + 0x38) = 0;
  *(undefined8 *)(puVar28 + 0x40) = 0;
  *(undefined8 *)(puVar28 + 0x48) = 0;
  *(undefined8 *)(puVar28 + 0x70) = 0;
  *(undefined8 *)(puVar28 + 0x78) = 0;
  lVar14 = 0;
  *(undefined8 *)(puVar28 + 0x50) = 0;
  do {
    lVar31 = *aplStack_1180[lVar14];
    if ((*(longlong *)(lVar31 + 0x80) != 0) && (*(longlong *)(lVar31 + 0x88) != 0)) {
      uVar5 = *(undefined4 *)(lVar31 + 0x84);
      uVar6 = *(undefined4 *)(lVar31 + 0x88);
      uVar11 = *(undefined4 *)(lVar31 + 0x8c);
      puVar26 = (undefined4 *)(puVar28 + lVar14 * 0x10 + 0x70);
      *puVar26 = *(undefined4 *)(lVar31 + 0x80);
      puVar26[1] = uVar5;
      puVar26[2] = uVar6;
      puVar26[3] = uVar11;
      uVar8 = *(undefined8 *)(puVar28 + lVar14 * 0x10 + 0x78);
      uVar9 = *(undefined8 *)(puVar28 + lVar14 * 0x10 + 0x70);
      *(undefined **)(puVar28 + -8) = &UNK_100398f01;
      extract_user_stkpnts_from_metadata(alStack_1170 + lVar14 * 3 + 3,uVar9,uVar8);
      if ((lVar14 == 0) && (*(undefined **)(puVar28 + 0x48) < puStack_1150)) {
        *(undefined **)(puVar28 + -8) = &UNK_100398f26;
        piVar16 = (int *)qvector_reserve(puVar28 + 0x38,*(undefined8 *)(puVar28 + 0x38),puStack_1150
                                         ,0x18);
        *(int **)(puVar28 + 0x38) = piVar16;
      }
      else {
        piVar16 = *(int **)(puVar28 + 0x38);
      }
      lVar31 = (longlong)*(int *)(acStack_1120 + lVar14 * 0x18 + -0x30);
      if (0 < lVar31) {
        lVar37 = 0;
        do {
          uVar21 = 0;
          lVar38 = alStack_1170[lVar14 * 3 + 3];
          iVar12 = *(int *)(lVar38 + 4 + lVar37);
          iVar13 = *(int *)(lVar38 + lVar37);
          uVar34 = *(ulonglong *)(puVar28 + 0x40);
          if (uVar34 != 0) {
            piVar35 = piVar16;
            do {
              if ((*piVar35 == iVar13) && (piVar35[1] == iVar12)) {
                if (piVar35 != (int *)0x0) goto code_r0x000100398fd7;
                break;
              }
              uVar21 = uVar21 + 1;
              piVar35 = piVar35 + 6;
            } while (uVar21 < uVar34);
          }
          if (*(ulonglong *)(puVar28 + 0x48) < uVar34 + 1) {
            *(undefined **)(puVar28 + -8) = &UNK_100398faa;
            piVar16 = (int *)qvector_reserve(puVar28 + 0x38,piVar16,uVar34 + 1,0x18);
            *(int **)(puVar28 + 0x38) = piVar16;
            uVar34 = *(ulonglong *)(puVar28 + 0x40);
          }
          piVar35 = piVar16 + uVar34 * 6;
          piVar35[0] = -1;
          piVar35[1] = -1;
          piVar35[2] = 0;
          piVar35[3] = 0;
          piVar35[4] = 0;
          piVar35[5] = 0;
          *(longlong *)(puVar28 + 0x40) = *(longlong *)(puVar28 + 0x40) + 1;
          *piVar35 = iVar13;
          piVar35[1] = iVar12;
code_r0x000100398fd7:
          *(longlong *)(piVar35 + lVar14 * 2 + 2) = lVar37 + 8 + lVar38;
          lVar37 = lVar37 + 0x10;
          lVar31 = lVar31 + -1;
          piVar16 = *(int **)(puVar28 + 0x38);
        } while (lVar31 != 0);
        lVar14 = *(longlong *)(puVar28 + 0x50);
      }
    }
    lVar14 = lVar14 + 1;
    *(longlong *)(puVar28 + 0x50) = lVar14;
  } while (lVar14 < 2);
  piVar35 = piVar16 + *(longlong *)(puVar28 + 0x40) * 6;
  lVar14 = ((longlong)piVar35 - (longlong)piVar16) / 6 +
           ((longlong)piVar35 - (longlong)piVar16 >> 0x3f);
  lVar14 = (lVar14 >> 2) - (lVar14 >> 0x3f);
  if (lVar14 < 0x21) {
    *(undefined **)(puVar28 + -8) = &UNK_10039905c;
    FUN_100396240(piVar16,piVar35,puVar28[0x30]);
  }
  else {
    uVar21 = lVar14 - lVar14 / 2;
    uVar34 = 0x7fffffffffffffff;
    if ((longlong)uVar21 < 0x7fffffffffffffff) {
      uVar34 = uVar21;
    }
    if (0xaa < uVar21) {
      if ((uVar34 < 0xaaaaaaaaaaaaaab) && (0 < (longlong)uVar34)) {
        do {
          *(undefined **)(puVar28 + -8) = &UNK_1003990c4;
          puVar19 = (undefined1 *)FUN_1015f0a0c(uVar34 * 0x18,&UNK_101d44ba0);
          if (puVar19 != (undefined1 *)0x0) {
            if (uVar34 < 0xab) goto code_r0x0001003990db;
            puStack_1048 = puVar19;
            goto code_r0x0001003990f6;
          }
          uVar34 = uVar34 >> 1;
        } while (uVar34 != 0);
      }
      puVar19 = (undefined1 *)0x0;
code_r0x0001003990db:
      *(undefined **)(puVar28 + -8) = &UNK_1003990e3;
      func_0x0001015f0a04(puVar19);
      uVar21 = 0xaa;
    }
    uVar34 = uVar21;
    puStack_1048 = auStack_1038;
code_r0x0001003990f6:
    uStack_1040 = uVar34;
    puVar28[0x28] = puVar28[0x30];
    *(ulonglong *)(puVar28 + 0x20) = uVar34;
    *(undefined **)(puVar28 + -8) = &UNK_100399119;
    FUN_100396630(piVar16,piVar35,lVar14);
    if (0xaa < uStack_1040) {
      *(undefined **)(puVar28 + -8) = &UNK_100399133;
      func_0x0001015f0a04(puStack_1048);
    }
  }
  piVar16 = (int *)0x0;
  lVar14 = *(longlong *)(puVar28 + 0x40);
  lVar31 = *(longlong *)(puVar28 + 0x38);
  if (lVar14 != 0) {
    plVar30 = *(longlong **)(puVar28 + 0x68);
    piVar35 = piVar16;
    do {
      piVar17 = *(int **)(lVar31 + 0x10 + (longlong)piVar35);
      piVar36 = *(int **)(lVar31 + 8 + (longlong)piVar35);
      if (piVar36 == (int *)0x0) {
        bVar39 = piVar17 == (int *)0x0;
code_r0x00010039918a:
        if (!bVar39) goto code_r0x00010039918c;
      }
      else {
        if (piVar17 != (int *)0x0) {
          bVar39 = *piVar36 == *piVar17;
          goto code_r0x00010039918a;
        }
code_r0x00010039918c:
        lVar37 = *plVar30;
        *(int **)(puVar28 + 0x20) = piVar17;
        uVar5 = *(undefined4 *)(lVar31 + 4 + (longlong)piVar35);
        uVar6 = *(undefined4 *)(lVar31 + (longlong)piVar35);
        pcVar7 = *(code **)(lVar37 + 0x38);
        *(undefined **)(puVar28 + -8) = &UNK_1003991a2;
        (*pcVar7)(plVar30,uVar6,uVar5);
        lVar31 = *(longlong *)(puVar28 + 0x38);
      }
      piVar35 = piVar35 + 6;
      lVar14 = lVar14 + -1;
    } while (lVar14 != 0);
  }
  if (lVar31 != 0) {
    *(undefined8 *)(puVar28 + 0x40) = 0;
    *(undefined **)(puVar28 + -8) = &UNK_1003991c3;
    func_0x0001003afc60(lVar31);
    *(undefined8 *)(puVar28 + 0x38) = 0;
    *(undefined8 *)(puVar28 + 0x48) = 0;
  }
  *(undefined **)(puVar28 + -8) = &UNK_1003991e8;
  FUN_1015efbac(acStack_1158,0x18,2,FUN_10002a870);
  *(undefined **)(puVar28 + 0x20) = &UNK_10037d640;
  *(undefined **)(puVar28 + -8) = &UNK_10039920f;
  FUN_1015efb3c(acStack_1158,0x30,2,FUN_100396b90);
  *(undefined8 *)(puVar28 + 0x38) = 0;
  *(undefined8 *)(puVar28 + 0x40) = 0;
  *(undefined8 *)(puVar28 + 0x48) = 0;
  *(undefined8 *)(puVar28 + 0x70) = 0;
  *(undefined8 *)(puVar28 + 0x78) = 0;
  piVar35 = piVar16;
  do {
    lVar14 = *aplStack_1180[(longlong)piVar35];
    if ((*(longlong *)(lVar14 + 0x90) != 0) && (*(longlong *)(lVar14 + 0x98) != 0)) {
      uVar5 = *(undefined4 *)(lVar14 + 0x94);
      uVar6 = *(undefined4 *)(lVar14 + 0x98);
      uVar11 = *(undefined4 *)(lVar14 + 0x9c);
      puVar26 = (undefined4 *)(puVar28 + (longlong)piVar35 * 0x10 + 0x70);
      *puVar26 = *(undefined4 *)(lVar14 + 0x90);
      puVar26[1] = uVar5;
      puVar26[2] = uVar6;
      puVar26[3] = uVar11;
      uVar8 = *(undefined8 *)(puVar28 + (longlong)piVar35 * 0x10 + 0x78);
      uVar9 = *(undefined8 *)(puVar28 + (longlong)piVar35 * 0x10 + 0x70);
      *(undefined **)(puVar28 + -8) = &UNK_100399294;
      extract_frame_desc_from_metadata(alStack_1170 + (longlong)piVar35 * 6 + 3,uVar9,uVar8);
      if ((piVar35 == (int *)0x0) && (*(undefined **)(puVar28 + 0x48) < puStack_1138)) {
        *(undefined **)(puVar28 + -8) = &UNK_1003992ba;
        piVar16 = (int *)qvector_reserve(puVar28 + 0x38,*(undefined8 *)(puVar28 + 0x38),puStack_1138
                                         ,0x18);
        *(int **)(puVar28 + 0x38) = piVar16;
      }
      else {
        piVar16 = *(int **)(puVar28 + 0x38);
      }
      lVar14 = (longlong)*(int *)(acStack_1120 + (longlong)piVar35 * 0x30 + -0x18);
      if (0 < lVar14) {
        lVar31 = 0;
        do {
          uVar21 = 0;
          lVar37 = *(longlong *)(acStack_1120 + (longlong)piVar35 * 0x30 + -0x20);
          iVar12 = *(int *)(lVar37 + lVar31 + 0x78);
          uVar34 = *(ulonglong *)(puVar28 + 0x40);
          if (uVar34 != 0) {
            piVar17 = piVar16;
            do {
              if ((*piVar17 == 0) && (piVar17[1] == iVar12)) {
                if (piVar17 != (int *)0x0) goto code_r0x000100399376;
                break;
              }
              uVar21 = uVar21 + 1;
              piVar17 = piVar17 + 6;
            } while (uVar21 < uVar34);
          }
          if (*(ulonglong *)(puVar28 + 0x48) < uVar34 + 1) {
            *(undefined **)(puVar28 + -8) = &UNK_100399343;
            piVar16 = (int *)qvector_reserve(puVar28 + 0x38,piVar16,uVar34 + 1,0x18);
            *(int **)(puVar28 + 0x38) = piVar16;
            uVar34 = *(ulonglong *)(puVar28 + 0x40);
          }
          piVar17 = piVar16 + uVar34 * 6;
          piVar17[0] = -1;
          piVar17[1] = -1;
          piVar17[2] = 0;
          piVar17[3] = 0;
          piVar17[4] = 0;
          piVar17[5] = 0;
          *(longlong *)(puVar28 + 0x40) = *(longlong *)(puVar28 + 0x40) + 1;
          *piVar17 = 0;
          piVar17[1] = iVar12;
code_r0x000100399376:
          *(longlong *)(piVar17 + (longlong)piVar35 * 2 + 2) = lVar37 + lVar31;
          lVar31 = lVar31 + 0x1a0;
          lVar14 = lVar14 + -1;
          piVar16 = *(int **)(puVar28 + 0x38);
        } while (lVar14 != 0);
      }
    }
    piVar35 = (int *)((longlong)piVar35 + 1);
  } while ((longlong)piVar35 < 2);
  piVar35 = piVar16 + *(longlong *)(puVar28 + 0x40) * 6;
  lVar14 = ((longlong)piVar35 - (longlong)piVar16) / 6 +
           ((longlong)piVar35 - (longlong)piVar16 >> 0x3f);
  lVar14 = (lVar14 >> 2) - (lVar14 >> 0x3f);
  if (lVar14 < 0x21) {
    *(undefined **)(puVar28 + -8) = &UNK_1003993e6;
    FUN_100396240(piVar16,piVar35,puVar28[0x30]);
  }
  else {
    uVar21 = lVar14 - lVar14 / 2;
    uVar34 = 0x7fffffffffffffff;
    if ((longlong)uVar21 < 0x7fffffffffffffff) {
      uVar34 = uVar21;
    }
    if (0xaa < uVar21) {
      if ((uVar34 < 0xaaaaaaaaaaaaaab) && (0 < (longlong)uVar34)) {
        do {
          *(undefined **)(puVar28 + -8) = &UNK_100399454;
          puVar19 = (undefined1 *)FUN_1015f0a0c(uVar34 * 0x18,&UNK_101d44ba0);
          if (puVar19 != (undefined1 *)0x0) {
            if (uVar34 < 0xab) goto code_r0x00010039946b;
            puStack_1048 = puVar19;
            goto code_r0x000100399486;
          }
          uVar34 = uVar34 >> 1;
        } while (uVar34 != 0);
      }
      puVar19 = (undefined1 *)0x0;
code_r0x00010039946b:
      *(undefined **)(puVar28 + -8) = &UNK_100399473;
      func_0x0001015f0a04(puVar19);
      uVar21 = 0xaa;
    }
    uVar34 = uVar21;
    puStack_1048 = auStack_1038;
code_r0x000100399486:
    uStack_1040 = uVar34;
    puVar28[0x28] = puVar28[0x30];
    *(ulonglong *)(puVar28 + 0x20) = uVar34;
    *(undefined **)(puVar28 + -8) = &UNK_1003994a9;
    FUN_100396630(piVar16,piVar35,lVar14);
    if (0xaa < uStack_1040) {
      *(undefined **)(puVar28 + -8) = &UNK_1003994c3;
      func_0x0001015f0a04(puStack_1048);
    }
  }
  piVar16 = (int *)0x0;
  lVar14 = *(longlong *)(puVar28 + 0x40);
  lVar31 = *(longlong *)(puVar28 + 0x38);
  if (lVar14 != 0) {
    piVar35 = piVar16;
    do {
      uVar8 = *(undefined8 *)(lVar31 + 0x10 + (longlong)piVar35);
      uVar9 = *(undefined8 *)(lVar31 + 8 + (longlong)piVar35);
      *(undefined **)(puVar28 + -8) = &UNK_1003994f5;
      iVar12 = FUN_100396c20(uVar9,uVar8);
      if (iVar12 != 0) {
        uVar5 = *(undefined4 *)(lVar31 + 4 + (longlong)piVar35);
        pcVar7 = *(code **)(**(longlong **)(puVar28 + 0x68) + 0x40);
        *(undefined **)(puVar28 + -8) = &UNK_10039950e;
        (*pcVar7)(*(longlong **)(puVar28 + 0x68),uVar5,uVar9,uVar8);
        lVar31 = *(longlong *)(puVar28 + 0x38);
      }
      piVar35 = piVar35 + 6;
      lVar14 = lVar14 + -1;
    } while (lVar14 != 0);
  }
  if (lVar31 != 0) {
    *(undefined8 *)(puVar28 + 0x40) = 0;
    *(undefined **)(puVar28 + -8) = &UNK_10039952f;
    func_0x0001003afc60(lVar31);
    *(undefined8 *)(puVar28 + 0x38) = 0;
    *(undefined8 *)(puVar28 + 0x48) = 0;
  }
  *(undefined **)(puVar28 + -8) = &UNK_100399554;
  FUN_1015efbac(acStack_1158,0x30,2,&UNK_10037d640);
  *(code **)(puVar28 + 0x20) = FUN_10002a870;
  *(undefined **)(puVar28 + -8) = &UNK_10039957e;
  FUN_1015efb3c(alStack_1080,0x18,2,&UNK_10002a520);
  *(undefined8 *)(puVar28 + 0x38) = 0;
  *(undefined8 *)(puVar28 + 0x40) = 0;
  *(undefined8 *)(puVar28 + 0x48) = 0;
  *(undefined8 *)(puVar28 + 0x70) = 0;
  *(undefined8 *)(puVar28 + 0x78) = 0;
  *(undefined4 *)(puVar28 + 0x58) = 0;
  *(undefined8 *)(puVar28 + 0x50) = 0;
  puVar22 = (undefined8 *)(puVar28 + 0x70);
  *(undefined8 **)(puVar28 + 0x60) = puVar22;
  plVar30 = alStack_1080;
  piVar35 = piVar16;
  piVar36 = piVar16;
  piVar17 = piVar16;
  do {
    iVar12 = (int)piVar36;
    plVar10 = *(longlong **)((longlong)aplStack_1180 + (longlong)piVar16);
    lVar14 = *plVar10;
    if ((*(longlong *)(lVar14 + 0xa0) != 0) && (*(longlong *)(lVar14 + 0xa8) != 0)) {
      uVar5 = *(undefined4 *)(lVar14 + 0xa4);
      uVar6 = *(undefined4 *)(lVar14 + 0xa8);
      uVar11 = *(undefined4 *)(lVar14 + 0xac);
      *(undefined4 *)puVar22 = *(undefined4 *)(lVar14 + 0xa0);
      *(undefined4 *)((longlong)puVar22 + 4) = uVar5;
      *(undefined4 *)(puVar22 + 1) = uVar6;
      *(undefined4 *)((longlong)puVar22 + 0xc) = uVar11;
      uVar8 = puVar22[1];
      uVar9 = *puVar22;
      *(undefined **)(puVar28 + -8) = &UNK_100399605;
      extract_insn_opreprs_from_metadata(plVar30,uVar9,uVar8);
      piVar35 = *(int **)(puVar28 + 0x40);
      piVar17 = *(int **)(puVar28 + 0x38);
      puVar22 = *(undefined8 **)(puVar28 + 0x60);
    }
    lVar14 = *plVar10;
    if ((*(longlong *)(lVar14 + 0xb0) != 0) && (*(longlong *)(lVar14 + 0xb8) != 0)) {
      uVar5 = *(undefined4 *)(lVar14 + 0xb4);
      uVar6 = *(undefined4 *)(lVar14 + 0xb8);
      uVar11 = *(undefined4 *)(lVar14 + 0xbc);
      *(undefined4 *)puVar22 = *(undefined4 *)(lVar14 + 0xb0);
      *(undefined4 *)((longlong)puVar22 + 4) = uVar5;
      *(undefined4 *)(puVar22 + 1) = uVar6;
      *(undefined4 *)((longlong)puVar22 + 0xc) = uVar11;
      uVar8 = puVar22[1];
      uVar9 = *puVar22;
      *(undefined **)(puVar28 + -8) = &UNK_100399644;
      extract_insn_opreprs_from_metadata_ex(plVar30,uVar9,uVar8);
      piVar35 = *(int **)(puVar28 + 0x40);
      piVar17 = *(int **)(puVar28 + 0x38);
    }
    if ((iVar12 == 0) && (uVar34 = plVar30[1], *(ulonglong *)(puVar28 + 0x48) < uVar34)) {
      *(undefined **)(puVar28 + -8) = &UNK_100399670;
      piVar17 = (int *)qvector_reserve(puVar28 + 0x38,piVar17,uVar34,0x18);
      *(int **)(puVar28 + 0x38) = piVar17;
      piVar35 = *(int **)(puVar28 + 0x40);
    }
    lVar14 = (longlong)(int)plVar30[1];
    if (0 < lVar14) {
      lVar31 = 0;
      do {
        piVar16 = (int *)0x0;
        piVar36 = (int *)(*plVar30 + lVar31);
        iVar12 = piVar36[1];
        iVar13 = *piVar36;
        if (piVar35 != (int *)0x0) {
          piVar18 = piVar17;
          do {
            if ((*piVar18 == iVar13) && (piVar18[1] == iVar12)) {
              if (piVar18 != (int *)0x0) goto code_r0x000100399729;
              break;
            }
            piVar16 = (int *)((longlong)piVar16 + 1);
            piVar18 = piVar18 + 6;
          } while (piVar16 < piVar35);
        }
        if (*(ulonglong *)(puVar28 + 0x48) < (longlong)piVar35 + 1U) {
          *(undefined **)(puVar28 + -8) = &UNK_1003996fc;
          piVar17 = (int *)qvector_reserve(puVar28 + 0x38,piVar17,(longlong)piVar35 + 1U,0x18);
          *(int **)(puVar28 + 0x38) = piVar17;
          piVar35 = *(int **)(puVar28 + 0x40);
        }
        piVar18 = piVar17 + (longlong)piVar35 * 6;
        piVar18[0] = -1;
        piVar18[1] = -1;
        piVar18[2] = 0;
        piVar18[3] = 0;
        piVar18[4] = 0;
        piVar18[5] = 0;
        *(longlong *)(puVar28 + 0x40) = *(longlong *)(puVar28 + 0x40) + 1;
        *piVar18 = iVar13;
        piVar18[1] = iVar12;
code_r0x000100399729:
        *(int **)((longlong)piVar18 + *(longlong *)(puVar28 + 0x50) + 8) = piVar36;
        lVar31 = lVar31 + 0x890;
        lVar14 = lVar14 + -1;
        piVar35 = *(int **)(puVar28 + 0x40);
        piVar17 = *(int **)(puVar28 + 0x38);
      } while (lVar14 != 0);
      iVar12 = *(int *)(puVar28 + 0x58);
    }
    uVar29 = iVar12 + 1;
    piVar36 = (int *)(ulonglong)uVar29;
    *(uint *)(puVar28 + 0x58) = uVar29;
    plVar30 = plVar30 + 3;
    puVar22 = (undefined8 *)(*(longlong *)(puVar28 + 0x60) + 0x10);
    *(undefined8 **)(puVar28 + 0x60) = puVar22;
    piVar16 = (int *)(*(longlong *)(puVar28 + 0x50) + 8);
    *(int **)(puVar28 + 0x50) = piVar16;
  } while ((int)uVar29 < 2);
  piVar16 = piVar17 + (longlong)piVar35 * 6;
  lVar14 = ((longlong)piVar16 - (longlong)piVar17) / 6 +
           ((longlong)piVar16 - (longlong)piVar17 >> 0x3f);
  lVar14 = (lVar14 >> 2) - (lVar14 >> 0x3f);
  if (lVar14 < 0x21) {
    *(undefined **)(puVar28 + -8) = &UNK_1003997c7;
    FUN_100396240(piVar17,piVar16,puVar28[0x30]);
  }
  else {
    uVar21 = lVar14 - lVar14 / 2;
    uVar34 = 0x7fffffffffffffff;
    if ((longlong)uVar21 < 0x7fffffffffffffff) {
      uVar34 = uVar21;
    }
    if (0xaa < uVar21) {
      if ((uVar34 < 0xaaaaaaaaaaaaaab) && (0 < (longlong)uVar34)) {
        do {
          *(undefined **)(puVar28 + -8) = &UNK_100399834;
          puVar19 = (undefined1 *)FUN_1015f0a0c(uVar34 * 0x18,&UNK_101d44ba0);
          if (puVar19 != (undefined1 *)0x0) {
            if (uVar34 < 0xab) goto code_r0x00010039984b;
            puStack_1048 = puVar19;
            goto code_r0x000100399866;
          }
          uVar34 = uVar34 >> 1;
        } while (uVar34 != 0);
      }
      puVar19 = (undefined1 *)0x0;
code_r0x00010039984b:
      *(undefined **)(puVar28 + -8) = &UNK_100399853;
      func_0x0001015f0a04(puVar19);
      uVar21 = 0xaa;
    }
    uVar34 = uVar21;
    puStack_1048 = auStack_1038;
code_r0x000100399866:
    uStack_1040 = uVar34;
    puVar28[0x28] = puVar28[0x30];
    *(ulonglong *)(puVar28 + 0x20) = uVar34;
    *(undefined **)(puVar28 + -8) = &UNK_100399889;
    FUN_100396630(piVar17,piVar16,lVar14);
    if (0xaa < uStack_1040) {
      *(undefined **)(puVar28 + -8) = &UNK_1003998a3;
      func_0x0001015f0a04(puStack_1048);
    }
  }
  uVar34 = 0;
  lVar14 = *(longlong *)(puVar28 + 0x40);
  lVar31 = *(longlong *)(puVar28 + 0x38);
  if (lVar14 != 0) {
    uVar21 = uVar34;
    do {
      lVar37 = *(longlong *)(lVar31 + 0x10 + uVar21);
      lVar38 = *(longlong *)(lVar31 + 8 + uVar21);
      if (lVar38 == 0) {
        bVar39 = lVar37 == 0;
code_r0x000100399935:
        if (!bVar39) goto code_r0x000100399937;
      }
      else {
        if (lVar37 != 0) {
          uVar20 = uVar34;
          uVar27 = uVar34;
          do {
            if ((int)uVar20 != 0) goto code_r0x000100399937;
            *(int *)(puVar28 + 0x20) = (int)uVar27;
            uVar8 = *(undefined8 *)(lVar37 + 8);
            uVar9 = *(undefined8 *)(lVar38 + 8);
            *(undefined **)(puVar28 + -8) = &UNK_10039992c;
            uVar20 = FUN_100396db0(uVar27 * 0x110 + 0x10 + lVar38,uVar27 * 0x110 + 0x10 + lVar37,
                                   uVar9,uVar8);
            uVar29 = (int)uVar27 + 1;
            uVar27 = (ulonglong)uVar29;
          } while ((int)uVar29 < 8);
          bVar39 = (int)uVar20 == 0;
          goto code_r0x000100399935;
        }
code_r0x000100399937:
        pcVar7 = *(code **)(**(longlong **)(puVar28 + 0x68) + 0x48);
        *(longlong *)(puVar28 + 0x20) = lVar37;
        uVar5 = *(undefined4 *)(lVar31 + 4 + uVar21);
        uVar6 = *(undefined4 *)(lVar31 + uVar21);
        *(undefined **)(puVar28 + -8) = &UNK_100399957;
        (*pcVar7)(*(longlong **)(puVar28 + 0x68),uVar6,uVar5,lVar38);
        lVar31 = *(longlong *)(puVar28 + 0x38);
      }
      uVar21 = uVar21 + 0x18;
      lVar14 = lVar14 + -1;
    } while (lVar14 != 0);
  }
  if (lVar31 != 0) {
    *(undefined8 *)(puVar28 + 0x40) = 0;
    *(undefined **)(puVar28 + -8) = &UNK_10039997c;
    func_0x0001003afc60(lVar31);
    *(undefined8 *)(puVar28 + 0x38) = 0;
    *(undefined8 *)(puVar28 + 0x48) = 0;
  }
  *(undefined **)(puVar28 + -8) = &UNK_1003999a4;
  FUN_1015efbac(alStack_1080,0x18,2,FUN_10002a870);
  if (alStack_1170[0] != 0) {
    alStack_1170[1] = 0;
    *(undefined **)(puVar28 + -8) = &UNK_1003999b7;
    func_0x0001003afc60();
    alStack_1170[0] = 0;
    alStack_1170[2] = 0;
  }
  if (alStack_10e8[0] != 0) {
    alStack_10e8[1] = 0;
    *(undefined **)(puVar28 + -8) = &UNK_1003999d1;
    func_0x0001003afc60();
  }
  *(undefined **)(puVar28 + -8) = &UNK_1003999e3;
  FUN_1015efaf0(uStack_48 ^ (ulonglong)puVar28);
  return;
}

