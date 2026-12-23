// requested: find_func_bounds
// resolved: find_func_bounds @ 1002234b0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void find_func_bounds(longlong *param_1,uint param_2)

{
  longlong lVar1;
  code *pcVar2;
  char cVar3;
  uint uVar4;
  int iVar5;
  longlong lVar6;
  longlong *plVar7;
  ulonglong *puVar8;
  ulonglong uVar9;
  undefined8 *puVar10;
  undefined8 uVar11;
  longlong *plVar12;
  longlong *plVar13;
  longlong *plVar14;
  longlong *plVar15;
  longlong *plVar16;
  longlong *plVar17;
  undefined4 uVar18;
  undefined1 auStack_2b8 [32];
  undefined4 uStack_298;
  uint uStack_294;
  longlong *plStack_290;
  longlong *plStack_288;
  longlong lStack_280;
  longlong *plStack_278;
  longlong lStack_270;
  longlong *plStack_268;
  uint uStack_260;
  undefined4 uStack_25c;
  longlong *plStack_248;
  longlong lStack_240;
  longlong *plStack_238;
  longlong *plStack_230;
  longlong *plStack_228;
  longlong **pplStack_220;
  undefined8 uStack_218;
  longlong **pplStack_210;
  undefined8 uStack_208;
  longlong **pplStack_200;
  undefined8 uStack_1f8;
  longlong **pplStack_1f0;
  undefined8 uStack_1e8;
  undefined1 auStack_1e0 [16];
  longlong *plStack_1d0;
  uint uStack_1c8;
  undefined4 uStack_1c4;
  char cStack_1bf;
  undefined8 uStack_1b8;
  undefined8 uStack_1b0;
  undefined8 uStack_1a8;
  undefined8 uStack_1a0;
  undefined4 uStack_198;
  undefined8 uStack_190;
  undefined8 uStack_188;
  undefined8 uStack_180;
  undefined8 uStack_178;
  undefined4 uStack_170;
  undefined8 uStack_168;
  undefined8 uStack_160;
  undefined8 uStack_158;
  undefined8 uStack_150;
  undefined4 uStack_148;
  undefined8 uStack_140;
  undefined8 uStack_138;
  undefined8 uStack_130;
  undefined8 uStack_128;
  undefined4 uStack_120;
  undefined8 uStack_118;
  undefined8 uStack_110;
  undefined8 uStack_108;
  undefined8 uStack_100;
  undefined4 uStack_f8;
  undefined8 uStack_f0;
  undefined8 uStack_e8;
  undefined8 uStack_e0;
  undefined8 uStack_d8;
  undefined4 uStack_d0;
  undefined8 uStack_c8;
  undefined8 uStack_c0;
  undefined8 uStack_b8;
  undefined8 uStack_b0;
  undefined4 uStack_a8;
  undefined8 uStack_a0;
  undefined8 uStack_98;
  undefined8 uStack_90;
  undefined8 uStack_88;
  undefined4 uStack_80;
  undefined8 uStack_78;
  undefined8 uStack_70;
  undefined8 uStack_68;
  undefined8 uStack_60;
  undefined4 uStack_58;
  ulonglong uStack_48;
  
                    /* 0x2234b0  449  find_func_bounds */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  uStack_48 = _DAT_101fb7140 ^ (ulonglong)auStack_2b8;
  uStack_294 = param_2;
  plStack_230 = param_1;
  if (param_1 != (longlong *)0x0) {
    plVar16 = (longlong *)*param_1;
    lVar6 = FUN_10013ab00(lVar1 + 0x538,plVar16);
    if (lVar6 != 0) {
      plVar17 = *(longlong **)(lVar6 + 8);
      if ((param_2 & 2) == 0) {
        plVar7 = (longlong *)FUN_10013ab00(lVar1 + 0x588,plVar16);
        if (plVar7 != (longlong *)0x0) {
          if ((param_2 & 4) == 0) {
            *param_1 = *plVar7;
            param_1[1] = plVar7[1];
          }
          uStack_298 = 2;
          FUN_10004bce0(0x38,&uStack_298,param_1,plVar17);
          goto code_r0x00010021a0d0;
        }
        puVar8 = (ulonglong *)FUN_10006dff0(lVar1,plVar16);
        if (puVar8 != (ulonglong *)0x0) {
          if ((longlong *)*puVar8 < plVar17) {
            plVar17 = (longlong *)*puVar8;
          }
        }
        plVar7 = (longlong *)FUN_1000ef5d0(lVar1,(longlong)plVar16 + 1,0x1e);
        if ((plVar7 != (longlong *)0xffffffffffffffff) && (plVar7 < plVar17)) {
          plVar17 = plVar7;
        }
      }
      if ((param_2 & 4) != 0) {
        plVar7 = (longlong *)param_1[1];
        if (plVar7 == (longlong *)0xffffffffffffffff) goto code_r0x00010021a0d0;
        if (plVar7 < plVar17) {
          plVar17 = plVar7;
        }
      }
      uVar18 = 0;
      plStack_278 = (longlong *)0x0;
      lStack_270 = 0;
      plStack_278 = (longlong *)FUN_1015ef998(0x28);
      *plStack_278 = (longlong)plStack_278;
      plStack_278[1] = (longlong)plStack_278;
      plStack_278[2] = (longlong)plStack_278;
      *(undefined2 *)(plStack_278 + 3) = 0x101;
      plStack_288 = (longlong *)0x0;
      lStack_280 = 0;
      plStack_288 = (longlong *)FUN_1015ef998(0x28);
      *plStack_288 = (longlong)plStack_288;
      plStack_288[1] = (longlong)plStack_288;
      plStack_288[2] = (longlong)plStack_288;
      *(undefined2 *)(plStack_288 + 3) = 0x101;
      plStack_248 = (longlong *)0x0;
      lStack_240 = 0;
      plStack_248 = (longlong *)FUN_1015ef998(0x28);
      *plStack_248 = (longlong)plStack_248;
      plStack_248[1] = (longlong)plStack_248;
      plStack_248[2] = (longlong)plStack_248;
      *(undefined2 *)(plStack_248 + 3) = 0x101;
      plVar7 = plVar16;
      plStack_290 = plVar16;
      plStack_238 = plVar16;
      plStack_228 = plVar16;
      do {
        uVar9 = FUN_10006d8f0(lVar1,plVar16,4);
        do {
          if (((uint)uVar9 & 0x600) == 0x600) {
            iVar5 = func_0x00010007c820(plVar16);
            uVar4 = iVar5 - (int)plVar16;
          }
          else {
            uStack_1b8 = 0xffffffffffffffff;
            uStack_1b0 = 0xffffffffffffffff;
            uStack_1a8 = 0xffffffffffffffff;
            uStack_1a0 = 0;
            uStack_198 = 0;
            uStack_190 = 0;
            uStack_188 = 0;
            uStack_180 = 0;
            uStack_178 = 0;
            uStack_170 = 0;
            uStack_168 = 0;
            uStack_160 = 0;
            uStack_158 = 0;
            uStack_150 = 0;
            uStack_148 = 0;
            uStack_140 = 0;
            uStack_138 = 0;
            uStack_130 = 0;
            uStack_128 = 0;
            uStack_120 = 0;
            uStack_118 = 0;
            uStack_110 = 0;
            uStack_108 = 0;
            uStack_100 = 0;
            uStack_f8 = 0;
            uStack_f0 = 0;
            uStack_e8 = 0;
            uStack_e0 = 0;
            uStack_d8 = 0;
            uStack_d0 = 0;
            uStack_c8 = 0;
            uStack_c0 = 0;
            uStack_b8 = 0;
            uStack_b0 = 0;
            uStack_a8 = 0;
            uStack_a0 = 0;
            uStack_98 = 0;
            uStack_90 = 0;
            uStack_88 = 0;
            uStack_80 = 0;
            uStack_78 = 0;
            uStack_70 = 0;
            uStack_68 = 0;
            uStack_60 = 0;
            uStack_58 = 0;
            if ((((uVar9 & 0x600) != 0) || ((param_2 & 1) == 0)) ||
               (uVar4 = FUN_1000b6a80(lVar1,plVar16,&uStack_1b8), uVar4 == 0))
            goto code_r0x000100219fae;
            uVar9 = FUN_10006d8f0(lVar1,plVar16,4);
          }
          plVar12 = plStack_288;
          if ((uVar9 >> 0xc & 1) != 0) {
            plStack_268 = (longlong *)plStack_288[1];
            uStack_260 = 0;
            plVar13 = plStack_288;
            if (*(char *)((longlong)plStack_268 + 0x19) == '\0') {
              plVar15 = plStack_268;
              do {
                plStack_268 = plVar15;
                if ((longlong *)plStack_268[4] < plVar16) {
                  plVar14 = plStack_268 + 2;
                }
                else {
                  plVar14 = plStack_268;
                  plVar13 = plStack_268;
                }
                uStack_260 = (uint)(plVar16 <= (longlong *)plStack_268[4]);
                plVar15 = (longlong *)*plVar14;
              } while (*(char *)(*plVar14 + 0x19) == '\0');
            }
            uStack_25c = uStack_1c4;
            if ((*(char *)((longlong)plVar13 + 0x19) != '\0') || (plVar16 < (longlong *)plVar13[4]))
            {
              if (lStack_280 == 0x666666666666666) goto code_r0x00010021a100;
              pplStack_220 = &plStack_288;
              uStack_218 = 0;
              puVar10 = (undefined8 *)FUN_1015ef998(0x28);
              puVar10[4] = plVar16;
              *puVar10 = plVar12;
              puVar10[1] = plVar12;
              puVar10[2] = plVar12;
              *(undefined2 *)(puVar10 + 3) = 0;
              uStack_218 = 0;
              func_0x00010002b020(&plStack_288,&plStack_268,puVar10);
            }
          }
          cVar3 = xrefblk_t_first_from(&plStack_1d0,plVar16,5);
          while (cVar3 != '\0') {
            plVar12 = (longlong *)CONCAT44(uStack_1c4,uStack_1c8);
            plStack_268 = plVar12;
            if (plVar12 < plVar17) {
              if (plStack_228 <= plVar12) {
                if (((byte)(cStack_1bf - 0x10U) < 2) ||
                   (cVar3 = FUN_1000ad440(lVar1,plVar12), cVar3 != '\0')) {
                  if (plVar16 < plVar12) {
                    plVar17 = plVar12;
                  }
                }
                else {
                  plVar13 = (longlong *)plStack_288[1];
                  cVar3 = *(char *)((longlong)plVar13 + 0x19);
                  plVar15 = plStack_288;
                  while (cVar3 == '\0') {
                    if ((longlong *)plVar13[4] < plVar12) {
                      plVar13 = plVar13 + 2;
                    }
                    else {
                      plVar15 = plVar13;
                    }
                    plVar13 = (longlong *)*plVar13;
                    cVar3 = *(char *)((longlong)plVar13 + 0x19);
                  }
                  if ((*(char *)((longlong)plVar15 + 0x19) != '\0') ||
                     (plVar12 < (longlong *)plVar15[4])) {
                    plVar15 = plStack_288;
                  }
                  if (plVar15 == plStack_288) {
                    cVar3 = FUN_100218fc0(plStack_238,plVar7,plVar16,plVar12);
                    plVar13 = plStack_248;
                    if (cVar3 == '\0') {
                      FUN_1000617a0(&plStack_278,auStack_1e0,&plStack_268);
                    }
                    else {
                      plStack_268 = (longlong *)plStack_248[1];
                      uStack_260 = 0;
                      plVar7 = plStack_248;
                      if (*(char *)((longlong)plStack_268 + 0x19) == '\0') {
                        plVar15 = plStack_268;
                        do {
                          plStack_268 = plVar15;
                          if (plVar12 <= (longlong *)plStack_268[4]) {
                            plVar14 = plStack_268;
                            plVar7 = plStack_268;
                          }
                          else {
                            plVar14 = plStack_268 + 2;
                          }
                          uStack_260 = (uint)(plVar12 <= (longlong *)plStack_268[4]);
                          plVar15 = (longlong *)*plVar14;
                        } while (*(char *)(*plVar14 + 0x19) == '\0');
                      }
                      uStack_25c = uStack_1c4;
                      if ((*(char *)((longlong)plVar7 + 0x19) != '\0') ||
                         (plVar12 < (longlong *)plVar7[4])) {
                        if (lStack_240 == 0x666666666666666) goto code_r0x00010021a100;
                        pplStack_210 = &plStack_248;
                        uStack_208 = 0;
                        puVar10 = (undefined8 *)FUN_1015ef998(0x28);
                        puVar10[4] = plVar12;
                        *puVar10 = plVar13;
                        puVar10[1] = plVar13;
                        puVar10[2] = plVar13;
                        *(undefined2 *)(puVar10 + 3) = 0;
                        uStack_208 = 0;
                        func_0x00010002b020(&plStack_248,&plStack_268,puVar10);
                      }
                      plVar7 = plStack_290;
                    }
                  }
                }
              }
            }
            cVar3 = func_0x0001000b5690(&plStack_1d0);
          }
          plVar16 = (longlong *)((longlong)plVar16 + (ulonglong)uVar4);
          if (plVar17 <= plVar16) {
            plVar16 = plVar17;
            goto code_r0x000100219fa8;
          }
          uVar9 = FUN_10006d8f0(lVar1,plVar16,4);
          if (((uVar9 >> 0xc & 1) != 0) && (cVar3 = FUN_1000ad440(lVar1,plVar16), cVar3 != '\0')) {
            plVar17 = plVar16;
            goto code_r0x000100219fa8;
          }
          param_2 = uStack_294;
        } while ((uVar9 >> 0x10 & 1) != 0);
        if (plVar7 < plVar16) {
          plVar7 = plVar16;
        }
        plStack_290 = plVar7;
        do {
          while( true ) {
            do {
              plVar16 = plStack_290;
              if (lStack_270 == 0) {
                plVar7 = (longlong *)*plStack_248;
                if (plVar7 == plStack_248) goto code_r0x000100219fa8;
                do {
                  cVar3 = FUN_100218fc0(plStack_238,plVar16,0xffffffffffffffff,plVar7[4]);
                  if (cVar3 == '\0') {
                    cVar3 = FUN_1000ad440(lVar1,plVar7[4]);
                    plVar12 = plStack_278;
                    if (cVar3 == '\0') {
                      plStack_268 = (longlong *)plStack_278[1];
                      uStack_260 = 0;
                      plVar13 = plStack_278;
                      if (*(char *)((longlong)plStack_268 + 0x19) == '\0') {
                        plVar15 = plStack_268;
                        do {
                          plStack_268 = plVar15;
                          if ((ulonglong)plStack_268[4] < (ulonglong)plVar7[4]) {
                            plVar14 = plStack_268 + 2;
                          }
                          else {
                            plVar14 = plStack_268;
                            plVar13 = plStack_268;
                          }
                          uStack_260 = (uint)((ulonglong)plVar7[4] <= (ulonglong)plStack_268[4]);
                          plVar15 = (longlong *)*plVar14;
                        } while (*(char *)(*plVar14 + 0x19) == '\0');
                      }
                      uStack_25c = uStack_1c4;
                      if ((*(char *)((longlong)plVar13 + 0x19) != '\0') ||
                         ((ulonglong)plVar7[4] < (ulonglong)plVar13[4])) {
                        if (lStack_270 == 0x666666666666666) goto code_r0x00010021a0fa;
                        pplStack_200 = &plStack_278;
                        uStack_1f8 = 0;
                        puVar10 = (undefined8 *)FUN_1015ef998(0x28);
                        puVar10[4] = plVar7[4];
                        *puVar10 = plVar12;
                        puVar10[1] = plVar12;
                        puVar10[2] = plVar12;
                        *(undefined2 *)(puVar10 + 3) = 0;
                        uStack_1f8 = 0;
                        func_0x00010002b020(&plStack_278,&plStack_268,puVar10);
                      }
                    }
                    plVar12 = (longlong *)plVar7[2];
                    if (*(char *)((longlong)plVar12 + 0x19) == '\0') {
                      cVar3 = *(char *)(*plVar12 + 0x19);
                      plVar13 = (longlong *)*plVar12;
                      while (cVar3 == '\0') {
                        cVar3 = *(char *)(*plVar13 + 0x19);
                        plVar12 = plVar13;
                        plVar13 = (longlong *)*plVar13;
                      }
                    }
                    else {
                      cVar3 = *(char *)(plVar7[1] + 0x19);
                      plVar15 = (longlong *)plVar7[1];
                      plVar13 = plVar7;
                      while ((plVar12 = plVar15, cVar3 == '\0' &&
                             (plVar13 == (longlong *)plVar12[2]))) {
                        cVar3 = *(char *)(plVar12[1] + 0x19);
                        plVar15 = (longlong *)plVar12[1];
                        plVar13 = plVar12;
                      }
                    }
                    uVar11 = FUN_10002ac30(&plStack_248,plVar7);
                    func_0x0001015ef9d4(uVar11,0x28);
                  }
                  else {
                    plVar12 = (longlong *)plVar7[2];
                    if (*(char *)((longlong)plVar12 + 0x19) == '\0') {
                      cVar3 = *(char *)(*plVar12 + 0x19);
                      plVar7 = (longlong *)*plVar12;
                      while (cVar3 == '\0') {
                        cVar3 = *(char *)(*plVar7 + 0x19);
                        plVar12 = plVar7;
                        plVar7 = (longlong *)*plVar7;
                      }
                    }
                    else {
                      cVar3 = *(char *)(plVar7[1] + 0x19);
                      plVar13 = (longlong *)plVar7[1];
                      while ((plVar12 = plVar13, cVar3 == '\0' && (plVar7 == (longlong *)plVar12[2])
                             )) {
                        cVar3 = *(char *)(plVar12[1] + 0x19);
                        plVar13 = (longlong *)plVar12[1];
                        plVar7 = plVar12;
                      }
                    }
                  }
                  plVar7 = plVar12;
                } while (plVar12 != plStack_248);
                if (lStack_270 == 0) goto code_r0x000100219fa8;
                plVar7 = plStack_290;
              }
              plVar16 = *(longlong **)(*plStack_278 + 0x20);
              plVar12 = (longlong *)plStack_278[1];
              cVar3 = *(char *)((longlong)plVar12 + 0x19);
              plVar13 = plStack_278;
              plVar15 = plStack_278;
              while (cVar3 == '\0') {
                if ((longlong *)plVar12[4] < plVar16) {
                  plVar12 = plVar12 + 2;
                }
                else {
                  if ((*(char *)((longlong)plVar15 + 0x19) != '\0') &&
                     (plVar16 < (longlong *)plVar12[4])) {
                    plVar15 = plVar12;
                  }
                  plVar13 = plVar12;
                }
                plVar12 = (longlong *)*plVar12;
                cVar3 = *(char *)((longlong)plVar12 + 0x19);
              }
              plVar12 = plStack_278 + 1;
              if (*(char *)((longlong)plVar15 + 0x19) == '\0') {
                plVar12 = plVar15;
              }
              cVar3 = *(char *)(*plVar12 + 0x19);
              plVar12 = (longlong *)*plVar12;
              while (cVar3 == '\0') {
                if (plVar16 < (longlong *)plVar12[4]) {
                  plVar14 = (longlong *)*plVar12;
                  plVar15 = plVar12;
                }
                else {
                  plVar14 = (longlong *)plVar12[2];
                }
                plVar12 = plVar14;
                cVar3 = *(char *)((longlong)plVar14 + 0x19);
              }
              FUN_1000eba00(&plStack_278,plVar13,plVar15);
            } while (plVar17 <= plVar16);
            cVar3 = FUN_1000ad440(lVar1,plVar16);
            plVar12 = plStack_288;
            if (cVar3 == '\0') break;
            plVar17 = plVar16;
            if (plVar16 < plVar7) {
              plVar7 = plVar16;
              plStack_290 = plVar16;
            }
          }
          plVar13 = (longlong *)plStack_288[1];
          cVar3 = *(char *)((longlong)plVar13 + 0x19);
          plVar15 = plStack_288;
          while (cVar3 == '\0') {
            if ((longlong *)plVar13[4] < plVar16) {
              plVar13 = plVar13 + 2;
            }
            else {
              plVar15 = plVar13;
            }
            plVar13 = (longlong *)*plVar13;
            cVar3 = *(char *)((longlong)plVar13 + 0x19);
          }
          if ((*(char *)((longlong)plVar15 + 0x19) != '\0') || (plVar16 < (longlong *)plVar15[4])) {
            plVar15 = plStack_288;
          }
        } while (plVar15 != plStack_288);
        plStack_1d0 = (longlong *)plStack_288[1];
        uStack_1c8 = 0;
        plVar13 = plStack_288;
        if (*(char *)((longlong)plStack_1d0 + 0x19) == '\0') {
          plVar15 = plStack_1d0;
          do {
            plStack_1d0 = plVar15;
            if ((longlong *)plStack_1d0[4] < plVar16) {
              plVar14 = plStack_1d0 + 2;
            }
            else {
              plVar14 = plStack_1d0;
              plVar13 = plStack_1d0;
            }
            uStack_1c8 = (uint)(plVar16 <= (longlong *)plStack_1d0[4]);
            plVar15 = (longlong *)*plVar14;
          } while (*(char *)(*plVar14 + 0x19) == '\0');
        }
        if ((*(char *)((longlong)plVar13 + 0x19) != '\0') ||
           (param_2 = uStack_294, plVar16 < (longlong *)plVar13[4])) {
          if (lStack_280 == 0x666666666666666) {
code_r0x00010021a0fa:
            FUN_10002b360();
code_r0x00010021a100:
            FUN_10002b360();
            pcVar2 = (code *)swi(3);
            (*pcVar2)();
            return;
          }
          pplStack_1f0 = &plStack_288;
          uStack_1e8 = 0;
          puVar10 = (undefined8 *)FUN_1015ef998(0x28);
          puVar10[4] = plVar16;
          *puVar10 = plVar12;
          puVar10[1] = plVar12;
          puVar10[2] = plVar12;
          *(undefined2 *)(puVar10 + 3) = 0;
          uStack_1e8 = 0;
          plStack_268 = plStack_1d0;
          uStack_260 = uStack_1c8;
          uStack_25c = uStack_1c4;
          func_0x00010002b020(&plStack_288,&plStack_268,puVar10);
          param_2 = uStack_294;
        }
      } while( true );
    }
  }
  goto code_r0x00010021a0d0;
code_r0x000100219fa8:
  uVar18 = 1;
code_r0x000100219fae:
  if ((uStack_294 & 4) == 0) {
    *plStack_230 = (longlong)plStack_238;
    plStack_230[1] = (longlong)plVar16;
  }
  uStack_298 = uVar18;
  FUN_10004bce0(0x38,&uStack_298,plStack_230,plVar17);
  cVar3 = *(char *)(plStack_248[1] + 0x19);
  plVar16 = (longlong *)plStack_248[1];
  while (cVar3 == '\0') {
    FUN_100061000(&plStack_248,&plStack_248,plVar16[2]);
    plVar17 = (longlong *)*plVar16;
    func_0x0001015ef9d4(plVar16,0x28);
    plVar16 = plVar17;
    cVar3 = *(char *)((longlong)plVar17 + 0x19);
  }
  func_0x0001015ef9d4(plStack_248,0x28);
  cVar3 = *(char *)(plStack_288[1] + 0x19);
  plVar16 = (longlong *)plStack_288[1];
  while (cVar3 == '\0') {
    FUN_100061000(&plStack_288,&plStack_288,plVar16[2]);
    plVar17 = (longlong *)*plVar16;
    func_0x0001015ef9d4(plVar16,0x28);
    plVar16 = plVar17;
    cVar3 = *(char *)((longlong)plVar17 + 0x19);
  }
  func_0x0001015ef9d4(plStack_288,0x28);
  cVar3 = *(char *)(plStack_278[1] + 0x19);
  plVar16 = (longlong *)plStack_278[1];
  while (cVar3 == '\0') {
    FUN_100061000(&plStack_278,&plStack_278,plVar16[2]);
    plVar17 = (longlong *)*plVar16;
    func_0x0001015ef9d4(plVar16,0x28);
    plVar16 = plVar17;
    cVar3 = *(char *)((longlong)plVar17 + 0x19);
  }
  func_0x0001015ef9d4(plStack_278,0x28);
code_r0x00010021a0d0:
  FUN_1015efaf0(uStack_48 ^ (ulonglong)auStack_2b8);
  return;
}

