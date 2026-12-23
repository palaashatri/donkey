// requested: add_tryblk
// resolved: add_tryblk @ 1002acba0


ulonglong add_tryblk(longlong *param_1)

{
  ulonglong *puVar1;
  ulonglong *puVar2;
  longlong *plVar3;
  ulonglong uVar4;
  char cVar5;
  byte bVar6;
  uint uVar7;
  ulonglong uVar8;
  ulonglong uVar9;
  longlong *plVar10;
  undefined8 uVar11;
  longlong *plVar12;
  longlong *plVar13;
  longlong lVar14;
  longlong lVar15;
  byte bVar16;
  longlong lVar17;
  longlong *plVar18;
  ulonglong *puVar19;
  ulonglong uVar20;
  ulonglong *puVar21;
  ulonglong uVar22;
  ulonglong uStack_68;
  ulonglong uStack_60;
  longlong *plStack_58;
  longlong lStack_50;
  undefined8 uStack_48;
  longlong *plStack_40;
  longlong lStack_38;
  undefined8 uStack_30;
  
                    /* 0x2acba0  32  add_tryblk */
  plVar3 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  plVar13 = *(longlong **)(*plVar3 + 0x710);
  uVar8 = FUN_1002ac870(param_1);
  if ((int)uVar8 != 0) {
    return uVar8;
  }
  puVar1 = (ulonglong *)*param_1;
  uVar8 = *puVar1;
  if ((uVar8 != 0xffffffffffffffff) && ((*(byte *)(plVar3[2] + 0xc) & 8) != 0)) {
    uVar8 = uVar8 & 0xfffffffffffffffe;
  }
  cVar5 = FUN_100070980(plVar3,uVar8);
  if (cVar5 == '\0') {
    return 1;
  }
  uStack_60 = puVar1[1];
  uVar22 = (ulonglong)((*(byte *)(plVar3[2] + 0xc) & 8) != 0) + 1 + uVar8;
  if (uVar22 < uStack_60) {
    plStack_40 = (longlong *)0x0;
    lStack_38 = 0;
    uStack_30 = 0;
    uStack_68 = uVar22;
    uVar9 = FUN_1002a9f60(plVar3,&plStack_40,&uStack_68);
    uVar20 = 0;
    if (uVar9 != 0) {
      plVar10 = plStack_40;
      do {
        if (puVar1[1] < *(ulonglong *)(*plVar10 + 8)) {
          if (plStack_40 != (longlong *)0x0) {
            if (lStack_38 != 0) {
              lVar17 = 0;
              lVar14 = lStack_38;
              do {
                plVar13 = (longlong *)(lVar17 + (longlong)plStack_40);
                FUN_100247430(plVar13);
                if (*plVar13 != 0) {
                  plVar13[1] = 0;
                  func_0x0001003afc60();
                  *plVar13 = 0;
                  plVar13[2] = 0;
                }
                lVar17 = lVar17 + 0x68;
                lVar14 = lVar14 + -1;
              } while (lVar14 != 0);
            }
            lStack_38 = 0;
            func_0x0001003afc60(plStack_40);
          }
          return 7;
        }
        uVar20 = uVar20 + 1;
        plVar10 = plVar10 + 0xd;
      } while (uVar20 < uVar9);
    }
    if (plStack_40 != (longlong *)0x0) {
      if (lStack_38 != 0) {
        lVar17 = 0;
        lVar14 = lStack_38;
        do {
          plVar10 = (longlong *)(lVar17 + (longlong)plStack_40);
          FUN_100247430(plVar10);
          if (*plVar10 != 0) {
            plVar10[1] = 0;
            func_0x0001003afc60();
            *plVar10 = 0;
            plVar10[2] = 0;
          }
          lVar17 = lVar17 + 0x68;
          lVar14 = lVar14 + -1;
        } while (lVar14 != 0);
      }
      lStack_38 = 0;
      func_0x0001003afc60(plStack_40);
    }
  }
  plStack_58 = (longlong *)0x0;
  lStack_50 = 0;
  uStack_48 = 0;
  uStack_68 = uVar8;
  uStack_60 = uVar22;
  lVar14 = FUN_1002a9f60(plVar3,&plStack_58,&uStack_68);
  if ((((*(char *)((longlong)param_1 + 0x61) == '\x02') && (lVar14 != 0)) && (param_1[1] != 0)) &&
     (param_1[4] != 0)) {
    if (-1 < (int)lStack_50 + -1) {
      lVar17 = (longlong)((int)lStack_50 + -1);
      plVar10 = plStack_58 + lVar17 * 0xd;
code_r0x0001002a6fb0:
      if (*(char *)((longlong)plVar10 + 0x61) != '\x02') goto code_r0x0001002a6fcf;
      uVar8 = *(ulonglong *)*plVar10;
      uVar22 = *(ulonglong *)*param_1;
      if (((uVar8 < uVar22) || (uVar22 < uVar8)) ||
         ((uVar8 = ((ulonglong *)*plVar10)[1], uVar22 = ((ulonglong *)*param_1)[1], uVar8 < uVar22
          || (uVar22 < uVar8)))) goto code_r0x0001002a6fcf;
      lVar17 = param_1[3];
      lVar15 = param_1[4] * 0x38 + lVar17;
      bVar16 = 0;
      for (; lVar17 != lVar15; lVar17 = lVar17 + 0x38) {
        bVar6 = FUN_1002a6920(plVar10 + 3,lVar17);
        bVar16 = bVar16 | bVar6;
      }
      if (bVar16 == 0) {
        uVar8 = 0;
        goto code_r0x0001002a7303;
      }
      goto code_r0x0001002a703b;
    }
  }
code_r0x0001002a6fd9:
  FUN_1002ab550(&plStack_58,param_1);
  lVar14 = lVar14 + 1;
code_r0x0001002a703b:
  if (lVar14 != 0) {
    uVar11 = get_ph();
    FUN_1002a55d0(plStack_58,plStack_58 + lStack_50 * 0xd,
                  ((longlong)(plStack_58 + lStack_50 * 0xd) - (longlong)plStack_58) / 0x68,uVar11);
  }
  uVar7 = FUN_1002ac9b0(&plStack_58);
  uVar8 = (ulonglong)uVar7;
  if (uVar7 != 0) goto code_r0x0001002a7303;
  FUN_10006c370(0x2d,&plStack_58);
  plVar18 = plStack_58 + lStack_50 * 0xd;
  plVar10 = plStack_58;
  if (plStack_58 != plVar18) {
    do {
      uVar22 = *(ulonglong *)*plVar10;
      plVar12 = plVar10;
      if ((uVar22 != 0xffffffffffffffff) && ((*(byte *)(*plVar13 + 0x38c) & 8) != 0)) {
        uVar22 = uVar22 & 0xfffffffffffffffe;
      }
      do {
        plVar12 = plVar12 + 0xd;
        if (plVar12 == plVar18) break;
        uVar9 = *(ulonglong *)*plVar12;
        if ((uVar9 != 0xffffffffffffffff) && ((*(byte *)(*plVar13 + 0x38c) & 8) != 0)) {
          uVar9 = uVar9 & 0xfffffffffffffffe;
        }
      } while (uVar9 == uVar22);
      FUN_1002ac510(plVar13,uVar22,plVar10,plVar12);
      plVar13[8] = -1;
      plVar13[9] = -1;
      plVar10 = plVar12;
    } while (plVar12 != plVar18);
    FUN_10006c370(0x2e,&plStack_58);
  }
  if ((*(char *)((longlong)param_1 + 0x61) != '\0') && (param_1[1] != 0)) {
    if ((param_1[1] == 1) && ((*(char *)((longlong)param_1 + 0x61) == '\x01' && (param_1[4] == 0))))
    {
      if (*(int *)(plVar3[2] + 4) != 0xd) {
        uVar11 = 1;
code_r0x0001002a71c2:
        FUN_1002aa9b0(param_1,uVar11);
      }
    }
    else {
      FUN_1002aa9b0(param_1,0);
      if (*(char *)((longlong)param_1 + 0x61) == '\x02') {
        if (0 < (int)*(uint *)(param_1 + 4)) {
          lVar14 = 0;
          uVar22 = (ulonglong)*(uint *)(param_1 + 4);
          do {
            FUN_1002aa9b0(param_1[3] + lVar14,0);
            lVar14 = lVar14 + 0x38;
            uVar22 = uVar22 - 1;
          } while (uVar22 != 0);
        }
      }
      else if (*(char *)((longlong)param_1 + 0x61) == '\x01') {
        FUN_1002aa9b0(param_1 + 3,0);
        param_1 = param_1 + 8;
        uVar11 = 0;
        goto code_r0x0001002a71c2;
      }
    }
  }
  if ((((lStack_50 != 0) && (*(char *)((longlong)plStack_58 + 0x61) == '\x01')) &&
      (plStack_58[1] == 1)) && (plStack_58[9] == 0)) {
    puVar1 = (ulonglong *)*plStack_58;
    uVar22 = *puVar1;
    if (((uVar22 != 0xffffffffffffffff) && (uVar9 = puVar1[1], uVar9 != 0xffffffffffffffff)) &&
       (uVar9 != uVar22)) {
      puVar2 = (ulonglong *)plVar13[2];
      puVar21 = puVar2;
      uVar20 = (plVar13[3] << 4) >> 4;
      while (uVar4 = uVar20, 0 < (longlong)uVar4) {
        uVar20 = uVar4 >> 1;
        if ((puVar21[uVar20 * 2] < uVar22) ||
           ((puVar21[uVar20 * 2] == uVar22 && (puVar21[uVar20 * 2 + 1] < uVar9)))) {
          puVar21 = puVar21 + uVar20 * 2 + 2;
          uVar20 = uVar4 + (-1 - uVar20);
        }
      }
      puVar19 = puVar21 + -2;
      if (puVar21 == puVar2) {
        puVar19 = puVar21;
      }
      puVar21 = puVar2 + plVar13[3] * 2;
      if (puVar19 != puVar21) {
        do {
          if (uVar22 < puVar19[1]) break;
          puVar19 = puVar19 + 2;
        } while (puVar19 != puVar21);
        if (puVar19 != puVar21) {
          uVar20 = *puVar19;
          if (uVar20 < uVar22) {
            if (puVar19[1] <= uVar22) goto code_r0x0001002a72bb;
          }
          else if (uVar20 == uVar22) {
            puVar19[1] = uVar9;
          }
          else {
code_r0x0001002a72bb:
            if (uVar9 <= uVar20) goto code_r0x0001002a72c0;
          }
          goto code_r0x0001002a72f0;
        }
      }
code_r0x0001002a72c0:
      FUN_1002a5d20(plVar13 + 2,(longlong)puVar19 - (longlong)puVar2 >> 4,puVar1,0,0xaa);
      FUN_1002aa560(plVar13 + 2,puVar19,puVar1);
    }
  }
code_r0x0001002a72f0:
  plVar13[8] = -1;
  plVar13[9] = -1;
code_r0x0001002a7303:
  if (plStack_58 != (longlong *)0x0) {
    if (lStack_50 != 0) {
      lVar17 = 0;
      lVar14 = lStack_50;
      do {
        plVar13 = (longlong *)((longlong)plStack_58 + lVar17);
        FUN_100247430(plVar13);
        if (*plVar13 != 0) {
          plVar13[1] = 0;
          func_0x0001003afc60();
          *plVar13 = 0;
          plVar13[2] = 0;
        }
        lVar17 = lVar17 + 0x68;
        lVar14 = lVar14 + -1;
      } while (lVar14 != 0);
    }
    lStack_50 = 0;
    func_0x0001003afc60(plStack_58);
  }
  return uVar8;
code_r0x0001002a6fcf:
  plVar10 = plVar10 + -0xd;
  lVar17 = lVar17 + -1;
  if (lVar17 < 0) goto code_r0x0001002a6fd9;
  goto code_r0x0001002a6fb0;
}

