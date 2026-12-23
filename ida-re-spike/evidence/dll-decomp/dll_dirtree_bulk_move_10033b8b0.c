// requested: dirtree_bulk_move
// resolved: dirtree_bulk_move @ 10033b8b0


ulonglong dirtree_bulk_move(longlong *param_1,longlong *param_2,undefined8 param_3,int param_4,
                           longlong *param_5,longlong *param_6)

{
  undefined4 *puVar1;
  undefined8 uVar2;
  ulonglong uVar3;
  code *pcVar4;
  byte bVar5;
  char cVar6;
  char cVar7;
  longlong lVar8;
  undefined *puVar9;
  uint uVar10;
  longlong lVar11;
  int iVar12;
  longlong *plVar13;
  char *pcVar14;
  longlong lVar15;
  longlong *plVar16;
  ulonglong uVar17;
  longlong lVar18;
  int iVar19;
  ulonglong *puVar20;
  longlong *plVar21;
  ulonglong uVar22;
  longlong lVar23;
  ulonglong uVar24;
  ulonglong uVar25;
  undefined4 uVar26;
  undefined4 uVar27;
  undefined4 uVar28;
  undefined4 uVar29;
  ulonglong uStack_118;
  ulonglong uStack_110;
  longlong *plStack_108;
  ulonglong uStack_100;
  ulonglong uStack_f8;
  ulonglong uStack_f0;
  longlong lStack_e8;
  longlong lStack_e0;
  ulonglong uStack_d8;
  undefined8 uStack_d0;
  undefined8 uStack_c8;
  ulonglong uStack_c0;
  undefined *puStack_b8;
  longlong lStack_b0;
  undefined8 uStack_a8;
  undefined4 uStack_a0;
  undefined4 uStack_9c;
  undefined8 uStack_98;
  undefined8 uStack_90;
  undefined1 uStack_88;
  undefined1 uStack_87;
  undefined2 uStack_86;
  int iStack_84;
  undefined *puStack_80;
  longlong lStack_78;
  undefined8 uStack_70;
  ulonglong uStack_68;
  ulonglong uStack_60;
  ulonglong uStack_58;
  
                    /* 0x33b8b0  337  dirtree_bulk_move */
  uVar22 = (ulonglong)param_4;
  plStack_108 = (longlong *)0x0;
  uStack_100 = 0;
  uStack_f8 = 0;
  if (param_2[1] != 0) {
    plStack_108 = (longlong *)qvector_reserve(&plStack_108,0,param_2[1],0x18);
  }
  iVar19 = 0;
  if (param_2[1] != 0) {
    lVar18 = 0;
    do {
      uStack_98 = *(ulonglong *)(*param_2 + lVar18);
      lVar11 = *param_2 + lVar18;
      if ((uStack_98 == 0xffffffffffffffff) && (*(longlong *)(lVar11 + 8) == 0)) {
        uStack_90 = puRam0000000101f6ccd0;
        uStack_88 = uRam0000000101f6ccd8;
      }
      else {
        uVar26 = (undefined4)uRam0000000101f6ccf0;
        uVar27 = (undefined4)((ulonglong)uRam0000000101f6ccf0 >> 0x20);
        uStack_88 = uRam0000000101f6ccf8;
        if (uStack_98 < (ulonglong)param_1[7]) {
          lVar23 = uStack_98 * 0xc0 + param_1[6];
          uVar25 = *(ulonglong *)(lVar11 + 8);
          if (uVar25 < *(ulonglong *)(lVar23 + 0x20)) {
            lVar8 = uVar25 * 9;
            lVar11 = *(longlong *)(lVar23 + 0x18);
            uVar2 = *(undefined8 *)(lVar8 + lVar11);
            uVar26 = (undefined4)uVar2;
            uVar27 = (undefined4)((ulonglong)uVar2 >> 0x20);
            uStack_88 = *(undefined1 *)(lVar8 + 8 + lVar11);
          }
        }
        uStack_90 = (ulonglong *)CONCAT44(uVar27,uVar26);
        uStack_a8 = uStack_90;
      }
      uStack_87 = 2;
      if (uStack_90 != (ulonglong *)0xffffffffffffffff) {
        uStack_87 = 0;
      }
      iStack_84 = iVar19;
      if (uStack_f8 < uStack_100 + 1) {
        plStack_108 = (longlong *)qvector_reserve(&plStack_108,plStack_108,uStack_100 + 1,0x18);
      }
      plVar16 = plStack_108 + uStack_100 * 3;
      *(undefined4 *)plVar16 = (undefined4)uStack_98;
      *(undefined4 *)((longlong)plVar16 + 4) = uStack_98._4_4_;
      *(undefined4 *)(plVar16 + 1) = (undefined4)uStack_90;
      *(undefined4 *)((longlong)plVar16 + 0xc) = uStack_90._4_4_;
      plStack_108[uStack_100 * 3 + 2] =
           CONCAT44(iStack_84,CONCAT22(uStack_86,CONCAT11(uStack_87,uStack_88)));
      uStack_100 = uStack_100 + 1;
      iVar19 = iVar19 + 1;
      lVar18 = lVar18 + 0x10;
    } while ((ulonglong)(longlong)iVar19 < (ulonglong)param_2[1]);
  }
  uStack_118 = 0xffffffffffffffff;
  bVar5 = FUN_1003383a0(param_1,param_3,&uStack_118);
  if (bVar5 == 1) {
    bVar5 = 0;
    if (uStack_118 == 0xffffffffffffffff) {
      bVar5 = 3;
    }
  }
  if (bVar5 == 0) {
    lVar23 = uStack_118 * 0xc0 + param_1[6];
    iVar19 = 0;
    lVar11 = *(longlong *)(lVar23 + 0x18);
    lVar18 = lVar11 + *(longlong *)(lVar23 + 0x20) * 8;
    for (; (lVar11 != *(longlong *)(lVar23 + 0x20) + lVar18 && (*(char *)(lVar11 + 8) != '\0'));
        lVar11 = lVar11 + 9) {
      iVar19 = iVar19 + 1;
    }
    plVar16 = plStack_108 + uStack_100 * 3;
    uVar25 = uStack_118;
    if (plStack_108 != plVar16) {
      lVar18 = uStack_118 * 0xc0;
      pcVar14 = (char *)((longlong)plStack_108 + 0x11);
      do {
        if (*pcVar14 == '\0') {
          cVar7 = pcVar14[-1];
          if (cVar7 != '\0') {
            cVar6 = FUN_10033a670(param_1,*(undefined8 *)(pcVar14 + -9),uVar25);
            uVar25 = uStack_118;
            if (cVar6 != '\0') {
              *pcVar14 = '\a';
              goto code_r0x0001003350a2;
            }
          }
          if ((((*(byte *)(lVar23 + 0xb8) & 4) != 0) && (uVar22 != 0xffffffffffffffff)) &&
             ((cVar7 == '\0' || ((longlong)iVar19 < (longlong)uVar22)))) {
            if ((ulonglong)param_1[7] <= uVar25) goto code_r0x0001003358b9;
            lVar11 = param_1[6] + lVar18;
            uVar10 = *(uint *)(lVar11 + 0xb8);
            if ((uVar10 & 4) == 0) {
              (**(code **)(*param_1 + 0x98))(param_1,uVar25,uVar10,uVar10);
            }
            else {
              *(uint *)(lVar11 + 0xb8) = uVar10 & 0xfffffffb;
              FUN_100197240(lVar11);
              uVar25 = uStack_118;
              *(uint *)(lVar11 + 0xb8) = *(uint *)(lVar11 + 0xb8) | 1;
              (**(code **)(*param_1 + 0x98))
                        (param_1,uStack_118,uVar10,*(undefined4 *)(lVar11 + 0xb8));
              FUN_10006c370(0x5a,param_1[4],uVar25,0);
              FUN_100336330(param_1,0x5a,uVar25,0);
            }
          }
          uVar25 = uStack_118;
        }
code_r0x0001003350a2:
        plVar21 = (longlong *)(pcVar14 + 7);
        pcVar14 = pcVar14 + 0x18;
      } while (plVar21 != plVar16);
    }
    uStack_110 = 0xffffffffffffffff;
    if ((*(byte *)(lVar23 + 0xb8) & 4) == 0) {
      uStack_110 = uVar22;
    }
    if (uStack_110 != 0xffffffffffffffff) {
      if (*(ulonglong *)(lVar23 + 0x20) < uStack_110) {
        uStack_110 = *(ulonglong *)(lVar23 + 0x20);
      }
    }
    puStack_80 = (undefined *)0x0;
    lStack_78 = 0;
    uStack_70 = 0;
    iVar12 = 0;
    iVar19 = 0;
    uStack_f0 = 0;
    if (uStack_100 != 0) {
      do {
        uVar22 = uStack_110;
        lVar18 = 1;
        lStack_b0 = 0x7fffffff;
        puVar20 = (ulonglong *)(plStack_108 + uStack_f0 * 3);
        uVar17 = uStack_f0;
        uStack_a8 = puVar20;
        uStack_58 = uStack_110;
        if (*(char *)((longlong)puVar20 + 0x11) == '\0') {
          puStack_b8 = (undefined *)0x0;
          uVar17 = *puVar20;
          if ((uVar17 == uVar25) || ((char)puVar20[2] != '\0')) {
code_r0x00010033536b:
            plVar16 = (longlong *)param_1[5];
            if (((*(byte *)(plVar16 + 1) & 0xb) != 0) ||
               (uVar17 = puVar20[1], uVar17 == 0xffffffffffffffff)) {
code_r0x0001003353dc:
              goto code_r0x0001003353e1;
            }
            if ((char)puVar20[2] == '\0') {
              cVar7 = (**(code **)(*plVar16 + 8))(plVar16,&puStack_80,uVar17,0);
            }
            else {
              cVar7 = uVar17 < (ulonglong)param_1[7];
              if ((bool)cVar7) {
                FUN_100049100(&puStack_80,uVar17 * 0xc0 + param_1[6]);
              }
            }
            uVar25 = uStack_118;
            if (cVar7 == '\0') goto code_r0x0001003353e1;
            puVar9 = &UNK_10198c24b;
            if (lStack_78 != 0) {
              puVar9 = puStack_80;
            }
          }
          else {
            if ((*(byte *)(param_1[5] + 8) & 0xb) == 0) {
              if ((*(byte *)(lVar23 + 0xb8) & 4) == 0) {
                cVar7 = FUN_100337400(lVar23,puVar20[1]);
              }
              else {
                lVar11 = FUN_1003365e0(lVar23,puVar20 + 1);
                cVar7 = lVar11 != *(longlong *)(lVar23 + 0x20) * 9 + *(longlong *)(lVar23 + 0x18);
              }
              if (cVar7 != '\0') {
                uVar25 = uStack_118;
                goto code_r0x00010033536b;
              }
            }
            lVar15 = uVar17 * 0xc0 + param_1[6];
            lVar8 = FUN_1003365e0(lVar15,puVar20 + 1);
            lVar11 = *(longlong *)(lVar15 + 0x18);
            uStack_60 = *(ulonglong *)(lVar15 + 0x20);
            if ((lVar8 == lVar11 + uStack_60 * 8 + uStack_60) ||
               (lStack_b0 = (lVar8 - lVar11) / 9, lStack_b0 == -1)) {
              if (under_debugger != '\0') {
                pcVar4 = (code *)swi(3);
                uVar22 = (*pcVar4)();
                return uVar22;
              }
              interr(0xd66);
              goto code_r0x0001003358a4;
            }
            if (uStack_110 == 0xffffffffffffffff) {
              uVar22 = FUN_100335ba0(lVar23,puVar20[1]);
              uStack_58 = uVar22;
              if (uVar22 == 0xffffffffffffffff) {
                uVar25 = uStack_118;
                goto code_r0x0001003353dc;
              }
            }
            if (uVar22 < *(ulonglong *)(lVar23 + 0x20)) {
              uStack_68 = *(ulonglong *)(uVar22 * 9 + *(longlong *)(lVar23 + 0x18));
            }
            else {
              uStack_68 = 0xffffffffffffffff;
            }
            uVar17 = uStack_68;
            uVar25 = uStack_f0 + 1;
            if (uVar25 < uStack_100) {
              uStack_d0 = *puVar20;
              uVar24 = (lStack_b0 - uStack_f0) + uVar25;
              plVar16 = plStack_108 + uVar25 + (uStack_f0 + 2) * 2;
              puVar20 = (ulonglong *)(lVar11 + uVar24 * 9);
              uVar22 = uStack_60;
              do {
                if ((((((char)*plVar16 != '\0') || (plVar16[-2] != uStack_d0)) ||
                     (*(char *)((longlong)plVar16 + 1) != '\0')) ||
                    (((uVar22 <= uVar24 || (uVar3 = plVar16[-1], *puVar20 != uVar3)) ||
                     ((char)puVar20[1] != '\0')))) ||
                   ((uVar10 = *(uint *)(lVar23 + 0xb8) & 4, uVar10 != 0 &&
                    ((uVar3 <= (ulonglong)plVar16[-4] || (uVar17 <= uVar3)))))) break;
                if ((*(byte *)(param_1[5] + 8) & 0xb) == 0) {
                  if (uVar10 == 0) {
                    cVar7 = FUN_100337400();
                  }
                  else {
                    lVar18 = FUN_1003365e0(lVar23,plVar16 + -1);
                    cVar7 = lVar18 != *(longlong *)(lVar23 + 0x20) * 9 +
                                      *(longlong *)(lVar23 + 0x18);
                  }
                  if (cVar7 != '\0') break;
                  uVar22 = uStack_60;
                }
                uVar25 = uVar25 + 1;
                uVar24 = uVar24 + 1;
                puVar20 = (ulonglong *)((longlong)puVar20 + 9);
                plVar16 = plVar16 + 3;
              } while (uVar25 < uStack_100);
              uVar22 = uStack_58;
              puVar20 = uStack_a8;
            }
            lVar18 = uVar25 - uStack_f0;
            uVar25 = uStack_118;
code_r0x0001003353e1:
            puVar9 = puStack_b8;
          }
          uVar17 = uStack_f0;
          uVar24 = *puVar20;
          if (uVar24 != uVar25) {
            if (lVar18 == 1) {
              cVar7 = FUN_100338b70(param_1,uVar24,uVar25,puVar20 + 1,puVar9,uVar22);
              *(char *)((longlong)puVar20 + 0x11) = cVar7;
            }
            else {
              FUN_100338720(param_1,uVar24,uVar25,lStack_b0,uVar22,lVar18);
            }
code_r0x0001003354c7:
            if (*(char *)((longlong)puVar20 + 0x11) != '\0') goto code_r0x0001003354f0;
            uVar17 = (uVar17 - 1) + lVar18;
            iVar19 = iVar19 + (int)lVar18;
            uVar22 = lVar18 + uStack_110;
            if (uStack_110 == 0xffffffffffffffff) {
              uVar22 = uStack_110;
            }
            uStack_110 = uVar22;
            goto code_r0x000100335551;
          }
          if (((*(byte *)(lVar23 + 0xb8) & 4) == 0) || (iVar12 = iVar19, (char)puVar20[2] != '\0'))
          {
            if (uVar22 == 0xffffffffffffffff) {
              if ((char)puVar20[2] == '\0') {
                uVar22 = FUN_100335ba0(lVar23,puVar20[1]);
                uVar25 = uStack_118;
              }
              else {
                uVar22 = 0;
                lVar8 = *(longlong *)(lVar23 + 0x18);
                lVar11 = lVar8 + *(longlong *)(lVar23 + 0x20) * 8;
                for (; (lVar8 != *(longlong *)(lVar23 + 0x20) + lVar11 &&
                       (*(char *)(lVar8 + 8) != '\0')); lVar8 = lVar8 + 9) {
                  uVar22 = uVar22 + 1;
                }
              }
            }
            lVar11 = FUN_100335ca0(param_1,uVar25 & 0xffffffff,puVar20 + 1,uVar22,0);
            if (lVar11 < (longlong)uStack_110) {
              uStack_110 = uStack_110 - 1;
            }
            goto code_r0x0001003354c7;
          }
        }
        else {
code_r0x0001003354f0:
          if (param_6 != (longlong *)0x0) {
            uStack_d0 = *puVar20;
            uStack_c8 = puVar20[1];
            uStack_a8 = (ulonglong *)puVar20[2];
            uVar26 = (int)*puVar20;
            uVar27 = *(undefined4 *)((longlong)puVar20 + 4);
            uVar28 = (int)puVar20[1];
            uVar29 = *(undefined4 *)((longlong)puVar20 + 0xc);
            if ((ulonglong)param_6[2] < param_6[1] + 1U) {
              lVar18 = qvector_reserve(param_6,*param_6);
              *param_6 = lVar18;
              uVar26 = (undefined4)uStack_d0;
              uVar27 = uStack_d0._4_4_;
              uVar28 = (undefined4)uStack_c8;
              uVar29 = uStack_c8._4_4_;
            }
            lVar18 = param_6[1];
            lVar11 = *param_6;
            puVar1 = (undefined4 *)(lVar11 + lVar18 * 0x18);
            *puVar1 = uVar26;
            puVar1[1] = uVar27;
            puVar1[2] = uVar28;
            puVar1[3] = uVar29;
            *(ulonglong **)(lVar11 + 0x10 + lVar18 * 0x18) = uStack_a8;
            param_6[1] = param_6[1] + 1;
          }
code_r0x000100335551:
          uStack_f0 = uVar17;
          uVar25 = uStack_118;
          iVar12 = iVar19;
        }
        uStack_f0 = uStack_f0 + 1;
        iVar19 = iVar12;
      } while (uStack_f0 < uStack_100);
    }
    uVar22 = uStack_110;
    lStack_e8 = 0;
    lStack_e0 = 0;
    uStack_d8 = 0;
    if (0 < iVar12) {
      uStack_d0 = 0;
      uStack_c8 = 0;
      uStack_c0 = 0;
      if (uStack_100 != 0) {
        uStack_d0 = qvector_reserve(&uStack_d0,0,uStack_100,0x18);
      }
      if (uStack_d8 < uStack_100) {
        lStack_e8 = qvector_reserve(&lStack_e8,lStack_e8,uStack_100,0x10);
      }
      plVar16 = plStack_108 + uStack_100 * 3;
      if (plStack_108 != plVar16) {
        uVar25 = uStack_d0;
        plVar21 = plStack_108 + 1;
        do {
          if (*(char *)((longlong)plVar21 + 9) == '\0') {
            uStack_a8 = (ulonglong *)plVar21[-1];
            uStack_a0 = (undefined4)*plVar21;
            uStack_9c = *(undefined4 *)((longlong)plVar21 + 4);
            lVar18 = plVar21[1];
            uVar26 = (int)plVar21[-1];
            uVar27 = *(undefined4 *)((longlong)plVar21 + -4);
            if (uStack_c0 < uStack_c8 + 1) {
              uVar25 = qvector_reserve(&uStack_d0,lVar18,uStack_c8 + 1,0x18);
              uVar26 = (undefined4)uStack_a8;
              uVar27 = uStack_a8._4_4_;
              uStack_d0 = uVar25;
            }
            puVar1 = (undefined4 *)(uVar25 + uStack_c8 * 0x18);
            *puVar1 = uVar26;
            puVar1[1] = uVar27;
            puVar1[2] = uStack_a0;
            puVar1[3] = uStack_9c;
            *(longlong *)(uVar25 + 0x10 + uStack_c8 * 0x18) = lVar18;
            uStack_c8 = uStack_c8 + 1;
            if (uStack_d8 < lStack_e0 + 1U) {
              lStack_e8 = qvector_reserve(&lStack_e8,lStack_e8,lStack_e0 + 1U,0x10);
            }
            puVar20 = (ulonglong *)(lStack_e8 + lStack_e0 * 0x10);
            *puVar20 = 0xffffffffffffffff;
            puVar20[1] = 0xffffffffffffffff;
            lStack_e0 = lStack_e0 + 1;
            *puVar20 = uStack_118;
            if (((*(ulonglong *)(lVar23 + 0x20) <= uVar22) ||
                (plVar13 = (longlong *)(uVar22 * 9 + *(longlong *)(lVar23 + 0x18)),
                *plVar13 != *plVar21)) || ((char)plVar13[1] != (char)plVar21[1])) {
              if (uStack_118 < (ulonglong)param_1[7]) {
                lVar11 = uStack_118 * 0xc0 + param_1[6];
                lVar18 = FUN_1003365e0(lVar11,plVar21);
                if (lVar18 == *(longlong *)(lVar11 + 0x20) +
                              *(longlong *)(lVar11 + 0x18) + *(longlong *)(lVar11 + 0x20) * 8) {
                  uVar22 = 0xffffffffffffffff;
                }
                else {
                  uVar22 = (lVar18 - *(longlong *)(lVar11 + 0x18)) / 9;
                }
              }
              else {
                uVar22 = 0xffffffffffffffff;
              }
            }
            puVar20[1] = uVar22;
            if (uVar22 == 0xffffffffffffffff) {
code_r0x0001003358a4:
              if (under_debugger != '\0') {
                pcVar4 = (code *)swi(3);
                uVar22 = (*pcVar4)();
                return uVar22;
              }
              interr(0xd67);
code_r0x0001003358b9:
              if (under_debugger == '\0') {
                interr(0xd65);
                pcVar4 = (code *)swi(3);
                uVar22 = (*pcVar4)();
                return uVar22;
              }
              pcVar4 = (code *)swi(3);
              uVar22 = (*pcVar4)();
              return uVar22;
            }
            uVar22 = uVar22 + 1;
            uVar25 = uStack_d0;
          }
          plVar13 = plVar21 + 2;
          plVar21 = plVar21 + 3;
        } while (plVar13 != plVar16);
        uVar22 = uStack_110;
      }
      FUN_10006c370(0x5b,param_1[4],&uStack_d0,&lStack_e8,param_3,uVar22);
      FUN_100336330(param_1,0x5b,&uStack_d0,&lStack_e8,param_3,uVar22);
      if (uStack_d0 != 0) {
        uStack_c8 = 0;
        func_0x0001003afc60();
      }
    }
    if (param_5 != (longlong *)0x0) {
      lVar18 = *param_5;
      lVar11 = param_5[1];
      uVar22 = param_5[2];
      *param_5 = lStack_e8;
      param_5[1] = lStack_e0;
      param_5[2] = uStack_d8;
      lStack_e8 = lVar18;
      lStack_e0 = lVar11;
      uStack_d8 = uVar22;
    }
    if (lStack_e8 != 0) {
      lStack_e0 = 0;
      func_0x0001003afc60(lStack_e8);
      lStack_e8 = 0;
      uStack_d8 = 0;
    }
    if (puStack_80 != (undefined *)0x0) {
      lStack_78 = 0;
      func_0x0001003afc60();
      puStack_80 = (undefined *)0x0;
      uStack_70 = 0;
    }
    uVar22 = 0;
    if (plStack_108 != (longlong *)0x0) {
      uStack_100 = 0;
      uVar22 = func_0x0001003afc60(plStack_108);
    }
    uVar22 = uVar22 & 0xffffffffffffff00;
  }
  else {
    if (plStack_108 != (longlong *)0x0) {
      uStack_100 = 0;
      func_0x0001003afc60();
    }
    uVar22 = (ulonglong)bVar5;
  }
  return uVar22;
}

