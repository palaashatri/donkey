// requested: reg_value_info_vals_union
// resolved: reg_value_info_vals_union @ 101604690


ulonglong reg_value_info_vals_union(longlong *param_1,longlong *param_2)

{
  ulonglong *puVar1;
  ulonglong *puVar2;
  undefined4 *puVar3;
  ulonglong *puVar4;
  ulonglong uVar5;
  ulonglong *puVar6;
  code *pcVar7;
  undefined4 uVar8;
  undefined4 uVar9;
  ulonglong uVar10;
  ulonglong uVar11;
  longlong lVar12;
  ulonglong uVar13;
  longlong lVar14;
  longlong lVar15;
  ulonglong *puVar16;
  longlong lVar17;
  uint uVar18;
  ulonglong *puVar19;
  ulonglong *puVar20;
  ulonglong *puStack_98;
  ulonglong *puStack_90;
  longlong lStack_68;
  longlong lStack_60;
  ulonglong uStack_58;
  
  puVar6 = (ulonglong *)*param_1;
  puVar1 = puVar6 + param_1[1] * 3;
  puVar20 = (ulonglong *)*param_2;
  puVar2 = puVar20 + param_2[1] * 3;
  uVar18 = 0;
  puStack_98 = (ulonglong *)0x0;
  puStack_90 = (ulonglong *)0x0;
  lVar12 = 0;
  lStack_68 = 0;
  lVar17 = 0;
  lStack_60 = 0;
  uVar13 = 0;
  uStack_58 = 0;
                    /* 0x1604690  1538  reg_value_info_vals_union */
  puVar19 = puVar6;
  if (puVar6 != puVar1) {
    do {
      if (puVar20 == puVar2) goto code_r0x000101603927;
      if (puStack_98 == (ulonglong *)0x0) {
        puStack_98 = puVar19;
      }
      else if (puStack_98 != puVar19) {
        if ((puVar19[1] <= puStack_98[1]) &&
           ((puVar19[1] < puStack_98[1] || (*puVar19 <= *puStack_98)))) {
          if (under_debugger == '\0') {
            interr(0xb5b);
            pcVar7 = (code *)swi(3);
            uVar13 = (*pcVar7)();
            return uVar13;
          }
          pcVar7 = (code *)swi(3);
          uVar13 = (*pcVar7)();
          return uVar13;
        }
      }
      if (puStack_90 == (ulonglong *)0x0) {
        puStack_90 = puVar20;
      }
      else if (puStack_90 != puVar20) {
        if ((puVar20[1] <= puStack_90[1]) &&
           ((puVar20[1] < puStack_90[1] || (*puVar20 <= *puStack_90)))) {
          if (under_debugger == '\0') {
            interr(0xb5c);
            pcVar7 = (code *)swi(3);
            uVar13 = (*pcVar7)();
            return uVar13;
          }
          pcVar7 = (code *)swi(3);
          uVar13 = (*pcVar7)();
          return uVar13;
        }
      }
      if ((puVar20[1] < puVar19[1]) || ((puVar20[1] <= puVar19[1] && (*puVar20 < *puVar19)))) {
        if (uVar18 < 2) {
          lVar14 = ((longlong)puVar19 - (longlong)puVar6) / 6 +
                   ((longlong)puVar19 - (longlong)puVar6 >> 0x3f);
          lVar14 = (lVar14 >> 2) - (lVar14 >> 0x3f);
          uVar5 = ((lVar14 * 0x18 - (longlong)puVar20) + (longlong)puVar2) / 0x18;
          if (uVar13 < uVar5) {
            lVar12 = qvector_reserve(&lStack_68,lVar12,uVar5,0x18);
            uVar13 = uStack_58;
            lVar17 = lStack_60;
            lStack_68 = lVar12;
          }
          if (lVar14 != 0) {
            lVar15 = (lVar17 * 0x18) / 6 + (lVar17 * 0x18 >> 0x3f);
            if (uVar13 < (ulonglong)(lVar14 + lVar17)) {
              lVar12 = qvector_reserve(&lStack_68,lVar12,lVar14 + lVar17,0x18);
              lVar17 = lStack_60;
              lStack_68 = lVar12;
            }
            puVar4 = (ulonglong *)(lVar12 + ((lVar15 >> 2) - (lVar15 >> 0x3f)) * 0x18);
            func_0x0001015f0dc6(puVar4 + lVar14 * 3,puVar4,
                                (((lVar17 * 0x18 - (longlong)puVar4) + lVar12) / 0x18) * 0x18);
            for (puVar16 = puVar6; puVar16 != puVar19; puVar16 = puVar16 + 3) {
              uVar13 = puVar16[1];
              *puVar4 = *puVar16;
              puVar4[1] = uVar13;
              puVar4[2] = puVar16[2];
              puVar4 = puVar4 + 3;
            }
            lVar17 = lStack_60 + lVar14;
            uVar13 = uStack_58;
            lVar12 = lStack_68;
            lStack_60 = lVar17;
          }
          uVar18 = (uVar18 != 0) + 2;
        }
        uVar10 = *puVar20;
        uVar8 = *(undefined4 *)((longlong)puVar20 + 4);
        uVar11 = puVar20[1];
        uVar9 = *(undefined4 *)((longlong)puVar20 + 0xc);
        uVar5 = puVar20[2];
        if (uVar13 < lVar17 + 1U) {
          lVar12 = qvector_reserve(&lStack_68,lVar12,lVar17 + 1U,0x18);
          lVar17 = lStack_60;
          lStack_68 = lVar12;
        }
        puVar3 = (undefined4 *)(lVar12 + lVar17 * 0x18);
        *puVar3 = (int)uVar10;
        puVar3[1] = uVar8;
        puVar3[2] = (int)uVar11;
        puVar3[3] = uVar9;
        *(ulonglong *)(lVar12 + 0x10 + lVar17 * 0x18) = uVar5;
        lVar17 = lStack_60 + 1;
        puVar20 = puVar20 + 3;
        uVar13 = uStack_58;
        lVar12 = lStack_68;
        lStack_60 = lVar17;
      }
      else {
        if (uVar18 - 2 < 2) {
          uVar10 = *puVar19;
          uVar8 = *(undefined4 *)((longlong)puVar19 + 4);
          uVar11 = puVar19[1];
          uVar9 = *(undefined4 *)((longlong)puVar19 + 0xc);
          uVar5 = puVar19[2];
          if (uVar13 < lVar17 + 1U) {
            lVar12 = qvector_reserve(&lStack_68,lVar12,lVar17 + 1U,0x18);
            lVar17 = lStack_60;
            lStack_68 = lVar12;
          }
          puVar3 = (undefined4 *)(lVar12 + lVar17 * 0x18);
          *puVar3 = (int)uVar10;
          puVar3[1] = uVar8;
          puVar3[2] = (int)uVar11;
          puVar3[3] = uVar9;
          *(ulonglong *)(lVar12 + 0x10 + lVar17 * 0x18) = uVar5;
          lVar17 = lStack_60 + 1;
          uVar13 = uStack_58;
          lVar12 = lStack_68;
          lStack_60 = lVar17;
        }
        if ((puVar19[1] < puVar20[1]) || ((puVar19[1] <= puVar20[1] && (*puVar19 < *puVar20)))) {
          if (uVar18 == 0) {
            uVar18 = 1;
            puVar19 = puVar19 + 3;
          }
          else {
            if (uVar18 == 2) {
              uVar18 = 3;
            }
            puVar19 = puVar19 + 3;
          }
        }
        else {
          puVar20 = puVar20 + 3;
          puVar19 = puVar19 + 3;
        }
      }
    } while (puVar19 != puVar1);
  }
  if (puVar20 == puVar2) {
code_r0x000101603927:
    if (puVar19 == puVar1) goto code_r0x0001016038c9;
    if (uVar18 - 2 < 2) {
      FUN_1015fafb0(&lStack_68,lVar12 + lVar17 * 0x18,puVar19,puVar1);
      uVar13 = uStack_58;
      lVar17 = lStack_60;
      lVar12 = lStack_68;
    }
    if (uVar18 == 0) {
      uVar18 = 1;
      goto code_r0x000101603966;
    }
    if (uVar18 != 2) goto code_r0x0001016038cf;
    uVar18 = 3;
  }
  else {
    if (uVar18 < 2) {
      uVar5 = (((((longlong)puVar19 - (longlong)puVar6) / 0x18) * 0x18 - (longlong)puVar20) +
              (longlong)puVar2) / 0x18;
      if (uVar13 < uVar5) {
        lVar12 = qvector_reserve(&lStack_68,lVar12,uVar5,0x18);
        lVar17 = lStack_60;
        lStack_68 = lVar12;
      }
      FUN_1015fafb0(&lStack_68,lVar12 + lVar17 * 0x18,puVar6,puVar19);
      uVar18 = (uVar18 != 0) + 2;
      lVar17 = lStack_60;
      lVar12 = lStack_68;
    }
    FUN_1015fafb0(&lStack_68,lVar12 + lVar17 * 0x18,puVar20,puVar2);
    uVar13 = uStack_58;
    lVar17 = lStack_60;
    lVar12 = lStack_68;
code_r0x0001016038c9:
    if (uVar18 != 2) {
code_r0x0001016038cf:
      if (uVar18 != 3) goto code_r0x000101603966;
    }
  }
  if (lVar17 == 0) {
    if (under_debugger == '\0') {
      interr(0xb5d);
      pcVar7 = (code *)swi(3);
      uVar13 = (*pcVar7)();
      return uVar13;
    }
    pcVar7 = (code *)swi(3);
    uVar13 = (*pcVar7)();
    return uVar13;
  }
  lStack_68 = 0;
  lStack_60 = 0;
  uStack_58 = 0;
  if (*param_1 != 0) {
    param_1[1] = 0;
    qfree();
    param_1[2] = 0;
  }
  *param_1 = lVar12;
  param_1[1] = lVar17;
  param_1[2] = uVar13;
  lVar12 = lStack_68;
code_r0x000101603966:
  if (lVar12 != 0) {
    lStack_60 = 0;
    qfree(lVar12);
  }
  return (ulonglong)uVar18;
}

