// requested: dbg_appcall
// resolved: dbg_appcall @ 100242d80


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void dbg_appcall(undefined1 *param_1,longlong param_2,int param_3,longlong param_4,longlong param_5,
                ulonglong param_6)

{
  code *pcVar1;
  bool bVar2;
  undefined8 *puVar3;
  byte bVar4;
  char cVar5;
  int iVar6;
  uint uVar7;
  int iVar8;
  byte *pbVar9;
  undefined8 uVar10;
  longlong lVar11;
  int *piVar12;
  longlong lVar13;
  undefined4 uVar14;
  ulonglong uVar15;
  longlong lVar16;
  longlong lVar17;
  undefined4 *puVar18;
  longlong lVar19;
  undefined *puVar20;
  undefined1 *puVar21;
  ulonglong uVar22;
  ulonglong uVar23;
  undefined1 auStack_368 [32];
  int iStack_348;
  int *piStack_340;
  undefined8 uStack_338;
  longlong lStack_330;
  longlong lStack_328;
  ulonglong uStack_320;
  undefined8 uStack_318;
  longlong lStack_310;
  ulonglong uStack_308;
  undefined8 uStack_300;
  int aiStack_2f8 [4];
  longlong lStack_2e8;
  longlong lStack_2e0;
  undefined8 uStack_2d8;
  undefined8 uStack_2d0;
  undefined8 uStack_2c8;
  undefined4 auStack_2c0 [2];
  undefined8 uStack_2b8;
  longlong lStack_2b0;
  longlong lStack_2a8;
  undefined8 uStack_2a0;
  undefined8 uStack_298;
  byte bStack_290;
  longlong lStack_288;
  longlong lStack_280;
  undefined8 uStack_278;
  undefined8 uStack_270;
  longlong lStack_268;
  longlong lStack_260;
  undefined8 uStack_258;
  undefined8 *puStack_250;
  longlong lStack_248;
  ulonglong uStack_240;
  undefined8 uStack_238;
  undefined8 uStack_230;
  undefined *puStack_228;
  longlong *plStack_220;
  ulonglong uStack_218;
  undefined8 uStack_210;
  longlong lStack_208;
  undefined8 uStack_200;
  undefined8 uStack_1f8;
  undefined8 uStack_1f0;
  ulonglong uStack_1e8;
  longlong lStack_1e0;
  ulonglong uStack_1d8;
  ulonglong uStack_1d0;
  undefined1 *puStack_1c8;
  longlong lStack_1c0;
  longlong lStack_1b8;
  ulonglong uStack_1b0;
  undefined8 uStack_1a8;
  undefined *puStack_1a0;
  longlong lStack_198;
  longlong *plStack_190;
  longlong *plStack_188;
  longlong *plStack_180;
  undefined *puStack_178;
  longlong lStack_170;
  longlong *plStack_168;
  longlong *plStack_160;
  ulonglong uStack_158;
  longlong lStack_150;
  undefined *puStack_148;
  undefined8 uStack_140;
  undefined8 uStack_138;
  undefined **ppuStack_130;
  undefined4 uStack_128;
  ulonglong uStack_120;
  undefined4 uStack_118;
  longlong lStack_110;
  undefined8 uStack_108;
  undefined4 uStack_f8;
  int iStack_f4;
  longlong lStack_f0;
  int iStack_e8;
  longlong *plStack_e0;
  longlong *plStack_d8;
  longlong *plStack_d0;
  longlong *plStack_c8;
  longlong lStack_c0;
  ulonglong uStack_b8;
  undefined8 uStack_b0;
  undefined4 uStack_a8;
  undefined4 uStack_a4;
  undefined8 uStack_a0;
  undefined1 uStack_98;
  uint uStack_94;
  undefined8 uStack_90;
  undefined8 uStack_88;
  undefined8 uStack_80;
  undefined8 uStack_78;
  undefined8 uStack_70;
  undefined8 uStack_68;
  ulonglong uStack_58;
  
                    /* 0x242d80  254  dbg_appcall */
  uStack_58 = _DAT_101fb7140 ^ (ulonglong)auStack_368;
  uStack_1f0 = (longlong *)((ulonglong)uStack_1f0 & 0xffffffff00000000);
  aiStack_2f8[0] = param_3;
  puStack_1c8 = param_1;
  lStack_1c0 = param_2;
  iVar6 = (*_callui)(0x3ec);
  uVar15 = uRam0000000101fddb40;
  if (iVar6 == 0) {
    uVar10 = 0x610;
  }
  else if (iVar6 < 1) {
    uStack_1e8 = uRam0000000101fddb40;
    if ((*(longlong *)(uRam0000000101fddb40 + 0x250) != 0) &&
       ((*(ulonglong *)(*(longlong *)(uRam0000000101fddb40 + 0x250) + 0x20) & 0x100000000000) != 0))
    {
      if (aiStack_2f8[0] == 0) {
        aiStack_2f8[0] = (*_callui)(0x42b);
      }
      uStack_338 = 0;
      if (param_4 == 0) {
        cVar5 = get_tinfo(&uStack_338,lStack_1c0);
        if (((cVar5 != '\0') &&
            (uVar7 = func_0x00010007c630(lStack_1c0,4), (uVar7 & 0x600) != 0x600)) &&
           (bVar4 = get_tinfo_property(uStack_338,2), (bVar4 & 0xf) == 0xc)) {
          uStack_230 = 0;
          puStack_250 = &uStack_230;
          lStack_330 = 0;
          uStack_1f0 = &lStack_330;
          puStack_228 = (undefined *)0x0;
          plStack_220 = (longlong *)0x0;
          copy_tinfo_t(&plStack_220,&lStack_330);
          uStack_218 = 0;
          copy_tinfo_t(&uStack_218,&uStack_230);
          uStack_210 = (ulonglong)uStack_210._6_2_ << 0x30;
          clear_tinfo_t(&lStack_330);
          clear_tinfo_t(&uStack_230);
          copy_tinfo_t(&puStack_228,&uStack_338);
          create_tinfo(&uStack_338,10,10,&puStack_228);
          clear_tinfo_t(&uStack_218);
          clear_tinfo_t(&plStack_220);
          clear_tinfo_t(&puStack_228);
        }
      }
      else {
        copy_tinfo_t(&uStack_338,param_4);
      }
      bVar4 = get_tinfo_property(uStack_338,2);
      while ((bVar4 & 0xf) != 0xc) {
        bVar4 = get_tinfo_property(uStack_338,2);
        if ((bVar4 & 0xf) != 10) {
          func_0x0001003b4090(0x612);
          clear_tinfo_t(&uStack_338);
          goto code_r0x000100244b60;
        }
        cVar5 = deref_ptr(&lStack_1c0,&uStack_338,&puStack_250);
        if (cVar5 == '\0') {
          func_0x0001003b4090(0x619);
          clear_tinfo_t(&uStack_338);
          goto code_r0x000100244b60;
        }
        lStack_330 = 0;
        uStack_1f0 = (longlong *)CONCAT44(uStack_1f0._4_4_,1);
        lStack_330 = get_tinfo_property(uStack_338,9);
        copy_tinfo_t(&uStack_338,&lStack_330);
        clear_tinfo_t(&lStack_330);
        bVar4 = get_tinfo_property(uStack_338,2);
      }
      uVar14 = 0;
      lStack_2e8 = 0;
      lStack_2e0 = 0;
      uStack_2d8 = 0;
      uStack_2d0 = 0;
      uStack_2c8 = 0;
      auStack_2c0[0] = 0;
      uStack_2b8 = 0;
      lStack_2b0 = 0;
      lStack_2a8 = 0;
      uStack_2a0 = 0;
      uStack_298 = 0;
      bStack_290 = 0x10;
      cVar5 = get_tinfo_details(uStack_338,0xc,&lStack_2e8);
      if (cVar5 == '\0') {
        func_0x0001003b4090(0x612);
        if (lStack_2a8 != 0) {
          uStack_2a0 = 0;
          func_0x0001003afc60();
          lStack_2a8 = 0;
          uStack_298 = 0;
        }
        cleanup_argloc(auStack_2c0);
        clear_tinfo_t(&uStack_2c8);
        if (lStack_2e8 != 0) {
          if (lStack_2e0 != 0) {
            lVar11 = 0;
            lVar17 = lStack_2e0;
            do {
              FUN_1000c54f0(lStack_2e8 + lVar11);
              lVar11 = lVar11 + 0x50;
              lVar17 = lVar17 + -1;
            } while (lVar17 != 0);
          }
          lStack_2e0 = 0;
          func_0x0001003afc60();
          lStack_2e8 = 0;
          uStack_2d8 = 0;
        }
        clear_tinfo_t(&uStack_338);
        goto code_r0x000100244b60;
      }
      uVar22 = (ulonglong)(int)lStack_2e0;
      if (0 < (int)lStack_2e0) {
        lVar17 = 0;
        pbVar9 = (byte *)(lStack_2e8 + 0x48);
        do {
          if ((*pbVar9 & 3) != 0) {
            uVar22 = (ulonglong)((int)lStack_2e0 - 1);
            break;
          }
          lVar17 = lVar17 + 1;
          pbVar9 = pbVar9 + 0x50;
        } while (lVar17 < (longlong)uVar22);
      }
      uVar23 = (ulonglong)(int)uVar22;
      if (param_6 < uVar23) {
code_r0x000100244aca:
        func_0x0001003b4090(0x613);
        if (lStack_2a8 != 0) {
          uStack_2a0 = 0;
          func_0x0001003afc60();
          lStack_2a8 = 0;
          uStack_298 = 0;
        }
        cleanup_argloc(auStack_2c0);
        clear_tinfo_t(&uStack_2c8);
        if (lStack_2e8 != 0) {
          if (lStack_2e0 != 0) {
            lVar11 = 0;
            lVar17 = lStack_2e0;
            do {
              FUN_1000c54f0(lStack_2e8 + lVar11);
              lVar11 = lVar11 + 0x50;
              lVar17 = lVar17 + -1;
            } while (lVar17 != 0);
          }
          lStack_2e0 = 0;
          func_0x0001003afc60();
          lStack_2e8 = 0;
          uStack_2d8 = 0;
        }
        clear_tinfo_t(&uStack_338);
        goto code_r0x000100244b60;
      }
      if (uVar23 != param_6) {
        if ((bStack_290 & 0xf0) == 0xc0) {
          uVar7 = uStack_2d0._4_4_;
        }
        else {
          uVar7 = (uint)(bStack_290 & 0xf0);
        }
        if (uVar7 < 0x11) {
          uVar7 = getinf(99);
        }
        if (((uVar7 & 0xfffffff0) != 0x40) && ((uVar7 & 0xfffffff0) != 0xd0))
        goto code_r0x000100244aca;
      }
      lStack_328 = 0;
      uStack_320 = 0;
      uStack_318 = 0;
      lStack_288 = 0;
      lStack_280 = 0;
      uStack_278 = 0;
      uStack_270 = 0;
      lStack_268 = 0;
      lStack_260 = 0;
      uStack_258 = 0;
      cVar5 = FUN_100241200(&lStack_2e8);
      if (cVar5 != '\0') {
        FUN_1000d8f20(&lStack_2e8,param_6);
        uStack_230 = CONCAT44(uStack_230._4_4_,(int)uVar22);
        if (uVar23 < param_6) {
          puStack_250 = (undefined8 *)(uVar23 * 0x50);
          puVar21 = (undefined1 *)(uVar23 * 0x20 + param_5);
          do {
            puVar3 = puStack_250;
            switch(*puVar21) {
            case 2:
            case 6:
              bVar4 = getinf_flag(3,4);
              lStack_330 = ((ulonglong)bVar4 ^ 1) * 2 + 5;
              break;
            case 3:
              lStack_330 = 0x19;
              break;
            default:
              goto code_r0x000100244bc6;
            case 5:
            case 8:
            case 10:
              lStack_330 = 0;
              uStack_1f0 = (longlong *)(CONCAT44(uStack_1f0._4_4_,uVar14) | 8);
              func_0x0001000e1ce0(&lStack_330,7);
              uStack_1f0 = (longlong *)CONCAT44(uStack_1f0._4_4_,uVar14);
              break;
            case 7:
              lStack_330 = 0;
              uStack_1f0 = (longlong *)(CONCAT44(uStack_1f0._4_4_,uVar14) | 4);
              func_0x0001000e1ce0(&lStack_330,0);
              uStack_1f0 = (longlong *)CONCAT44(uStack_1f0._4_4_,uVar14);
              break;
            case 9:
              lStack_330 = 5;
            }
            uVar14 = 2;
            iVar6 = func_0x0001000e1ea0(0,lStack_330,0);
            puVar18 = (undefined4 *)((longlong)puVar3 + lStack_2e8);
            cleanup_argloc(puVar18);
            puVar3 = puStack_250;
            *puVar18 = 1;
            *(longlong *)(puVar18 + 2) = (longlong)iVar6;
            lVar17 = *(longlong *)(lStack_2e8 + 0x40 + (longlong)puStack_250);
            *(longlong *)(lStack_2e8 + 0x40 + (longlong)puStack_250) = lStack_330;
            lStack_330 = lVar17;
            clear_tinfo_t(&lStack_330);
            iVar6 = (int)uStack_230 + 1;
            uStack_230 = CONCAT44(uStack_230._4_4_,iVar6);
            puVar21 = puVar21 + 0x20;
            puStack_250 = puVar3 + 10;
          } while ((ulonglong)(longlong)iVar6 < param_6);
          uVar15 = uStack_1e8;
        }
        cVar5 = calc_varglocs(&lStack_2e8,&lStack_328,&lStack_288,uVar22 & 0xffffffff);
        lVar17 = lStack_2b0;
        if (cVar5 == '\0') {
          iVar6 = FUN_100190080(*(undefined8 *)(uVar15 + 0x668));
          if (uVar23 < param_6) {
            lVar11 = uVar23 * 0x50;
            do {
              puVar18 = (undefined4 *)(lStack_2e8 + lVar11);
              iVar8 = puVar18[2];
              cleanup_argloc(puVar18);
              *puVar18 = 1;
              *(longlong *)(puVar18 + 2) = lVar17;
              lVar17 = lVar17 + (iVar8 + -1 + iVar6 & -iVar6);
              uVar7 = (int)uVar22 + 1;
              uVar22 = (ulonglong)uVar7;
              lVar11 = lVar11 + 0x50;
            } while ((ulonglong)(longlong)(int)uVar7 < param_6);
          }
          lStack_2b0 = lVar17;
        }
      }
      lStack_248 = 0;
      uStack_240 = 0;
      uStack_238 = 0;
      FUN_10002c830(&lStack_288,lStack_2b0);
      lStack_198 = param_5;
      plStack_190 = &lStack_2e8;
      puStack_1a0 = &UNK_1019b1068;
      plStack_188 = &lStack_248;
      plStack_180 = &lStack_288;
      FUN_10023fa20(&puStack_1a0,param_6 & 0xffffffff);
      uVar15 = uStack_1e8;
      lVar17 = 0;
      iVar6 = 0;
      if (uStack_240 != 0) {
        uVar22 = 0;
        do {
          cVar5 = FUN_100240120(uVar15,&lStack_328,&lStack_288,uVar22 * 0x38 + lStack_248);
          if (cVar5 == '\0') {
            func_0x0001003b4090(0x617);
            puStack_1a0 = &UNK_1019b1010;
            lStack_198 = 0;
            FUN_10023f3a0(&lStack_248);
            if (lStack_268 != 0) {
              lStack_260 = 0;
              func_0x0001003afc60();
              lStack_268 = 0;
              uStack_258 = 0;
            }
            if (lStack_288 != 0) {
              lStack_280 = 0;
              func_0x0001003afc60();
              lStack_288 = 0;
              uStack_278 = 0;
            }
            if (lStack_328 != 0) {
              lVar17 = lStack_328;
              if (uStack_320 != 0) {
                lVar11 = 0;
                uVar15 = uStack_320;
                do {
                  if (*(longlong *)(lVar17 + 8 + lVar11) != 0) {
                    *(undefined8 *)(lVar17 + 0x10 + lVar11) = 0;
                    func_0x0001003afc60();
                    *(undefined8 *)(lVar17 + 8 + lVar11) = 0;
                    *(undefined8 *)(lVar17 + 0x18 + lVar11) = 0;
                    lVar17 = lStack_328;
                  }
                  lVar11 = lVar11 + 0x20;
                  uVar15 = uVar15 - 1;
                } while (uVar15 != 0);
              }
              uStack_320 = 0;
              func_0x0001003afc60(lVar17);
              lStack_328 = 0;
              uStack_318 = 0;
            }
            if (lStack_2a8 != 0) {
              uStack_2a0 = 0;
              func_0x0001003afc60();
              lStack_2a8 = 0;
              uStack_298 = 0;
            }
            cleanup_argloc(auStack_2c0);
            clear_tinfo_t(&uStack_2c8);
            if (lStack_2e8 != 0) {
              if (lStack_2e0 != 0) {
                lVar11 = 0;
                lVar17 = lStack_2e0;
                do {
                  FUN_1000c54f0(lStack_2e8 + lVar11);
                  lVar11 = lVar11 + 0x50;
                  lVar17 = lVar17 + -1;
                } while (lVar17 != 0);
              }
              lStack_2e0 = 0;
              func_0x0001003afc60();
              lStack_2e8 = 0;
              uStack_2d8 = 0;
            }
            clear_tinfo_t(&uStack_338);
            goto code_r0x000100244b60;
          }
          iVar6 = iVar6 + 1;
          uVar22 = (ulonglong)iVar6;
        } while (uVar22 < uStack_240);
      }
      puStack_250 = (undefined8 *)((ulonglong)puStack_250 & 0xffffffff00000000);
      lStack_310 = 0;
      uStack_308 = 0;
      uStack_300 = 0;
      uVar22 = getinf(0x44);
      if ((uVar22 & 1) == 0) {
        puStack_250 = (undefined8 *)func_0x0001000e1ea0(0,uStack_2c8,0);
        if (0 < (int)puStack_250) {
          puStack_228 = (undefined *)((ulonglong)puStack_228 & 0xffffffff00000000);
          plStack_220 = (longlong *)0x0;
          uStack_210 = 0;
          lStack_208 = 0;
          uStack_200 = 0;
          uStack_1f8 = 0;
          lVar11 = (longlong)(int)puStack_250;
          uStack_210 = qvector_reserve(&uStack_210,0,lVar11,1);
          func_0x0001015f0dcc(lStack_208 + uStack_210,0,lVar11 - lStack_208);
          lStack_208 = lVar11;
          copy_argloc(&puStack_228,auStack_2c0);
          uStack_218 = uStack_218 & 0xffffffff00000000;
          cVar5 = FUN_100240120(uVar15,&lStack_310,&lStack_288,&puStack_228);
          if (cVar5 == '\0') {
            func_0x0001003b4090(0x617);
            clear_tinfo_t(&uStack_1f8);
            if (uStack_210 != 0) {
              lStack_208 = 0;
              func_0x0001003afc60();
              uStack_210 = 0;
              uStack_200 = 0;
            }
            cleanup_argloc(&puStack_228);
            if (lStack_310 != 0) {
              lVar17 = lStack_310;
              if (uStack_308 != 0) {
                lVar11 = 0;
                uVar15 = uStack_308;
                do {
                  if (*(longlong *)(lVar17 + 8 + lVar11) != 0) {
                    *(undefined8 *)(lVar17 + 0x10 + lVar11) = 0;
                    func_0x0001003afc60();
                    *(undefined8 *)(lVar17 + 8 + lVar11) = 0;
                    *(undefined8 *)(lVar17 + 0x18 + lVar11) = 0;
                    lVar17 = lStack_310;
                  }
                  lVar11 = lVar11 + 0x20;
                  uVar15 = uVar15 - 1;
                } while (uVar15 != 0);
              }
              uStack_308 = 0;
              func_0x0001003afc60(lVar17);
              lStack_310 = 0;
              uStack_300 = 0;
            }
            puStack_1a0 = &UNK_1019b1010;
            lStack_198 = 0;
            if (lStack_248 != 0) {
              if (uStack_240 != 0) {
                lVar17 = 0;
                uVar15 = uStack_240;
                do {
                  FUN_10023f520(lStack_248 + lVar17);
                  lVar17 = lVar17 + 0x38;
                  uVar15 = uVar15 - 1;
                } while (uVar15 != 0);
              }
              uStack_240 = 0;
              func_0x0001003afc60();
              lStack_248 = 0;
              uStack_238 = 0;
            }
            if (lStack_268 != 0) {
              lStack_260 = 0;
              func_0x0001003afc60();
              lStack_268 = 0;
              uStack_258 = 0;
            }
            if (lStack_288 != 0) {
              lStack_280 = 0;
              func_0x0001003afc60();
              lStack_288 = 0;
              uStack_278 = 0;
            }
            if (lStack_328 != 0) {
              lVar17 = lStack_328;
              if (uStack_320 != 0) {
                lVar11 = 0;
                uVar15 = uStack_320;
                do {
                  if (*(longlong *)(lVar17 + 8 + lVar11) != 0) {
                    *(undefined8 *)(lVar17 + 0x10 + lVar11) = 0;
                    func_0x0001003afc60();
                    *(undefined8 *)(lVar17 + 8 + lVar11) = 0;
                    *(undefined8 *)(lVar17 + 0x18 + lVar11) = 0;
                    lVar17 = lStack_328;
                  }
                  lVar11 = lVar11 + 0x20;
                  uVar15 = uVar15 - 1;
                } while (uVar15 != 0);
              }
              uStack_320 = 0;
              func_0x0001003afc60(lVar17);
              lStack_328 = 0;
              uStack_318 = 0;
            }
            if (lStack_2a8 != 0) {
              uStack_2a0 = 0;
              func_0x0001003afc60();
              lStack_2a8 = 0;
              uStack_298 = 0;
            }
            cleanup_argloc(auStack_2c0);
            clear_tinfo_t(&uStack_2c8);
            if (lStack_2e8 != 0) {
              if (lStack_2e0 != 0) {
                lVar11 = 0;
                lVar17 = lStack_2e0;
                do {
                  FUN_1000c54f0(lStack_2e8 + lVar11);
                  lVar11 = lVar11 + 0x50;
                  lVar17 = lVar17 + -1;
                } while (lVar17 != 0);
              }
              lStack_2e0 = 0;
              func_0x0001003afc60();
              lStack_2e8 = 0;
              uStack_2d8 = 0;
            }
            clear_tinfo_t(&uStack_338);
            goto code_r0x000100244b60;
          }
          clear_tinfo_t(&uStack_1f8);
          if (uStack_210 != 0) {
            lStack_208 = 0;
            func_0x0001003afc60();
            uStack_210 = 0;
            uStack_200 = 0;
          }
          cleanup_argloc(&puStack_228);
        }
      }
      if ((_debug & 0x20000) != 0) {
        iVar6 = 0;
        if (uStack_320 != 0) {
          do {
            piVar12 = (int *)(lStack_328 + lVar17);
            puVar20 = &UNK_1019acd80;
            if (piVar12[1] != 0) {
              puVar20 = &UNK_1019b1088;
            }
            FUN_10004bc80(&UNK_1019b1090,
                          *(undefined8 *)
                           ((longlong)*piVar12 * 0x20 +
                           *(longlong *)(*(longlong *)(uVar15 + 0x250) + 0x38)),puVar20);
            FUN_1002415c0(*(undefined8 *)(piVar12 + 2),*(undefined8 *)(piVar12 + 4),&UNK_10198f3cf);
            iVar6 = iVar6 + 1;
            lVar17 = lVar17 + 0x20;
          } while ((ulonglong)(longlong)iVar6 < uStack_320);
        }
        if ((lStack_280 != 0) &&
           (FUN_1002415c0(lStack_288,lStack_280,&UNK_1019b10a0), lStack_260 != 0)) {
          FUN_1002415c0(lStack_268,lStack_260,&UNK_1019b10b0);
        }
      }
      lVar17 = 0;
      if (((uVar22 & 1) == 0) && (iVar6 = (*_callui)(0x440), iVar6 < 1)) {
        func_0x0001003b4090(0x615);
        if (lStack_310 != 0) {
          lVar17 = lStack_310;
          if (uStack_308 != 0) {
            lVar11 = 0;
            uVar15 = uStack_308;
            do {
              if (*(longlong *)(lVar17 + 8 + lVar11) != 0) {
                *(undefined8 *)(lVar17 + 0x10 + lVar11) = 0;
                func_0x0001003afc60();
                *(undefined8 *)(lVar17 + 8 + lVar11) = 0;
                *(undefined8 *)(lVar17 + 0x18 + lVar11) = 0;
                lVar17 = lStack_310;
              }
              lVar11 = lVar11 + 0x20;
              uVar15 = uVar15 - 1;
            } while (uVar15 != 0);
          }
          uStack_308 = 0;
          func_0x0001003afc60(lVar17);
          lStack_310 = 0;
          uStack_300 = 0;
        }
        puStack_1a0 = &UNK_1019b1010;
        lStack_198 = 0;
        FUN_10023f3a0(&lStack_248);
        if (lStack_268 != 0) {
          lStack_260 = 0;
          func_0x0001003afc60();
          lStack_268 = 0;
          uStack_258 = 0;
        }
        if (lStack_288 != 0) {
          lStack_280 = 0;
          func_0x0001003afc60();
          lStack_288 = 0;
          uStack_278 = 0;
        }
        if (lStack_328 != 0) {
          lVar17 = lStack_328;
          if (uStack_320 != 0) {
            lVar11 = 0;
            uVar15 = uStack_320;
            do {
              if (*(longlong *)(lVar17 + 8 + lVar11) != 0) {
                *(undefined8 *)(lVar17 + 0x10 + lVar11) = 0;
                func_0x0001003afc60();
                *(undefined8 *)(lVar17 + 8 + lVar11) = 0;
                *(undefined8 *)(lVar17 + 0x18 + lVar11) = 0;
                lVar17 = lStack_328;
              }
              lVar11 = lVar11 + 0x20;
              uVar15 = uVar15 - 1;
            } while (uVar15 != 0);
          }
          uStack_320 = 0;
          func_0x0001003afc60(lVar17);
          lStack_328 = 0;
          uStack_318 = 0;
        }
        if (lStack_2a8 != 0) {
          uStack_2a0 = 0;
          func_0x0001003afc60();
          lStack_2a8 = 0;
          uStack_298 = 0;
        }
        cleanup_argloc(auStack_2c0);
        clear_tinfo_t(&uStack_2c8);
        if (lStack_2e8 != 0) {
          if (lStack_2e0 != 0) {
            lVar11 = 0;
            lVar17 = lStack_2e0;
            do {
              FUN_1000c54f0(lStack_2e8 + lVar11);
              lVar11 = lVar11 + 0x50;
              lVar17 = lVar17 + -1;
            } while (lVar17 != 0);
          }
          lStack_2e0 = 0;
          func_0x0001003afc60();
          lStack_2e8 = 0;
          uStack_2d8 = 0;
        }
        clear_tinfo_t(&uStack_338);
        goto code_r0x000100244b60;
      }
      lStack_c0 = 0;
      uStack_b8 = 0;
      uStack_b0 = 0;
      uStack_a8 = 0xffffffff;
      uStack_a4 = 0;
      uStack_a0 = 0xffffffffffffffff;
      uStack_98 = 0;
      uStack_94 = 0;
      uStack_90 = 0;
      uStack_88 = 0;
      uStack_80 = 0;
      uStack_78 = 0;
      uStack_70 = 0;
      uStack_68 = 0;
      uStack_f8 = getinf(0x44);
      lStack_f0 = lStack_1c0;
      iStack_e8 = aiStack_2f8[0];
      plStack_e0 = &lStack_2e8;
      plStack_d8 = &lStack_328;
      plStack_d0 = &lStack_288;
      plStack_c8 = &lStack_310;
      iStack_f4 = (int)param_6;
      (*_callui)(0x452,&uStack_f8);
      lVar11 = lStack_f0;
      (*_callui)(0x3f7,aiStack_2f8[0]);
      if ((lVar11 == -1) || ((uStack_94 & 0xfffffff) == 2)) {
        if (uStack_b8 < 2) {
          if (puStack_1c8 != (undefined1 *)0x0) {
            FUN_100240680(&uStack_a8,puStack_1c8);
          }
          func_0x0001003b4090(0x5a);
          free_debug_event(&uStack_a8);
          if (lStack_c0 != 0) {
            uStack_b8 = 0;
            func_0x0001003afc60();
            lStack_c0 = 0;
            uStack_b0 = 0;
          }
          if (lStack_310 != 0) {
            lVar17 = lStack_310;
            if (uStack_308 != 0) {
              lVar11 = 0;
              uVar15 = uStack_308;
              do {
                if (*(longlong *)(lVar11 + 8 + lVar17) != 0) {
                  *(undefined8 *)(lVar11 + 0x10 + lVar17) = 0;
                  func_0x0001003afc60();
                  *(undefined8 *)(lVar11 + 8 + lVar17) = 0;
                  *(undefined8 *)(lVar11 + 0x18 + lVar17) = 0;
                  lVar17 = lStack_310;
                }
                lVar11 = lVar11 + 0x20;
                uVar15 = uVar15 - 1;
              } while (uVar15 != 0);
            }
            uStack_308 = 0;
            func_0x0001003afc60(lVar17);
            lStack_310 = 0;
            uStack_300 = 0;
          }
          puStack_1a0 = &UNK_1019b1010;
          lStack_198 = 0;
          FUN_10023f3a0(&lStack_248);
          if (lStack_268 != 0) {
            lStack_260 = 0;
            func_0x0001003afc60();
            lStack_268 = 0;
            uStack_258 = 0;
          }
          if (lStack_288 != 0) {
            lStack_280 = 0;
            func_0x0001003afc60();
            lStack_288 = 0;
            uStack_278 = 0;
          }
          if (lStack_328 != 0) {
            lVar17 = lStack_328;
            if (uStack_320 != 0) {
              lVar11 = 0;
              uVar15 = uStack_320;
              do {
                if (*(longlong *)(lVar11 + 8 + lVar17) != 0) {
                  *(undefined8 *)(lVar11 + 0x10 + lVar17) = 0;
                  func_0x0001003afc60();
                  *(undefined8 *)(lVar11 + 8 + lVar17) = 0;
                  *(undefined8 *)(lVar11 + 0x18 + lVar17) = 0;
                  lVar17 = lStack_328;
                }
                lVar11 = lVar11 + 0x20;
                uVar15 = uVar15 - 1;
              } while (uVar15 != 0);
            }
            uStack_320 = 0;
            func_0x0001003afc60(lVar17);
            lStack_328 = 0;
            uStack_318 = 0;
          }
          if (lStack_2a8 != 0) {
            uStack_2a0 = 0;
            func_0x0001003afc60();
            lStack_2a8 = 0;
            uStack_298 = 0;
          }
          cleanup_argloc(auStack_2c0);
          clear_tinfo_t(&uStack_2c8);
          if (lStack_2e8 != 0) {
            if (lStack_2e0 != 0) {
              lVar11 = 0;
              lVar17 = lStack_2e0;
              do {
                FUN_1000c54f0(lStack_2e8 + lVar11);
                lVar11 = lVar11 + 0x50;
                lVar17 = lVar17 + -1;
              } while (lVar17 != 0);
            }
            lStack_2e0 = 0;
            func_0x0001003afc60();
            lStack_2e8 = 0;
            uStack_2d8 = 0;
          }
          clear_tinfo_t(&uStack_338);
        }
        else {
          set_error_string(0,lStack_c0);
          func_0x0001003b4090(0x5c);
          free_debug_event(&uStack_a8);
          if (lStack_c0 != 0) {
            uStack_b8 = 0;
            func_0x0001003afc60();
            lStack_c0 = 0;
            uStack_b0 = 0;
          }
          if (lStack_310 != 0) {
            lVar17 = lStack_310;
            if (uStack_308 != 0) {
              lVar11 = 0;
              uVar15 = uStack_308;
              do {
                if (*(longlong *)(lVar11 + 8 + lVar17) != 0) {
                  *(undefined8 *)(lVar11 + 0x10 + lVar17) = 0;
                  func_0x0001003afc60();
                  *(undefined8 *)(lVar11 + 8 + lVar17) = 0;
                  *(undefined8 *)(lVar11 + 0x18 + lVar17) = 0;
                  lVar17 = lStack_310;
                }
                lVar11 = lVar11 + 0x20;
                uVar15 = uVar15 - 1;
              } while (uVar15 != 0);
            }
            uStack_308 = 0;
            func_0x0001003afc60(lVar17);
            lStack_310 = 0;
            uStack_300 = 0;
          }
          puStack_1a0 = &UNK_1019b1010;
          lStack_198 = 0;
          FUN_10023f3a0(&lStack_248);
          if (lStack_268 != 0) {
            lStack_260 = 0;
            func_0x0001003afc60();
            lStack_268 = 0;
            uStack_258 = 0;
          }
          if (lStack_288 != 0) {
            lStack_280 = 0;
            func_0x0001003afc60();
            lStack_288 = 0;
            uStack_278 = 0;
          }
          if (lStack_328 != 0) {
            lVar17 = lStack_328;
            if (uStack_320 != 0) {
              lVar11 = 0;
              uVar15 = uStack_320;
              do {
                if (*(longlong *)(lVar11 + 8 + lVar17) != 0) {
                  *(undefined8 *)(lVar11 + 0x10 + lVar17) = 0;
                  func_0x0001003afc60();
                  *(undefined8 *)(lVar11 + 8 + lVar17) = 0;
                  *(undefined8 *)(lVar11 + 0x18 + lVar17) = 0;
                  lVar17 = lStack_328;
                }
                lVar11 = lVar11 + 0x20;
                uVar15 = uVar15 - 1;
              } while (uVar15 != 0);
            }
            uStack_320 = 0;
            func_0x0001003afc60(lVar17);
            lStack_328 = 0;
            uStack_318 = 0;
          }
          if (lStack_2a8 != 0) {
            uStack_2a0 = 0;
            func_0x0001003afc60();
            lStack_2a8 = 0;
            uStack_298 = 0;
          }
          cleanup_argloc(auStack_2c0);
          clear_tinfo_t(&uStack_2c8);
          if (lStack_2e8 != 0) {
            if (lStack_2e0 != 0) {
              lVar11 = 0;
              lVar17 = lStack_2e0;
              do {
                FUN_1000c54f0(lStack_2e8 + lVar11);
                lVar11 = lVar11 + 0x50;
                lVar17 = lVar17 + -1;
              } while (lVar17 != 0);
            }
            lStack_2e0 = 0;
            func_0x0001003afc60();
            lStack_2e8 = 0;
            uStack_2d8 = 0;
          }
          clear_tinfo_t(&uStack_338);
        }
        goto code_r0x000100244b60;
      }
      if ((uVar22 & 1) != 0) {
        (*_callui)(0x43a,0,aiStack_2f8,0xffff);
        puVar21 = puStack_1c8;
        if (puStack_1c8 != (undefined1 *)0x0) {
          free_idcv(puStack_1c8);
          *puVar21 = 2;
          *(longlong *)(puVar21 + 8) = lVar11;
        }
        free_debug_event(&uStack_a8);
        if (lStack_c0 != 0) {
          uStack_b8 = 0;
          func_0x0001003afc60();
          lStack_c0 = 0;
          uStack_b0 = 0;
        }
        if (lStack_310 != 0) {
          lVar17 = lStack_310;
          if (uStack_308 != 0) {
            lVar11 = 0;
            uVar15 = uStack_308;
            do {
              if (*(longlong *)(lVar17 + 8 + lVar11) != 0) {
                *(undefined8 *)(lVar17 + 0x10 + lVar11) = 0;
                func_0x0001003afc60();
                *(undefined8 *)(lVar17 + 8 + lVar11) = 0;
                *(undefined8 *)(lVar17 + 0x18 + lVar11) = 0;
                lVar17 = lStack_310;
              }
              lVar11 = lVar11 + 0x20;
              uVar15 = uVar15 - 1;
            } while (uVar15 != 0);
          }
          uStack_308 = 0;
          func_0x0001003afc60(lVar17);
          lStack_310 = 0;
          uStack_300 = 0;
        }
        puStack_1a0 = &UNK_1019b1010;
        lStack_198 = 0;
        FUN_10023f3a0(&lStack_248);
        if (lStack_268 != 0) {
          lStack_260 = 0;
          func_0x0001003afc60();
          lStack_268 = 0;
          uStack_258 = 0;
        }
        if (lStack_288 != 0) {
          lStack_280 = 0;
          func_0x0001003afc60();
          lStack_288 = 0;
          uStack_278 = 0;
        }
        if (lStack_328 != 0) {
          lVar17 = lStack_328;
          if (uStack_320 != 0) {
            lVar11 = 0;
            uVar15 = uStack_320;
            do {
              if (*(longlong *)(lVar17 + 8 + lVar11) != 0) {
                *(undefined8 *)(lVar17 + 0x10 + lVar11) = 0;
                func_0x0001003afc60();
                *(undefined8 *)(lVar17 + 8 + lVar11) = 0;
                *(undefined8 *)(lVar17 + 0x18 + lVar11) = 0;
                lVar17 = lStack_328;
              }
              lVar11 = lVar11 + 0x20;
              uVar15 = uVar15 - 1;
            } while (uVar15 != 0);
          }
          uStack_320 = 0;
          func_0x0001003afc60(lVar17);
          lStack_328 = 0;
          uStack_318 = 0;
        }
        if (lStack_2a8 != 0) {
          uStack_2a0 = 0;
          func_0x0001003afc60();
          lStack_2a8 = 0;
          uStack_298 = 0;
        }
        cleanup_argloc(auStack_2c0);
        clear_tinfo_t(&uStack_2c8);
        if (lStack_2e8 != 0) {
          if (lStack_2e0 != 0) {
            lVar11 = 0;
            lVar17 = lStack_2e0;
            do {
              FUN_1000c54f0(lStack_2e8 + lVar11);
              lVar11 = lVar11 + 0x50;
              lVar17 = lVar17 + -1;
            } while (lVar17 != 0);
          }
          lStack_2e0 = 0;
          func_0x0001003afc60();
          lStack_2e8 = 0;
          uStack_2d8 = 0;
        }
        clear_tinfo_t(&uStack_338);
        goto code_r0x000100244b60;
      }
      if (((_debug & 0x20000) != 0) && (iVar6 = 0, uStack_308 != 0)) {
        do {
          piVar12 = (int *)(lStack_310 + lVar17);
          puVar20 = &UNK_1019acd80;
          if (piVar12[1] != 0) {
            puVar20 = &UNK_1019b1088;
          }
          FUN_10004bc80(&UNK_1019b10c0,
                        *(undefined8 *)
                         ((longlong)*piVar12 * 0x20 +
                         *(longlong *)(*(longlong *)(uVar15 + 0x250) + 0x38)),puVar20);
          FUN_1002415c0(*(undefined8 *)(piVar12 + 2),*(undefined8 *)(piVar12 + 4),&UNK_10198f3cf);
          iVar6 = iVar6 + 1;
          lVar17 = lVar17 + 0x20;
        } while ((ulonglong)(longlong)iVar6 < uStack_308);
      }
      lVar16 = 0;
      lStack_170 = param_5;
      plStack_168 = &lStack_2e8;
      puStack_178 = &UNK_1019b1078;
      plStack_160 = &lStack_328;
      uStack_158 = uVar15;
      lStack_150 = lVar11;
      invalidate_dbgmem_contents(0xffffffffffffffff);
      iVar6 = 0;
      lVar17 = plStack_168[1];
      if (0 < (longlong)(int)lVar17) {
        lVar19 = 0;
        do {
          lVar13 = *plStack_168 + lVar16;
          if ((*(byte *)(lVar13 + 0x48) & 3) == 0) {
            iVar8 = (**(code **)(puStack_178 + 8))
                              (&puStack_178,(longlong)iVar6 * 0x20 + lStack_170,lVar13,lVar13);
            iVar6 = iVar6 + 1;
          }
          else {
            puStack_228 = (undefined *)CONCAT71(puStack_228._1_7_,2);
            uStack_218 = 0;
            uStack_210 = 0;
            plStack_220 = (longlong *)0x0;
            idcv_object(&puStack_228,0);
            iVar8 = (**(code **)(puStack_178 + 8))(&puStack_178,&puStack_228,lVar13,lVar13);
            free_idcv(&puStack_228);
          }
          if (iVar8 != 0) break;
          lVar19 = lVar19 + 1;
          lVar16 = lVar16 + 0x50;
        } while (lVar19 < (int)lVar17);
      }
      puVar21 = puStack_1c8;
      uVar15 = uStack_1e8;
      uVar22 = 0;
      if (iVar6 != (int)param_6) goto code_r0x000100244bdb;
      iVar6 = (int)puStack_250;
      if ((0 < iVar6) && (puStack_1c8 != (undefined1 *)0x0)) {
        lStack_1e0 = 0;
        uStack_1d8 = 0;
        uStack_1d0 = 0;
        lStack_1b8 = 0;
        uStack_1b0 = 0;
        uStack_1a8 = 0;
        puStack_228 = &UNK_1019b1020;
        plStack_220 = &lStack_1b8;
        uStack_218 = uStack_1e8;
        iVar8 = for_all_arglocs(&puStack_228,auStack_2c0,(ulonglong)puStack_250 & 0xffffffff,0);
        puStack_228 = &UNK_101993c58;
        if (iVar8 == 0) {
          uStack_1d8 = 0;
          uVar22 = (ulonglong)iVar6;
          if (uStack_1d0 < uVar22) {
            lStack_1e0 = qvector_reserve(&lStack_1e0,lStack_1e0,uVar22,1);
          }
          func_0x0001015f0dcc(lStack_1e0 + uStack_1d8,0,uVar22 - uStack_1d8);
          bVar2 = true;
          iVar6 = 0;
          uStack_1d8 = uVar22;
          if (uStack_1b0 != 0) {
            lVar17 = 0;
            do {
              uVar22 = uStack_1d8;
              piVar12 = (int *)(lStack_1b8 + lVar17);
              if ((char)piVar12[4] == '\0') {
                if (uStack_1d8 < (ulonglong)(longlong)(piVar12[3] + piVar12[1])) {
                  if (under_debugger != '\0') {
                    pcVar1 = (code *)swi(3);
                    (*pcVar1)();
                    return;
                  }
                  interr(0x2b8);
                  goto code_r0x000100244b98;
                }
                cVar5 = FUN_1002412d0(*piVar12 + lVar11,piVar12[3] + lStack_1e0);
                if (cVar5 == '\0') {
                  bVar2 = false;
                  break;
                }
              }
              else {
                piStack_340 = piVar12 + 2;
                iStack_348 = *piVar12;
                FUN_100240d10(&lStack_1e0,piVar12[3],&uStack_2c8,&lStack_310);
              }
              iVar6 = iVar6 + 1;
              lVar17 = lVar17 + 0x14;
            } while ((ulonglong)(longlong)iVar6 < uStack_1b0);
            puVar21 = puStack_1c8;
          }
          if (lStack_1b8 != 0) {
            uStack_1b0 = 0;
            func_0x0001003afc60();
          }
          if (bVar2) {
            puStack_228 = &UNK_1019b0f90;
            plStack_220 = &lStack_1e0;
            uStack_218 = uStack_218 & 0xffffffffffffff00;
            uStack_140 = 0;
            uStack_138 = 0;
            ppuStack_130 = &puStack_228;
            uStack_128 = 0;
            uStack_120 = uRam0000000101fddb40;
            uStack_118 = 0;
            puStack_148 = &UNK_1019b0f60;
            lStack_110 = 0;
            uStack_108 = 0;
            lStack_110 = FUN_1015ef998(0x48);
            *(longlong *)lStack_110 = lStack_110;
            *(longlong *)(lStack_110 + 8) = lStack_110;
            *(longlong *)(lStack_110 + 0x10) = lStack_110;
            *(undefined2 *)(lStack_110 + 0x18) = 0x101;
            iStack_348 = 0;
            iVar6 = FUN_10023fcf0(&puStack_148,puVar21,&uStack_2c8,0);
            if (iVar6 == 0) {
              FUN_10023f2d0(&lStack_110,&lStack_110,*(undefined8 *)(lStack_110 + 8));
              func_0x0001015ef9d4(lStack_110,0x48);
            }
            else {
              iVar6 = func_0x0001003b4090(uStack_118);
              FUN_10023f2d0(&lStack_110,&lStack_110,*(undefined8 *)(lStack_110 + 8));
              func_0x0001015ef9d4(lStack_110,0x48);
              if (iVar6 != 0) {
                if (lStack_1e0 != 0) {
                  uStack_1d8 = 0;
                  func_0x0001003afc60();
                }
                goto code_r0x0001002442c7;
              }
            }
            if (lStack_1e0 != 0) {
              uStack_1d8 = 0;
              func_0x0001003afc60();
            }
            goto code_r0x0001002442c7;
          }
        }
        else {
code_r0x000100244b98:
          if (lStack_1b8 != 0) {
            uStack_1b0 = uVar22;
            func_0x0001003afc60();
          }
        }
        if (under_debugger != '\0') {
          pcVar1 = (code *)swi(3);
          (*pcVar1)();
          return;
        }
        interr(0x2b9);
code_r0x000100244bc6:
        if (under_debugger != '\0') {
          pcVar1 = (code *)swi(3);
          (*pcVar1)();
          return;
        }
        interr(0x19);
code_r0x000100244bdb:
        if (under_debugger == '\0') {
          interr(0x44e);
          pcVar1 = (code *)swi(3);
          (*pcVar1)();
          return;
        }
        pcVar1 = (code *)swi(3);
        (*pcVar1)();
        return;
      }
code_r0x0001002442c7:
      if (((*(ulonglong *)(*(longlong *)(uVar15 + 0x250) + 0x20) & 0x100000000000) == 0) ||
         (iVar6 = (*_callui)(0x453,aiStack_2f8[0]), 0 < iVar6)) {
        puStack_178 = &UNK_1019b1010;
        lStack_170 = 0;
        free_debug_event(&uStack_a8);
        if (lStack_c0 != 0) {
          uStack_b8 = 0;
          func_0x0001003afc60();
          lStack_c0 = 0;
          uStack_b0 = 0;
        }
        if (lStack_310 != 0) {
          lVar17 = lStack_310;
          if (uStack_308 != 0) {
            lVar11 = 0;
            uVar15 = uStack_308;
            do {
              if (*(longlong *)(lVar11 + 8 + lVar17) != 0) {
                *(undefined8 *)(lVar11 + 0x10 + lVar17) = 0;
                func_0x0001003afc60();
                *(undefined8 *)(lVar11 + 8 + lVar17) = 0;
                *(undefined8 *)(lVar11 + 0x18 + lVar17) = 0;
                lVar17 = lStack_310;
              }
              lVar11 = lVar11 + 0x20;
              uVar15 = uVar15 - 1;
            } while (uVar15 != 0);
          }
          uStack_308 = 0;
          func_0x0001003afc60(lVar17);
          lStack_310 = 0;
          uStack_300 = 0;
        }
        puStack_1a0 = &UNK_1019b1010;
        lStack_198 = 0;
        FUN_10023f3a0(&lStack_248);
        if (lStack_268 != 0) {
          lStack_260 = 0;
          func_0x0001003afc60();
          lStack_268 = 0;
          uStack_258 = 0;
        }
        if (lStack_288 != 0) {
          lStack_280 = 0;
          func_0x0001003afc60();
          lStack_288 = 0;
          uStack_278 = 0;
        }
        if (lStack_328 != 0) {
          lVar17 = lStack_328;
          if (uStack_320 != 0) {
            lVar11 = 0;
            uVar15 = uStack_320;
            do {
              if (*(longlong *)(lVar11 + 8 + lVar17) != 0) {
                *(undefined8 *)(lVar11 + 0x10 + lVar17) = 0;
                func_0x0001003afc60();
                *(undefined8 *)(lVar11 + 8 + lVar17) = 0;
                *(undefined8 *)(lVar11 + 0x18 + lVar17) = 0;
                lVar17 = lStack_328;
              }
              lVar11 = lVar11 + 0x20;
              uVar15 = uVar15 - 1;
            } while (uVar15 != 0);
          }
          uStack_320 = 0;
          func_0x0001003afc60(lVar17);
          lStack_328 = 0;
          uStack_318 = 0;
        }
        if (lStack_2a8 != 0) {
          uStack_2a0 = 0;
          func_0x0001003afc60();
          lStack_2a8 = 0;
          uStack_298 = 0;
        }
        cleanup_argloc(auStack_2c0);
        clear_tinfo_t(&uStack_2c8);
        if (lStack_2e8 != 0) {
          if (lStack_2e0 != 0) {
            lVar11 = 0;
            lVar17 = lStack_2e0;
            do {
              FUN_1000c54f0(lStack_2e8 + lVar11);
              lVar11 = lVar11 + 0x50;
              lVar17 = lVar17 + -1;
            } while (lVar17 != 0);
          }
          lStack_2e0 = 0;
          func_0x0001003afc60();
          lStack_2e8 = 0;
          uStack_2d8 = 0;
        }
        clear_tinfo_t(&uStack_338);
      }
      else {
        func_0x0001003b4090(0x5b);
        puStack_178 = &UNK_1019b1010;
        lStack_170 = 0;
        free_debug_event(&uStack_a8);
        if (lStack_c0 != 0) {
          uStack_b8 = 0;
          func_0x0001003afc60();
          lStack_c0 = 0;
          uStack_b0 = 0;
        }
        if (lStack_310 != 0) {
          lVar17 = lStack_310;
          if (uStack_308 != 0) {
            lVar11 = 0;
            uVar15 = uStack_308;
            do {
              if (*(longlong *)(lVar17 + 8 + lVar11) != 0) {
                *(undefined8 *)(lVar17 + 0x10 + lVar11) = 0;
                func_0x0001003afc60();
                *(undefined8 *)(lVar17 + 8 + lVar11) = 0;
                *(undefined8 *)(lVar17 + 0x18 + lVar11) = 0;
                lVar17 = lStack_310;
              }
              lVar11 = lVar11 + 0x20;
              uVar15 = uVar15 - 1;
            } while (uVar15 != 0);
          }
          uStack_308 = 0;
          func_0x0001003afc60(lVar17);
          lStack_310 = 0;
          uStack_300 = 0;
        }
        puStack_1a0 = &UNK_1019b1010;
        lStack_198 = 0;
        if (lStack_248 != 0) {
          if (uStack_240 != 0) {
            lVar17 = 0;
            uVar15 = uStack_240;
            do {
              FUN_10023f520(lStack_248 + lVar17);
              lVar17 = lVar17 + 0x38;
              uVar15 = uVar15 - 1;
            } while (uVar15 != 0);
          }
          uStack_240 = 0;
          func_0x0001003afc60();
          lStack_248 = 0;
          uStack_238 = 0;
        }
        if (lStack_268 != 0) {
          lStack_260 = 0;
          func_0x0001003afc60();
          lStack_268 = 0;
          uStack_258 = 0;
        }
        if (lStack_288 != 0) {
          lStack_280 = 0;
          func_0x0001003afc60();
          lStack_288 = 0;
          uStack_278 = 0;
        }
        if (lStack_328 != 0) {
          lVar17 = lStack_328;
          if (uStack_320 != 0) {
            lVar11 = 0;
            uVar15 = uStack_320;
            do {
              if (*(longlong *)(lVar11 + 8 + lVar17) != 0) {
                *(undefined8 *)(lVar11 + 0x10 + lVar17) = 0;
                func_0x0001003afc60();
                *(undefined8 *)(lVar11 + 8 + lVar17) = 0;
                *(undefined8 *)(lVar11 + 0x18 + lVar17) = 0;
                lVar17 = lStack_328;
              }
              lVar11 = lVar11 + 0x20;
              uVar15 = uVar15 - 1;
            } while (uVar15 != 0);
          }
          uStack_320 = 0;
          func_0x0001003afc60(lVar17);
          lStack_328 = 0;
          uStack_318 = 0;
        }
        if (lStack_2a8 != 0) {
          uStack_2a0 = 0;
          func_0x0001003afc60();
          lStack_2a8 = 0;
          uStack_298 = 0;
        }
        cleanup_argloc(auStack_2c0);
        clear_tinfo_t(&uStack_2c8);
        if (lStack_2e8 != 0) {
          if (lStack_2e0 != 0) {
            lVar11 = 0;
            lVar17 = lStack_2e0;
            do {
              FUN_1000c54f0(lStack_2e8 + lVar11);
              lVar11 = lVar11 + 0x50;
              lVar17 = lVar17 + -1;
            } while (lVar17 != 0);
          }
          lStack_2e0 = 0;
          func_0x0001003afc60();
          lStack_2e8 = 0;
          uStack_2d8 = 0;
        }
        clear_tinfo_t(&uStack_338);
      }
      goto code_r0x000100244b60;
    }
    uVar10 = 0x614;
  }
  else {
    uVar10 = 0x5e;
  }
  func_0x0001003b4090(uVar10);
code_r0x000100244b60:
  FUN_1015efaf0(uStack_58 ^ (ulonglong)auStack_368);
  return;
}

