// requested: calc_func_metadata
// resolved: calc_func_metadata @ 10037fc60


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void calc_func_metadata(longlong param_1,undefined8 *param_2,int *param_3,code *param_4)

{
  undefined8 uVar1;
  undefined8 uVar2;
  undefined8 uVar3;
  code *pcVar4;
  undefined4 uVar5;
  undefined4 uVar6;
  longlong *plVar7;
  char cVar8;
  int iVar9;
  uint uVar10;
  ulonglong *puVar11;
  longlong lVar12;
  byte extraout_var;
  int *piVar13;
  ulonglong uVar14;
  undefined8 uVar15;
  longlong *plVar16;
  int *piVar17;
  longlong *plVar18;
  longlong *plVar19;
  int iVar20;
  longlong *plVar21;
  longlong *plVar22;
  longlong *plVar23;
  undefined *puVar24;
  longlong *plVar25;
  ulonglong uVar26;
  longlong lVar27;
  undefined1 auStack_388 [32];
  ulonglong uStack_368;
  undefined8 uStack_360;
  undefined8 uStack_358;
  longlong lStack_350;
  longlong lStack_348;
  ulonglong uStack_340;
  longlong lStack_338;
  undefined8 uStack_330;
  undefined8 uStack_328;
  undefined *puStack_320;
  longlong lStack_318;
  undefined8 uStack_310;
  ulonglong *puStack_308;
  undefined8 uStack_300;
  ulonglong uStack_2f8;
  longlong lStack_2f0;
  longlong lStack_2e8;
  ulonglong uStack_2e0;
  longlong lStack_2d8;
  longlong lStack_2d0;
  undefined8 uStack_2c8;
  longlong lStack_2c0;
  longlong lStack_2b8;
  undefined8 uStack_2b0;
  undefined8 uStack_2a8;
  undefined8 uStack_2a0;
  undefined8 *puStack_298;
  longlong lStack_290;
  longlong *plStack_288;
  code *pcStack_280;
  undefined8 *puStack_278;
  longlong alStack_268 [14];
  longlong alStack_1f8 [36];
  longlong *plStack_d8;
  longlong lStack_d0;
  undefined8 uStack_c8;
  undefined8 uStack_c0;
  undefined8 uStack_b8;
  undefined8 uStack_b0;
  undefined8 uStack_a8;
  undefined8 uStack_a0;
  undefined8 uStack_98;
  undefined8 uStack_90;
  undefined8 uStack_88;
  ulonglong uStack_50;
  
                    /* 0x37fc60  131  calc_func_metadata */
  uVar15 = uRam0000000101fddb40;
  uStack_50 = _DAT_101fb7140 ^ (ulonglong)auStack_388;
  puStack_298 = param_2;
  pcStack_280 = param_4;
  alStack_268[0xc] = param_1;
  if (param_3 != (int *)0x0) {
    lVar27 = 0;
    lStack_290 = 0;
    lStack_2d8 = 0;
    lStack_2d0 = 0;
    uStack_2c8 = 0;
    lStack_2c0 = 0;
    lStack_2b8 = 0;
    uStack_2b0 = 0;
    plVar22 = &lStack_2d8;
    if (param_1 == 0) {
      plVar22 = (longlong *)0x0;
    }
    alStack_268[0] = 0;
    alStack_268[1] = 0;
    alStack_268[2] = 0;
    alStack_268[3] = 0;
    alStack_268[4] = 0;
    alStack_268[5] = 0;
    alStack_268[6] = 0;
    alStack_268[7] = 0;
    alStack_268[8] = 0;
    alStack_268[9] = 0;
    alStack_268[10] = 0;
    alStack_268[0xb] = 0;
    plVar25 = alStack_268;
    if (param_2 == (undefined8 *)0x0) {
      plVar25 = (longlong *)0x0;
    }
    iVar20 = 0;
    puStack_308 = (ulonglong *)0x0;
    uStack_2f8 = 0;
    lStack_2f0 = 0;
    plStack_288 = plVar25;
    func_tail_iterator_set(&puStack_308,param_3,0xffffffffffffffff);
    iVar9 = -1;
    uStack_300 = CONCAT44(uStack_300._4_4_,0xffffffff);
    if (puStack_308 != (ulonglong *)0x0) {
      do {
        if (puStack_308 == (ulonglong *)0x0) {
          puVar11 = &uStack_2f8;
        }
        else if ((iVar9 < 0) || ((int)puStack_308[0x10] <= iVar9)) {
          puVar11 = puStack_308;
        }
        else {
          puVar11 = (ulonglong *)((longlong)iVar9 * 0x10 + puStack_308[0x11]);
        }
        lVar27 = lVar27 + (puVar11[1] - *puVar11);
        lStack_290 = lVar27;
        lVar12 = func_0x000100223c60();
        if (lVar12 == 0) {
          if (puStack_308 != (ulonglong *)0x0) {
            func_0x0001002242a0(puStack_308,0);
          }
          if (alStack_268[9] != 0) {
            alStack_268[10] = 0;
            func_0x0001003afc60();
            alStack_268[9] = 0;
            alStack_268[0xb] = 0;
          }
          FUN_1001bea10(alStack_268 + 6);
          FUN_100048c30(alStack_268 + 3);
          FUN_100048c30(alStack_268);
          if (lStack_2c0 != 0) {
            lStack_2b8 = 0;
            func_0x0001003afc60();
            lStack_2c0 = 0;
            uStack_2b0 = 0;
          }
code_r0x00010037fe93:
          if (lStack_2d8 != 0) {
            lStack_2d0 = 0;
            func_0x0001003afc60();
          }
          goto code_r0x0001003806df;
        }
        cVar8 = FUN_10037ee20(plVar22,plVar25,lVar12,iVar20);
        if (cVar8 == '\0') {
          if (puStack_308 != (ulonglong *)0x0) {
            func_0x0001002242a0(puStack_308,0);
          }
          if (alStack_268[9] != 0) {
            alStack_268[10] = 0;
            func_0x0001003afc60();
            alStack_268[9] = 0;
            alStack_268[0xb] = 0;
          }
          FUN_1001bea10(alStack_268 + 6);
          FUN_100048c30(alStack_268 + 3);
          FUN_100048c30(alStack_268);
          if (lStack_2c0 != 0) {
            lStack_2b8 = 0;
            func_0x0001003afc60();
            lStack_2c0 = 0;
            uStack_2b0 = 0;
          }
          goto code_r0x00010037fe93;
        }
        if (puStack_308 == (ulonglong *)0x0) break;
        iVar9 = (int)uStack_300 + 1;
        if ((int)puStack_308[0x10] <= iVar9) break;
        uStack_300 = CONCAT44(uStack_300._4_4_,iVar9);
        iVar20 = iVar20 + 1;
      } while( true );
    }
    if (lStack_2d0 != lStack_2b8) {
      if (*_UNK_101e2c108 != '\0') {
        pcVar4 = (code *)swi(3);
        (*pcVar4)();
        return;
      }
      interr(0x5e6);
code_r0x00010038071a:
      if (*_UNK_101e2c108 == '\0') {
        interr(0x625);
        pcVar4 = (code *)swi(3);
        (*pcVar4)();
        return;
      }
      pcVar4 = (code *)swi(3);
      (*pcVar4)();
      return;
    }
    if (puStack_308 != (ulonglong *)0x0) {
      func_0x0001002242a0(puStack_308,0);
    }
    if (plVar25 != (longlong *)0x0) {
      uVar1 = *(undefined8 *)param_3;
      uVar10 = func_0x00010007c630(uVar1,4);
      *(int *)(param_2 + 3) = (int)lVar27;
      puStack_320 = (undefined *)0x0;
      lStack_318 = 0;
      uStack_310 = 0;
      if ((uVar10 & 0xc000) == 0x4000) {
        lVar27 = get_ea_name(&puStack_320,uVar1,0x200,0);
        if (lVar27 != 0) {
          puVar24 = (undefined *)*param_2;
          uVar2 = param_2[1];
          uVar3 = param_2[2];
          *param_2 = puStack_320;
          param_2[1] = lStack_318;
          param_2[2] = uStack_310;
          puStack_320 = puVar24;
          lStack_318 = uVar2;
          uStack_310 = uVar3;
        }
      }
      uStack_2a0 = 0;
      cVar8 = get_tinfo(&uStack_2a0,uVar1);
      if (cVar8 != '\0') {
        func_0x00010007c440(uVar1);
        uStack_368 = 0;
        uStack_360 = 0;
        uStack_358 = 0;
        cVar8 = FUN_10037e710(&uStack_368,&uStack_2a0,extraout_var >> 1 & 1);
        if (cVar8 != '\0') {
          FUN_100386c70(param_2 + 4,1,uStack_368,uStack_360);
        }
        if (uStack_368 != 0) {
          uStack_360 = 0;
          func_0x0001003afc60();
          uStack_368 = 0;
          uStack_358 = 0;
        }
      }
      iVar9 = 0;
      do {
        lStack_318 = 0;
        lVar27 = func_0x000100223dd0(&puStack_320,param_3,iVar9 != 0);
        if (0 < lVar27) {
          lVar27 = lStack_318 + -1;
          if (lStack_318 == 0) {
            lVar27 = 0;
          }
          puVar24 = &UNK_10198c24b;
          if (lStack_318 != 0) {
            puVar24 = puStack_320;
          }
          FUN_100386c70(param_2 + 4,(iVar9 != 0) + '\x03',puVar24,lVar27);
        }
        iVar9 = iVar9 + 1;
      } while (iVar9 < 2);
      if (plVar25[1] != 0) {
        FUN_100387170(param_2 + 4,plVar25,0);
      }
      if (plVar25[4] != 0) {
        FUN_100387170(param_2 + 4,plVar25 + 3,1);
      }
      if (plVar25[7] != 0) {
        FUN_100386d10(param_2 + 4);
      }
      piVar13 = (int *)func_0x000100255190(uVar15,param_3);
      if (piVar13 != (int *)0x0) {
        lStack_350 = 0;
        lStack_348 = 0;
        uStack_340 = 0;
        uVar26 = 0;
        if (param_3[0x11] != 0) {
          do {
            uVar14 = func_0x00010007c440(*(undefined8 *)piVar13);
            if ((uVar14 & 2) != 0) {
              iVar9 = get_func_chunknum(param_3,*(undefined8 *)piVar13);
              if ((iVar9 != 0) && ((iVar9 < 1 || (param_3[0x20] <= iVar9 + -1))))
              goto code_r0x00010038071a;
              if (uStack_340 < lStack_348 + 1U) {
                lStack_350 = qvector_reserve(&lStack_350,lStack_350,lStack_348 + 1U,0x10);
              }
              lVar12 = lStack_348;
              lVar27 = lStack_350;
              *(undefined8 *)(lStack_350 + lStack_348 * 0x10) = 0xffffffffffffffff;
              *(undefined8 *)(lStack_350 + 8 + lStack_348 * 0x10) = 0;
              *(int *)(lStack_350 + lStack_348 * 0x10) = iVar9;
              if (iVar9 == 0) {
                piVar17 = param_3;
              }
              else {
                piVar17 = (int *)((longlong)(iVar9 + -1) * 0x10 + *(longlong *)(param_3 + 0x22));
              }
              *(int *)(lStack_350 + 4 + lStack_348 * 0x10) = *piVar13 - *piVar17;
              lStack_348 = lStack_348 + 1;
              uVar15 = get_sp_delta(param_3,*(undefined8 *)piVar13);
              *(undefined8 *)(lVar27 + 8 + lVar12 * 0x10) = uVar15;
            }
            param_2 = puStack_298;
            uVar26 = uVar26 + 1;
            piVar13 = piVar13 + 4;
          } while (uVar26 < (uint)param_3[0x11]);
          if (lStack_348 != 0) {
            FUN_100387840(puStack_298 + 4,&lStack_350);
          }
        }
        if (lStack_350 != 0) {
          lStack_348 = 0;
          func_0x0001003afc60();
        }
        plVar25 = plStack_288;
      }
      uStack_2a8 = 0;
      plStack_d8 = (longlong *)0x0;
      lStack_d0 = 0;
      uStack_c8 = 0;
      uStack_c0 = 0;
      uStack_b8 = 0;
      uStack_b0 = 0;
      uStack_a8 = CONCAT44(uStack_a8._4_4_,1);
      cVar8 = get_func_frame(&uStack_2a8,param_3);
      if ((cVar8 != '\0') && (cVar8 = get_tinfo_details(uStack_2a8,0xd,&plStack_d8), cVar8 != '\0'))
      {
        lStack_350 = 0;
        lStack_348 = 0;
        uStack_340 = 0;
        puStack_308 = (ulonglong *)0x0;
        uStack_300 = 0xffffffffffffffff;
        uStack_2f8 = uStack_2f8 & 0xffffffffffff0000;
        lStack_2f0 = 0;
        lStack_2e8 = 0;
        uStack_2e0 = 0;
        FUN_10037d7b0(&lStack_2f0,&lStack_350);
        puStack_308 = *(ulonglong **)(param_3 + 8);
        uStack_2f8 = CONCAT62(uStack_2f8._2_6_,(short)param_3[10]);
        uStack_300 = *(undefined8 *)(param_3 + 0xc);
        plVar22 = plStack_d8 + lStack_d0 * 0x12;
        if (plStack_d8 != plVar22) {
          plVar21 = plStack_d8 + 2;
          do {
            if (((*(uint *)((longlong)plVar21 + 0x74) >> 0xc & 1) == 0) &&
               ((*(uint *)((longlong)plVar21 + 0x74) >> 0xd & 1) == 0)) {
              if (uStack_2e0 < lStack_2e8 + 1U) {
                lStack_2f0 = qvector_reserve(&lStack_2f0,lStack_2f0,lStack_2e8 + 1U,0x1a0);
              }
              plVar23 = (longlong *)(lStack_2e8 * 0x1a0 + lStack_2f0);
              plStack_288 = plVar23;
              func_0x0001015f0dcc(alStack_1f8,0,0x118);
              lStack_350 = 0;
              lStack_348 = 0;
              uStack_340 = 0;
              lStack_338 = 0;
              uStack_330 = 0;
              uStack_328 = 0;
              *plVar23 = 0;
              plVar23[1] = 0;
              plVar23[2] = 0;
              FUN_1000c4e20(plVar23 + 3,&lStack_350);
              plVar23[9] = 0;
              plVar23[10] = 0;
              plVar23[0xb] = 0;
              plVar23[0xc] = 0;
              plVar23[0xd] = 0;
              plVar23[0xe] = 0;
              plVar23[0xf] = -1;
              lVar27 = 2;
              plVar19 = alStack_1f8;
              plVar7 = plVar23 + 0x10;
              do {
                plVar18 = plVar7;
                plVar16 = plVar19;
                lVar12 = plVar16[1];
                *plVar18 = *plVar16;
                plVar18[1] = lVar12;
                lVar12 = plVar16[3];
                plVar18[2] = plVar16[2];
                plVar18[3] = lVar12;
                lVar12 = plVar16[5];
                plVar18[4] = plVar16[4];
                plVar18[5] = lVar12;
                lVar12 = plVar16[7];
                plVar18[6] = plVar16[6];
                plVar18[7] = lVar12;
                lVar12 = plVar16[9];
                plVar18[8] = plVar16[8];
                plVar18[9] = lVar12;
                lVar12 = plVar16[0xb];
                plVar18[10] = plVar16[10];
                plVar18[0xb] = lVar12;
                lVar12 = plVar16[0xd];
                plVar18[0xc] = plVar16[0xc];
                plVar18[0xd] = lVar12;
                uVar5 = *(undefined4 *)((longlong)plVar16 + 0x74);
                lVar12 = plVar16[0xf];
                uVar6 = *(undefined4 *)((longlong)plVar16 + 0x7c);
                *(int *)(plVar18 + 0xe) = (int)plVar16[0xe];
                *(undefined4 *)((longlong)plVar18 + 0x74) = uVar5;
                *(int *)(plVar18 + 0xf) = (int)lVar12;
                *(undefined4 *)((longlong)plVar18 + 0x7c) = uVar6;
                lVar27 = lVar27 + -1;
                plVar19 = plVar16 + 0x10;
                plVar7 = plVar18 + 0x10;
              } while (lVar27 != 0);
              uVar5 = *(undefined4 *)((longlong)plVar16 + 0x84);
              lVar27 = plVar16[0x11];
              uVar6 = *(undefined4 *)((longlong)plVar16 + 0x8c);
              *(int *)(plVar18 + 0x10) = (int)plVar16[0x10];
              *(undefined4 *)((longlong)plVar18 + 0x84) = uVar5;
              *(int *)(plVar18 + 0x11) = (int)lVar27;
              *(undefined4 *)((longlong)plVar18 + 0x8c) = uVar6;
              plVar18[0x12] = plVar16[0x12];
              plVar23[0x33] = -1;
              if (lStack_338 != 0) {
                uStack_330 = 0;
                func_0x0001003afc60();
                lStack_338 = 0;
                uStack_328 = 0;
              }
              if (lStack_350 != 0) {
                lStack_348 = 0;
                func_0x0001003afc60();
              }
              lStack_2e8 = lStack_2e8 + 1;
              lVar27 = *plVar21;
              if ((((lVar27 != 0) && (iVar9 = strncmp(lVar27,&UNK_1019910b4,4), iVar9 != 0)) &&
                  (iVar9 = strncmp(lVar27,&UNK_1019910bc,4), iVar9 != 0)) &&
                 ((iVar9 = strncmp(lVar27,&UNK_1019910a8,9), iVar9 != 0 && (plVar23 != plVar21)))) {
                lVar27 = plVar21[1] + -1;
                if (plVar21[1] == 0) {
                  lVar27 = 0;
                }
                if (lVar27 == 0) {
                  plVar23[1] = 0;
                }
                else {
                  FUN_10002b4d0(plVar23,*plVar21);
                }
              }
              FUN_10037f9e0(plVar23 + 3,plVar23 + 6,plVar21 + 6);
              plVar19 = plVar23 + 9;
              if ((*(uint *)((longlong)plVar21 + 0x74) & 0x800) == 0) {
                plVar19 = plVar23 + 0xc;
              }
              if (plVar19 != plVar21 + 3) {
                lVar27 = plVar21[4] + -1;
                if (plVar21[4] == 0) {
                  lVar27 = 0;
                }
                if (lVar27 == 0) {
                  plVar19[1] = 0;
                }
                else {
                  FUN_10002b4d0();
                }
              }
              plVar23[0xf] = (ulonglong)plVar21[-2] >> 3;
              plVar23[0x33] = (ulonglong)plVar21[-1] >> 3;
            }
            plVar19 = plVar21 + 0x10;
            plVar21 = plVar21 + 0x12;
          } while (plVar19 != plVar22);
        }
        uStack_368 = 0;
        uStack_360 = 0;
        uStack_358 = 0;
        FUN_100390180(&puStack_308,&uStack_368,6);
        FUN_100386c70(param_2 + 4,9,uStack_368,uStack_360);
        if (uStack_368 != 0) {
          uStack_360 = 0;
          func_0x0001003afc60();
          uStack_368 = 0;
          uStack_358 = 0;
        }
        FUN_10037d520(&lStack_2f0);
      }
      if (plVar25[10] != 0) {
        FUN_100387470(param_2 + 4);
      }
      pcVar4 = pcStack_280;
      if (pcStack_280 != (code *)0x0) {
        pcStack_280 = (code *)&UNK_1019c36e8;
        puStack_278 = param_2 + 4;
        (*pcVar4)(&pcStack_280,param_3);
      }
      FUN_10002e330(&plStack_d8);
      clear_tinfo_t(&uStack_2a8);
      clear_tinfo_t(&uStack_2a0);
      if (puStack_320 != (undefined *)0x0) {
        lStack_318 = 0;
        func_0x0001003afc60();
      }
    }
    lVar27 = alStack_268[0xc];
    if (alStack_268[0xc] != 0) {
      plStack_d8 = (longlong *)0x0;
      lStack_d0 = 0;
      uStack_c8 = 0;
      uStack_c0 = 0;
      uStack_b8 = 0;
      uStack_b0 = 0;
      uStack_a8 = 0;
      uStack_a0 = 0;
      uStack_98 = 0;
      uStack_90 = 0;
      uStack_88 = 0;
      func_0x0001003ced20(&plStack_d8);
      MD5Update(&plStack_d8,lStack_2d8,lStack_2d0);
      MD5Update(&plStack_d8,lStack_2c0,lStack_2b8);
      MD5Final(lVar27,&plStack_d8);
    }
    if (alStack_268[9] != 0) {
      alStack_268[10] = 0;
      func_0x0001003afc60();
      alStack_268[9] = 0;
      alStack_268[0xb] = 0;
    }
    FUN_1001bea10(alStack_268 + 6);
    FUN_100048c30(alStack_268 + 3);
    FUN_100048c30(alStack_268);
    if (lStack_2c0 != 0) {
      lStack_2b8 = 0;
      func_0x0001003afc60();
      lStack_2c0 = 0;
      uStack_2b0 = 0;
    }
    if (lStack_2d8 != 0) {
      lStack_2d0 = 0;
      func_0x0001003afc60();
    }
  }
code_r0x0001003806df:
  FUN_1015efaf0(uStack_50 ^ (ulonglong)auStack_388);
  return;
}

