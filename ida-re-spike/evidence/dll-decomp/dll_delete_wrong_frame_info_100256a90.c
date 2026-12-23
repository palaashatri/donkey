// requested: delete_wrong_frame_info
// resolved: delete_wrong_frame_info @ 100256a90


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void delete_wrong_frame_info(longlong *param_1,code *param_2)

{
  byte bVar1;
  undefined8 uVar2;
  code *pcVar3;
  bool bVar4;
  char cVar5;
  int iVar6;
  uint uVar7;
  longlong lVar8;
  undefined8 uVar9;
  ulonglong uVar10;
  longlong *plVar11;
  undefined8 *puVar12;
  longlong *plVar13;
  longlong *plVar14;
  longlong *plVar15;
  undefined *puVar16;
  uint uVar17;
  ulonglong *puVar18;
  ulonglong uVar19;
  char *pcVar20;
  undefined1 auStack_338 [32];
  undefined8 uStack_318;
  undefined8 uStack_310;
  int iStack_308;
  longlong *plStack_2f8;
  longlong lStack_2f0;
  ulonglong uStack_2e8;
  uint auStack_2d8 [2];
  undefined8 uStack_2d0;
  longlong *plStack_2c8;
  longlong lStack_2c0;
  undefined8 uStack_2b8;
  uint uStack_2b0;
  code *pcStack_2a8;
  longlong lStack_298;
  undefined8 uStack_290;
  longlong lStack_288;
  undefined8 uStack_280;
  undefined8 uStack_278;
  longlong lStack_270;
  undefined8 uStack_268;
  undefined8 uStack_260;
  longlong lStack_258;
  undefined8 uStack_250;
  undefined8 uStack_228;
  undefined4 uStack_220;
  undefined8 uStack_218;
  undefined1 uStack_210;
  longlong *plStack_208;
  longlong lStack_200;
  undefined4 uStack_1f8;
  undefined8 uStack_1f0;
  undefined8 uStack_1e8;
  longlong lStack_1e0;
  undefined8 uStack_1d8;
  undefined1 uStack_1d0;
  longlong **pplStack_1c8;
  undefined8 uStack_1c0;
  undefined1 auStack_1b8 [40];
  char acStack_190 [328];
  ulonglong uStack_48;
  
                    /* 0x256a90  319  delete_wrong_frame_info */
  uVar2 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  uStack_48 = _DAT_101fb7140 ^ (ulonglong)auStack_338;
  uStack_2b0 = 0;
  auStack_2d8[0] = 0;
  iStack_308 = 0;
  plStack_2c8 = (longlong *)0x0;
  lStack_2c0 = 0;
  pcStack_2a8 = param_2;
  plStack_208 = param_1;
  plStack_2c8 = (longlong *)FUN_1015ef998(0x28);
  *plStack_2c8 = (longlong)plStack_2c8;
  plStack_2c8[1] = (longlong)plStack_2c8;
  plStack_2c8[2] = (longlong)plStack_2c8;
  *(undefined2 *)(plStack_2c8 + 3) = 0x101;
  func_0x000100048a90(auStack_1b8);
  lStack_200 = 0;
  uStack_1f8 = 0xffffffff;
  uStack_1f0 = 0;
  uStack_1e8 = 0;
  lStack_1e0 = 0xffffffffffffffff;
  uStack_2d0 = 0;
  if (param_1 == (longlong *)0x0) {
    lStack_1e0 = -1;
  }
  else {
    lVar8 = FUN_10006ac40(uVar2,*param_1);
    if (lVar8 != -1) {
      FUN_1000cd580(uVar2,&uStack_2d0,lVar8);
    }
    lStack_1e0 = *param_1;
  }
  cVar5 = func_tail_iterator_set(&lStack_200,param_1,0xffffffffffffffff);
  lVar8 = lStack_1e0;
  while (lStack_1e0 = lVar8, cVar5 != '\0') {
    uVar19 = 0;
    uVar9 = FUN_10006d8f0(uVar2,lVar8,0);
    uStack_2b8 = uVar9;
    if ((((uint)uVar9 & 0x600) == 0x600) && (iVar6 = decode_insn(auStack_1b8,lVar8), iVar6 != 0)) {
      uStack_1d8 = 0xffffffffffffffff;
      uStack_1d0 = 0;
      if ((param_2 == (code *)0x0) || (cVar5 = (*param_2)(auStack_1b8), cVar5 == '\0')) {
        bVar4 = false;
        if (param_2 == (code *)0x0) {
          cVar5 = FUN_1000b2b40(uVar2,&uStack_1d8);
          bVar4 = false;
          if (cVar5 != '\0') {
            bVar4 = true;
          }
        }
      }
      else {
        bVar4 = true;
      }
      pcVar20 = acStack_190 + 1;
      do {
        if (*pcVar20 == '\0') break;
        if ((!bVar4) && (param_2 == (code *)0x0)) {
          iVar6 = FUN_10004bce0(0x2e,auStack_2d8,auStack_1b8,acStack_190 + uVar19 * 0x28);
          uVar17 = auStack_2d8[0];
          if (iVar6 == 0) {
            uVar17 = 1;
          }
          if (uVar17 != 0) {
            bVar4 = true;
          }
        }
        cVar5 = is_stkvar(uVar9,uVar19);
        if (cVar5 != '\0') {
          uVar10 = FUN_100250840(uVar2,plStack_208,auStack_1b8,uVar19);
          plVar13 = plStack_2c8;
          if (-1 < (longlong)uVar10) {
            plStack_2f8 = (longlong *)plStack_2c8[1];
            uVar17 = 0;
            plVar14 = plStack_2c8;
            if (*(char *)((longlong)plStack_2f8 + 0x19) == '\0') {
              plVar15 = plStack_2f8;
              do {
                plStack_2f8 = plVar15;
                if ((ulonglong)plStack_2f8[4] < uVar10) {
                  plVar11 = plStack_2f8 + 2;
                }
                else {
                  plVar11 = plStack_2f8;
                  plVar14 = plStack_2f8;
                }
                uVar17 = (uint)(uVar10 <= (ulonglong)plStack_2f8[4]);
                plVar15 = (longlong *)*plVar11;
              } while (*(char *)(*plVar11 + 0x19) == '\0');
            }
            lStack_2f0 = CONCAT44(lStack_2f0._4_4_,uVar17);
            if ((*(char *)((longlong)plVar14 + 0x19) != '\0') || (uVar10 < (ulonglong)plVar14[4])) {
              if (lStack_2c0 == 0x666666666666666) {
                FUN_10002b360();
                pcVar3 = (code *)swi(3);
                (*pcVar3)();
                return;
              }
              pplStack_1c8 = &plStack_2c8;
              uStack_1c0 = 0;
              puVar12 = (undefined8 *)FUN_1015ef998(0x28);
              puVar12[4] = uVar10;
              *puVar12 = plVar13;
              puVar12[1] = plVar13;
              puVar12[2] = plVar13;
              *(undefined2 *)(puVar12 + 3) = 0;
              uStack_1c0 = 0;
              func_0x00010002b020(&plStack_2c8,&plStack_2f8,puVar12);
            }
            param_2 = pcStack_2a8;
          }
          uStack_290 = 0;
          lStack_288 = 0;
          uStack_280 = 0;
          uStack_278 = 0;
          lStack_270 = 0;
          uStack_268 = 0;
          uStack_260 = 0;
          lStack_258 = 0;
          uStack_250 = 0;
          uStack_228 = 1;
          uStack_220 = 0xffffffff;
          uStack_218 = 0;
          uStack_210 = 0;
          lStack_298 = uVar10 * 8;
          iVar6 = func_0x0001000e1cc0(&lStack_298,uStack_2d0);
          if (((iVar6 == -1) || ((uStack_218._4_4_ >> 0xc & 1) != 0)) ||
             ((uStack_218._4_4_ >> 0xd & 1) != 0)) {
            FUN_100067560(uVar2,lVar8);
            uVar9 = FUN_10006d8f0(uVar2,lVar8,0);
            bVar4 = true;
            iStack_308 = iStack_308 + 1;
            uStack_2b8 = uVar9;
            clear_tinfo_t(&lStack_258);
            if (lStack_270 != 0) {
              uStack_268 = 0;
              func_0x0001003afc60();
              lStack_270 = 0;
              uStack_260 = 0;
            }
            if (lStack_288 != 0) {
              uStack_280 = 0;
              func_0x0001003afc60();
            }
          }
          else {
            clear_tinfo_t(&lStack_258);
            if (lStack_270 != 0) {
              uStack_268 = 0;
              func_0x0001003afc60();
              lStack_270 = 0;
              uStack_260 = 0;
            }
            if (lStack_288 != 0) {
              uStack_280 = 0;
              func_0x0001003afc60();
            }
            uVar9 = uStack_2b8;
          }
        }
        uVar17 = (int)uVar19 + 1;
        uVar19 = (ulonglong)uVar17;
        pcVar20 = pcVar20 + 0x28;
      } while ((int)uVar17 < 8);
      if (bVar4) {
        FUN_1000edaf0(uVar2,lVar8,lVar8 + 1,0x28);
      }
    }
    cVar5 = func_item_iterator_next(&lStack_200,&UNK_1000b27e0);
    lVar8 = lStack_1e0;
  }
  lVar8 = 0;
  plVar13 = (longlong *)get_tinfo_property(uStack_2d0,0x135);
  if (plVar13 != (longlong *)0x0) {
    plStack_2f8 = (longlong *)0x0;
    lStack_2f0 = 0;
    uStack_2e8 = 0;
    uVar19 = 0;
    if (plVar13[1] != 0) {
      uVar17 = uStack_2b0;
      do {
        puVar18 = (ulonglong *)(*plVar13 + lVar8);
        plVar14 = (longlong *)plStack_2c8[1];
        cVar5 = *(char *)((longlong)plVar14 + 0x19);
        plVar15 = plStack_2c8;
        while (cVar5 == '\0') {
          if ((ulonglong)plVar14[4] < *puVar18 >> 3) {
            plVar14 = plVar14 + 2;
          }
          else {
            plVar15 = plVar14;
          }
          plVar14 = (longlong *)*plVar14;
          cVar5 = *(char *)((longlong)plVar14 + 0x19);
        }
        if (((plVar15 == plStack_2c8) || (puVar18[1] + *puVar18 >> 3 <= (ulonglong)plVar15[4])) &&
           (((*(uint *)((longlong)puVar18 + 0x84) >> 0xc & 1) == 0 &&
            ((*(uint *)((longlong)puVar18 + 0x84) >> 0xd & 1) == 0)))) {
          if (puVar18[3] == 0) {
            puVar16 = &UNK_10198c24b;
code_r0x000100251e07:
            iVar6 = strncmp(puVar16,&UNK_1019910b4,4);
            if (((iVar6 != 0) && (iVar6 = strncmp(puVar16,&UNK_1019910bc,4), iVar6 != 0)) &&
               (iVar6 = strncmp(puVar16,&UNK_1019910a8,9), iVar6 != 0)) goto code_r0x000100251f13;
          }
          else {
            puVar16 = (undefined *)puVar18[2];
            if (puVar16 != (undefined *)0x0) goto code_r0x000100251e07;
          }
          if (puVar18[6] < 2) {
            bVar1 = (byte)puVar18[8];
            if ((bVar1 != 0) && ((1 < (bVar1 & 0xf) || ((bVar1 & 0x30) == 0)))) {
              uStack_2b8 = 0;
              auStack_2d8[0] = uVar17 | 1;
              uStack_2b8 = get_tinfo_property(puVar18[8],9);
              uVar7 = get_tinfo_property(uStack_2b8,2);
              uVar17 = uVar17 & 0xfffffffe;
              clear_tinfo_t(&uStack_2b8);
              if (((uVar7 & 0x3f) != 0x30) && (((bVar1 & 0x3f) - 9 & 0xcf) != 0))
              goto code_r0x000100251f13;
            }
            uVar10 = *puVar18;
            if (uStack_2e8 < lStack_2f0 + 1U) {
              plStack_2f8 = (longlong *)qvector_reserve(&plStack_2f8,plStack_2f8,lStack_2f0 + 1U,8);
            }
            plStack_2f8[lStack_2f0] = uVar10;
            lStack_2f0 = lStack_2f0 + 1;
          }
        }
code_r0x000100251f13:
        uVar19 = uVar19 + 1;
        lVar8 = lVar8 + 0x90;
      } while (uVar19 < (ulonglong)plVar13[1]);
      if (lStack_2f0 != 0) {
        func_0x0001015ef5a0(plStack_2f8,plStack_2f8 + lStack_2f0);
        plVar13 = plStack_2f8 + lStack_2f0;
        for (plVar14 = plStack_2f8; plVar14 != plVar13; plVar14 = plVar14 + 1) {
          lStack_298 = *plVar14;
          uStack_290 = 0;
          lStack_288 = 0;
          uStack_280 = 0;
          uStack_278 = 0;
          lStack_270 = 0;
          uStack_268 = 0;
          uStack_260 = 0;
          lStack_258 = 0;
          uStack_250 = 0;
          uStack_228 = 1;
          uStack_220 = 0xffffffff;
          uStack_218 = 0;
          uStack_210 = 0;
          iVar6 = func_0x0001000e1cc0(&lStack_298,uStack_2d0,0);
          clear_tinfo_t(&lStack_258);
          if (lStack_270 != 0) {
            uStack_268 = 0;
            func_0x0001003afc60();
            lStack_270 = 0;
            uStack_260 = 0;
          }
          if (lStack_288 != 0) {
            uStack_280 = 0;
            func_0x0001003afc60();
          }
          if (iVar6 != -1) {
            uStack_310 = 0;
            uStack_318 = 0;
            set_tinfo_property4(&uStack_2d0,10,(longlong)iVar6,(longlong)iVar6 + 1);
          }
        }
      }
    }
    if (plStack_2f8 != (longlong *)0x0) {
      lStack_2f0 = 0;
      func_0x0001003afc60();
    }
  }
  clear_tinfo_t(&uStack_2d0);
  if (lStack_200 != 0) {
    func_0x0001002242a0(lStack_200,0);
  }
  cVar5 = *(char *)(plStack_2c8[1] + 0x19);
  plVar13 = (longlong *)plStack_2c8[1];
  while (cVar5 == '\0') {
    FUN_100061000(&plStack_2c8,&plStack_2c8,plVar13[2]);
    plVar14 = (longlong *)*plVar13;
    func_0x0001015ef9d4(plVar13,0x28);
    plVar13 = plVar14;
    cVar5 = *(char *)((longlong)plVar14 + 0x19);
  }
  func_0x0001015ef9d4(plStack_2c8,0x28);
  FUN_1015efaf0(uStack_48 ^ (ulonglong)auStack_338);
  return;
}

