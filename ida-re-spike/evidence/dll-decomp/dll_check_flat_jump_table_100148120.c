// requested: check_flat_jump_table
// resolved: check_flat_jump_table @ 100148120


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void check_flat_jump_table(uint *param_1,undefined8 param_2,int param_3)

{
  code *pcVar1;
  byte bVar2;
  longlong *plVar3;
  char cVar4;
  uint uVar5;
  int iVar6;
  longlong lVar7;
  ulonglong uVar8;
  undefined8 uVar9;
  undefined1 *puVar10;
  ulonglong uVar11;
  longlong *plVar12;
  undefined8 *puVar13;
  longlong lVar14;
  uint uVar15;
  longlong *plVar16;
  uint uVar17;
  longlong *plVar18;
  ulonglong uVar19;
  int iVar20;
  undefined *puVar21;
  undefined *puVar22;
  undefined1 auStack_308 [32];
  undefined1 *puStack_2e8;
  undefined8 uStack_2e0;
  byte bStack_2d8;
  char cStack_2d7;
  char cStack_2d6;
  uint uStack_2d4;
  uint uStack_2d0;
  undefined8 uStack_2c8;
  longlong *plStack_2c0;
  ulonglong uStack_2b8;
  uint uStack_2b0;
  int iStack_2ac;
  int iStack_2a8;
  ulonglong uStack_2a0;
  ulonglong uStack_298;
  undefined1 *puStack_290;
  longlong lStack_288;
  ulonglong uStack_280;
  undefined8 uStack_278;
  undefined1 *puStack_270;
  longlong lStack_268;
  char cStack_260;
  longlong *plStack_258;
  uint uStack_250;
  undefined4 uStack_24c;
  ulonglong uStack_238;
  longlong lStack_230;
  undefined1 uStack_228;
  longlong **pplStack_220;
  undefined8 uStack_218;
  undefined1 auStack_208 [56];
  undefined8 uStack_1d0;
  undefined1 auStack_1c8 [41];
  char cStack_19f;
  ulonglong uStack_58;
  
                    /* 0x148120  162  check_flat_jump_table */
  lVar14 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  uStack_58 = _DAT_101fb7140 ^ (ulonglong)auStack_308;
  uVar15 = *param_1;
  uStack_2c8 = param_2;
  iStack_2ac = param_3;
  if ((uVar15 >> 0xe & 1) == 0) {
    uStack_2a0 = *(ulonglong *)(param_1 + 2);
    if ((uVar15 >> 0x10 & 1) == 0) {
      uStack_2b0 = (uint)(ushort)param_1[1];
    }
    else {
      uStack_2b0 = param_1[10];
    }
    uVar15 = uVar15 & 0x404;
    if (uVar15 == 0) {
      uStack_2d4 = 2;
    }
    else if (uVar15 == 4) {
      uStack_2d4 = 4;
    }
    else {
      uStack_2d4 = 8;
      if (uVar15 == 0x400) {
        uStack_2d4 = 1;
      }
    }
    lVar7 = FUN_10013ab00(lVar14 + 0x538);
    if (lVar7 == 0) {
      uStack_298 = 0xffffffffffffffff;
    }
    else {
      uStack_298 = *(ulonglong *)(lVar7 + 8);
    }
    puStack_270 = (undefined1 *)FUN_10013ab00(lVar14 + 0x538,param_2);
    if (puStack_270 != (undefined1 *)0x0) {
      if ((*param_1 & 0x200) == 0) {
        uStack_278 = get_segm_base(puStack_270);
      }
      else {
        uStack_278 = *(undefined8 *)(param_1 + 0xe);
      }
      iStack_2a8 = func_0x0001000eec40(lVar14);
      if (iStack_2a8 == 0x28) {
        lStack_288 = FUN_10021b5c0(lVar14,param_2);
      }
      else {
        lStack_288 = 0;
      }
      plStack_2c0 = (longlong *)0x0;
      uStack_2b8 = 0;
      plStack_2c0 = (longlong *)FUN_1015ef998(0x28);
      *plStack_2c0 = (longlong)plStack_2c0;
      plStack_2c0[1] = (longlong)plStack_2c0;
      plStack_2c0[2] = (longlong)plStack_2c0;
      *(undefined2 *)(plStack_2c0 + 3) = 0x101;
      puStack_290 = (undefined1 *)0x0;
      bStack_2d8 = 0;
      if (((*param_1 & 0x10000) == 0) && ((short)param_1[1] == -1)) {
        cStack_2d6 = '\x01';
      }
      else {
        cStack_2d6 = '\0';
      }
      if ((param_3 != 2) || (cStack_2d7 = '\x01', cStack_2d6 == '\0')) {
        cStack_2d7 = '\0';
      }
      uStack_280 = 0;
      uStack_2d0 = 0;
      if (0 < (int)uStack_2b0) {
        uVar19 = (ulonglong)uStack_2d4;
        uStack_238 = uVar19;
        do {
          uVar15 = uStack_2d0;
          uVar19 = (int)uVar19 * uStack_2d0 + uStack_2a0;
          if ((uStack_298 < uStack_238 + uVar19) ||
             (uVar8 = FUN_10006d8f0(lVar14,uVar19,1), (uVar8 >> 8 & 1) == 0)) break;
          if ((((uint)uVar8 & 0x600) == 0x200) && (uStack_280 <= uVar19)) {
            uVar9 = FUN_100075170(lVar14,uVar19);
            uVar5 = FUN_10006d8f0(lVar14,uVar9,4);
            if ((((uVar5 & 0x600) == 0x400) && ((uVar5 & 0xf0000000) == 0x60000000)) ||
               ((uVar15 == 0 && ((uVar5 & 0x600) == 0x600)))) goto code_r0x000100142405;
            uStack_280 = FUN_10006dd90(lVar14,uVar19);
          }
          if (((uVar15 != 0) && ((*param_1 & 0x400000) == 0)) &&
             (((uVar8 & 0xc000) != 0 || ((uVar8 >> 0xc & 1) != 0)))) break;
          puStack_2e8 = puStack_270;
          uVar19 = FUN_100141880(lVar14,param_1,uVar19,uStack_278);
          plVar16 = (longlong *)plStack_2c0[1];
          cVar4 = *(char *)((longlong)plVar16 + 0x19);
          plVar18 = plStack_2c0;
          while (cVar4 == '\0') {
            if ((ulonglong)plVar16[4] < uVar19) {
              plVar16 = plVar16 + 2;
            }
            else {
              plVar18 = plVar16;
            }
            plVar16 = (longlong *)*plVar16;
            cVar4 = *(char *)((longlong)plVar16 + 0x19);
          }
          if ((*(char *)((longlong)plVar18 + 0x19) != '\0') || (uVar19 < (ulonglong)plVar18[4])) {
            plVar18 = plStack_2c0;
          }
          if (plVar18 == plStack_2c0) {
            if ((uVar19 == 0) || (cVar4 = FUN_100070960(lVar14,uVar19), cVar4 == '\0')) break;
            uVar8 = FUN_10006d8f0(lVar14,uVar19,4);
            uVar15 = (uint)uVar8 & 0x600;
            if (uVar15 == 0x400) {
              if (cStack_2d7 != '\0') break;
              uStack_1d0 = 0;
              puStack_2e8 = auStack_208;
              FUN_100069bf0(lVar14,uVar19,0,1);
code_r0x000100141e26:
              if ((*param_1 & 0x400000) == 0) {
                if (uVar15 == 0x200) {
                  uVar9 = FUN_100075170(lVar14,uVar19);
                  uVar15 = FUN_10006d8f0(lVar14,uVar9,4);
                  if (((uVar15 & 0x600) == 0x600) &&
                     (lVar7 = FUN_10013ab00(lVar14 + 0x588,uVar19), lVar7 != 0)) break;
                }
                func_0x000100048a90(auStack_1c8);
                iVar6 = decode_insn(auStack_1c8,uVar19);
                if (iVar6 < 1) break;
              }
              puVar10 = (undefined1 *)FUN_10013ab00(lVar14 + 0x538,uVar19);
              if ((puVar10 == (undefined1 *)0x0) ||
                 (((puVar10 != puStack_270 && ((puVar10[0x2a] & 1) == 0)) &&
                  (puVar10[0xb8] != '\x02')))) break;
            }
            else if (uVar15 != 0x600) goto code_r0x000100141e26;
            if (uVar19 == *(ulonglong *)(param_1 + 6)) {
code_r0x000100141eca:
              bStack_2d8 = 1;
            }
            else if ((bStack_2d8 == 0) && ((*param_1 & 0x180) == 0)) {
              func_0x000100048a90(auStack_1c8);
              if ((((uint)uVar8 & 0x600) == 0x600) && ((uVar8 >> 0x1c & 1) != 0)) {
                lVar7 = *(longlong *)(param_1 + 6);
                if (lVar7 != -1) {
                  uVar9 = FUN_10021b5c0(lVar14,uVar19);
                  iVar6 = FUN_10021b630(lVar14,uVar9,lVar7);
                  if (-1 < iVar6) {
                    bStack_2d8 = 1;
                    goto code_r0x0001001420e4;
                  }
                }
              }
              else {
                if ((((iStack_2ac != 2) && (iStack_2a8 != 0x14)) && (iStack_2a8 != 0x19)) ||
                   ((((iVar6 = FUN_10021b630(lVar14,lStack_288,uVar19), -1 < iVar6 ||
                      (iVar6 = decode_insn(auStack_1c8,uVar19), iVar6 < 1)) ||
                     (lVar7 = FUN_10004bce0(0x24,auStack_1c8,0), lVar7 < 0x33)) ||
                    (cVar4 = FUN_100091170(lVar14,auStack_1c8,3), cVar4 != '\0'))))
                goto code_r0x0001001420e4;
                if ((((*param_1 & 0x400000) == 0) && (cStack_19f == '\a')) &&
                   (iVar6 = FUN_1000b6a80(lVar14,uVar19,auStack_1c8), 0 < iVar6)) {
                  lStack_268 = -1;
                  cStack_260 = '\0';
                  FUN_1000b29f0(lVar14,&lStack_268,uVar19);
                  lVar7 = lStack_268;
                  if ((lStack_268 != -1) && (cStack_260 != '\x15')) {
                    auto_mark_range(lStack_268,lStack_268 + 1,0x14);
                    auto_mark_range(lVar7,lVar7 + 1,0x1e);
                    goto code_r0x0001001420e4;
                  }
                }
              }
              if (*(longlong *)(param_1 + 6) != -1) {
                if ((uVar8 >> 0x10 & 1) != 0) {
                  lVar7 = FUN_100075170(lVar14,uVar19);
                  bStack_2d8 = lVar7 == *(longlong *)(param_1 + 6);
                  if ((bool)bStack_2d8) goto code_r0x0001001420e4;
                }
                if (iStack_2a8 == 0x28) {
                  uVar8 = uVar19;
                  do {
                    if (uVar8 == *(ulonglong *)(param_1 + 6)) goto code_r0x000100141eca;
                    lStack_230 = -1;
                    uStack_228 = 0;
                    FUN_1000b2b40(lVar14,&lStack_230,uVar8);
                    if (lStack_230 == *(longlong *)(param_1 + 6)) goto code_r0x000100141eca;
                    uVar8 = FUN_100073bc0(lVar14,uVar8);
                  } while (((uVar8 != 0xffffffffffffffff) &&
                           (uVar11 = FUN_10006d8f0(lVar14,uVar8,4), ((uint)uVar11 & 0x600) == 0x600)
                           ) && ((uVar11 >> 0x10 & 1) != 0));
                }
              }
              puStack_290 = puStack_290 + 1;
            }
code_r0x0001001420e4:
            plVar16 = plStack_2c0;
            if (((cStack_2d6 != '\0') && ((*param_1 & 0x400000) == 0)) &&
               ((uStack_2a0 <= uVar19 && (uVar19 < uStack_298)))) {
              uStack_298 = uVar19;
            }
            plStack_258 = (longlong *)plStack_2c0[1];
            uStack_250 = 0;
            plVar18 = plStack_2c0;
            if (*(char *)((longlong)plStack_258 + 0x19) == '\0') {
              plVar3 = plStack_258;
              do {
                plStack_258 = plVar3;
                if ((ulonglong)plStack_258[4] < uVar19) {
                  plVar12 = plStack_258 + 2;
                }
                else {
                  plVar12 = plStack_258;
                  plVar18 = plStack_258;
                }
                uStack_250 = (uint)(uVar19 <= (ulonglong)plStack_258[4]);
                plVar3 = (longlong *)*plVar12;
              } while (*(char *)(*plVar12 + 0x19) == '\0');
            }
            uStack_24c = uStack_218._4_4_;
            if ((*(char *)((longlong)plVar18 + 0x19) != '\0') || (uVar19 < (ulonglong)plVar18[4])) {
              if (uStack_2b8 == 0x666666666666666) {
                FUN_10002b360();
                pcVar1 = (code *)swi(3);
                (*pcVar1)();
                return;
              }
              pplStack_220 = &plStack_2c0;
              uStack_218 = 0;
              puVar13 = (undefined8 *)FUN_1015ef998(0x28);
              puVar13[4] = uVar19;
              *puVar13 = plVar16;
              puVar13[1] = plVar16;
              puVar13[2] = plVar16;
              *(undefined2 *)(puVar13 + 3) = 0;
              uStack_218 = 0;
              func_0x00010002b020(&plStack_2c0,&plStack_258,puVar13);
            }
          }
          uStack_2d0 = uStack_2d0 + 1;
          if ((int)uStack_2b0 <= (int)uStack_2d0) break;
          uVar19 = (ulonglong)uStack_2d4;
        } while( true );
      }
      uVar15 = *param_1;
      uVar5 = uVar15 & 0x10000;
      if (uVar5 == 0) {
        uVar17 = (uint)(ushort)param_1[1];
      }
      else {
        uVar17 = param_1[10];
      }
      if ((int)uStack_2d0 < (int)uVar17) {
        if (uVar5 == 0) {
          *(short *)(param_1 + 1) = (short)uStack_2d0;
        }
        else {
          param_1[10] = uStack_2d0;
        }
        if (((uVar15 & 1) != 0) && (uVar5 != 0)) {
          uVar15 = uVar15 & 0x802;
          if (uVar15 == 0) {
            uVar5 = 2;
          }
          else if (uVar15 == 2) {
            uVar5 = 4;
          }
          else {
            uVar5 = 8;
            if (uVar15 == 0x800) {
              uVar5 = 1;
            }
          }
          iVar6 = 0;
          if ((short)param_1[1] != 0) {
            iVar20 = 0;
            do {
              uStack_2a0 = 0;
              uStack_2e0 = 0;
              puStack_2e8 = (undefined1 *)((ulonglong)puStack_2e8 & 0xffffffff00000000);
              uVar19 = FUN_10006cc30(lVar14,&uStack_2a0,(ulonglong)uVar5,
                                     (longlong)iVar20 + *(longlong *)(param_1 + 4) &
                                     *(ulonglong *)(*(longlong *)(lVar14 + 0x18) + 0x10));
              if ((uVar19 != uVar5) || ((ulonglong)(longlong)(int)uStack_2d0 <= uStack_2a0)) break;
              iVar6 = iVar6 + 1;
              iVar20 = iVar20 + uVar5;
            } while (iVar6 < (int)(uint)(ushort)param_1[1]);
          }
          *(short *)(param_1 + 1) = (short)iVar6;
        }
      }
      puVar10 = puStack_290;
      iVar6 = iStack_2ac;
      uVar19 = uStack_2b8;
      bVar2 = bStack_2d8;
      if (*(longlong *)(param_1 + 8) == -1) {
        *(undefined8 *)(param_1 + 8) = uStack_2c8;
      }
      if (uStack_2b8 != 0) {
        puVar21 = &UNK_10199cfc0;
        puVar22 = &UNK_10199cfc0;
        if (iStack_2ac == 1) {
          puVar22 = &UNK_10199cfb8;
        }
        uStack_2e0 = CONCAT44(uStack_2e0._4_4_,(uint)bStack_2d8);
        puStack_2e8 = puStack_290;
        func_0x000100145be0(uStack_2c8,&UNK_10199cfc8,puVar22,uStack_2b8);
        uVar9 = uStack_2c8;
        if (iVar6 == 1) {
          if (((bVar2 == 0) && (uVar19 * 2 <= (ulonglong)((longlong)puVar10 * 5))) &&
             ((lStack_288 == 0 ||
              (lVar14 = FUN_100253320(lVar14,lStack_288,uStack_2c8), lVar14 == 0)))) {
            iVar6 = 2;
          }
        }
        else if ((iVar6 == 2) && ((bVar2 != 0 || ((ulonglong)((longlong)puVar10 * 5) <= uVar19)))) {
          func_0x000100048a90(auStack_1c8);
          uVar9 = uStack_2c8;
          iVar6 = decode_insn(auStack_1c8,uStack_2c8);
          if ((iVar6 < 1) || (cVar4 = is_call_insn(auStack_1c8), cVar4 == '\0')) {
            iVar6 = 1;
          }
          else {
            iVar6 = 0;
          }
        }
        if (iVar6 == 1) {
          puVar21 = &UNK_10199cfb8;
        }
        func_0x000100145be0(uVar9,&UNK_10198f5c8,puVar21);
      }
code_r0x000100142405:
      cVar4 = *(char *)(plStack_2c0[1] + 0x19);
      plVar16 = (longlong *)plStack_2c0[1];
      while (cVar4 == '\0') {
        FUN_100061000(&plStack_2c0,&plStack_2c0,plVar16[2]);
        plVar18 = (longlong *)*plVar16;
        func_0x0001015ef9d4(plVar16,0x28);
        plVar16 = plVar18;
        cVar4 = *(char *)((longlong)plVar18 + 0x19);
      }
      func_0x0001015ef9d4(plStack_2c0,0x28);
    }
  }
  FUN_1015efaf0(uStack_58 ^ (ulonglong)auStack_308);
  return;
}

