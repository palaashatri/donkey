// requested: reanalyze_callers
// resolved: reanalyze_callers @ 1000f1f40


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void reanalyze_callers(longlong param_1,char param_2)

{
  undefined8 uVar1;
  longlong *plVar2;
  longlong lVar3;
  longlong *plVar4;
  ulonglong uVar5;
  char cVar6;
  uint uVar7;
  int iVar8;
  ulonglong uVar9;
  longlong lVar10;
  ulonglong uVar11;
  longlong *plVar12;
  longlong lVar13;
  longlong *plVar14;
  uint uVar15;
  ulonglong uVar16;
  bool bVar17;
  undefined1 auStack_238 [32];
  char cStack_218;
  byte bStack_217;
  byte abStack_216 [2];
  uint uStack_214;
  ulonglong uStack_210;
  uint uStack_208;
  ulonglong uStack_200;
  longlong lStack_1f8;
  undefined1 uStack_1f0;
  longlong lStack_1e8;
  undefined1 auStack_1e0 [8];
  longlong lStack_1d8;
  char cStack_1cf;
  undefined8 uStack_1c8;
  undefined8 uStack_1c0;
  undefined8 uStack_1b8;
  undefined8 uStack_1b0;
  undefined4 uStack_1a8;
  undefined8 uStack_1a0;
  undefined8 uStack_198;
  undefined8 uStack_190;
  undefined8 uStack_188;
  undefined4 uStack_180;
  undefined8 uStack_178;
  undefined8 uStack_170;
  undefined8 uStack_168;
  undefined8 uStack_160;
  undefined4 uStack_158;
  undefined8 uStack_150;
  undefined8 uStack_148;
  undefined8 uStack_140;
  undefined8 uStack_138;
  undefined4 uStack_130;
  undefined8 uStack_128;
  undefined8 uStack_120;
  undefined8 uStack_118;
  undefined8 uStack_110;
  undefined4 uStack_108;
  undefined8 uStack_100;
  undefined8 uStack_f8;
  undefined8 uStack_f0;
  undefined8 uStack_e8;
  undefined4 uStack_e0;
  undefined8 uStack_d8;
  undefined8 uStack_d0;
  undefined8 uStack_c8;
  undefined8 uStack_c0;
  undefined4 uStack_b8;
  undefined8 uStack_b0;
  undefined8 uStack_a8;
  undefined8 uStack_a0;
  undefined8 uStack_98;
  undefined4 uStack_90;
  undefined8 uStack_88;
  undefined8 uStack_80;
  undefined8 uStack_78;
  undefined8 uStack_70;
  undefined4 uStack_68;
  ulonglong auStack_58 [2];
  char cStack_47;
  ulonglong uStack_40;
  
                    /* 0xf1f40  1502  reanalyze_callers */
  plVar4 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  uStack_40 = _DAT_101fb7140 ^ (ulonglong)auStack_238;
  lStack_1e8 = *(longlong *)(*plVar4 + 0x5e0);
  cStack_218 = param_2;
  uVar7 = get_aflags(param_1);
  uStack_208 = uVar7 & 0x800;
  cVar6 = xrefblk_t_first_to(auStack_58,param_1,5);
  if (cVar6 != '\0') {
    uStack_214 = (uint)abStack_216[0];
    uVar7 = uVar7 & 0x800;
    do {
      uVar5 = auStack_58[0];
      uVar15 = uStack_214;
      if (uVar7 != 0) {
        lStack_1f8 = -1;
        uStack_1f0 = 0;
        cVar6 = FUN_1000b2b40(plVar4,&lStack_1f8,auStack_58[0]);
        if (((cVar6 != '\0') && (lStack_1f8 == param_1)) &&
           (cVar6 = FUN_1000b2e20(plVar4,&lStack_1f8,uVar5), cVar6 == '\0')) {
          FUN_1000ed390(*(undefined8 *)(*plVar4 + 0x5e0),uVar5,param_1,0);
        }
      }
      uVar9 = get_merge_state();
      if ((((uVar9 & 2) == 0) && (uVar5 != 0xffffffffffffffff)) &&
         (uVar5 <= *(ulonglong *)(plVar4[3] + 0x10))) {
        uVar9 = 0x100000000;
        if (*(int *)(plVar4[3] + 0x18) == 8) {
          uVar9 = 0xffffffffffffffff;
        }
        uVar16 = uVar5 + 1;
        if (uVar9 < uVar5 + 1) {
          uVar16 = uVar9;
        }
        uVar1 = *(undefined8 *)(*plVar4 + 0x5e0);
        iVar8 = FUN_1000eebf0(0x28);
        uVar7 = getinf(10);
        if ((*(uint *)(&UNK_101997370 + (longlong)iVar8 * 4) & uVar7) != 0) {
          uVar11 = uVar16;
          uVar9 = uVar5;
          if (uVar5 <= uVar16) {
            uVar11 = uVar5;
            uVar9 = uVar16;
          }
          uVar16 = 0xfffffffffffffffe;
          if (uVar9 != 0xffffffffffffffff) {
            uVar16 = uVar9;
          }
          if (uVar11 != uVar16) {
            FUN_1000ef140(uVar1,iVar8);
          }
        }
        uVar15 = uStack_214;
      }
      if (param_2 != '\0') {
        if ((byte)(cStack_47 - 0x10U) < 2) {
          uStack_1b0 = 0;
          uStack_1c8 = 0xffffffffffffffff;
          uStack_1c0 = 0xffffffffffffffff;
          uStack_1b8 = 0xffffffffffffffff;
          uStack_1a8 = 0;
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
          iVar8 = decode_insn(&uStack_1c8,uVar5);
          if ((iVar8 != 0) && (lVar10 = FUN_10004bce0(0x21,&uStack_1c8), lVar10 != 1)) {
            cVar6 = xrefblk_t_first_from(auStack_1e0,uVar5,5);
            while (cVar6 != '\0') {
              if (((byte)(cStack_1cf - 0x10U) < 2) && (lStack_1d8 != param_1)) {
                lVar10 = FUN_10021b5c0(plVar4);
                if (lVar10 == 0) {
                  cVar6 = is_spec_ea(lStack_1d8);
                  if (cVar6 != '\0') {
                    uVar9 = get_aflags(lStack_1d8);
                    uVar9 = uVar9 & 0x400000;
                    goto code_r0x0001000f0b2e;
                  }
                }
                else if ((*(ulonglong *)(lVar10 + 0x10) >> 9 & 1) == 0) {
                  uVar9 = *(ulonglong *)(lVar10 + 0x10) & 1;
code_r0x0001000f0b2e:
                  if (uVar9 == 0) goto code_r0x0001000f0ca7;
                }
              }
              cVar6 = func_0x0001000b5690(auStack_1e0);
            }
            uStack_210 = FUN_10006dd90(plVar4,uVar5);
            bVar17 = (*(uint *)(plVar4[2] + 8) & 0x800000) != 0;
            if ((*(uint *)(plVar4[2] + 8) & 0x800000) != 0) {
              bStack_217 = 1;
              abStack_216[0] = 1;
              lVar10 = FUN_10004bce0(0x2d,&uStack_210,&bStack_217,abStack_216);
              bVar17 = lVar10 == 1;
              uVar15 = uVar15 & 0xff;
              if (bVar17) {
                uVar15 = (uint)bStack_217;
              }
              uStack_214 = uVar15;
            }
            uVar9 = uStack_210;
            uVar16 = uVar5;
            if (((bVar17) && (uStack_210 != 0xffffffffffffffff)) && ((char)uVar15 != '\0')) {
              uStack_210 = FUN_10006dd90(plVar4,uStack_210);
              uVar16 = uVar9;
            }
            is_public_name(uStack_210);
            cVar6 = FUN_1000b1d90(plVar4,uVar16,uStack_210);
            uVar9 = uStack_210;
            if (cVar6 != '\0') {
              uVar16 = uStack_210 + 1;
              uVar11 = get_merge_state();
              if ((((uVar11 & 2) == 0) && (uVar9 != 0xffffffffffffffff)) &&
                 (uVar9 <= *(ulonglong *)(plVar4[3] + 0x10))) {
                uVar11 = 0x100000000;
                if (*(int *)(plVar4[3] + 0x18) == 8) {
                  uVar11 = 0xffffffffffffffff;
                }
                if (uVar11 < uVar16) {
                  uVar16 = uVar11;
                }
                uVar1 = *(undefined8 *)(*plVar4 + 0x5e0);
                iVar8 = FUN_1000eebf0(200);
                uVar7 = getinf(10);
                if ((*(uint *)(&UNK_101997370 + (longlong)iVar8 * 4) & uVar7) != 0) {
                  uVar11 = uVar16;
                  if (uVar16 < uVar9) {
                    uVar11 = uVar9;
                    uVar9 = uVar16;
                  }
                  uVar16 = 0xfffffffffffffffe;
                  if (uVar11 != 0xffffffffffffffff) {
                    uVar16 = uVar11;
                  }
                  if (uVar9 != uVar16) {
                    FUN_1000ef140(uVar1,iVar8);
                  }
                }
                param_2 = cStack_218;
              }
            }
          }
        }
code_r0x0001000f0ca7:
        plVar2 = *(longlong **)(lStack_1e8 + 0x480);
        plVar12 = (longlong *)plVar2[1];
        cVar6 = *(char *)((longlong)plVar12 + 0x19);
        plVar14 = plVar2;
        while (cVar6 == '\0') {
          if ((ulonglong)plVar12[4] < uVar5) {
            plVar12 = plVar12 + 2;
          }
          else {
            plVar14 = plVar12;
          }
          plVar12 = (longlong *)*plVar12;
          cVar6 = *(char *)((longlong)plVar12 + 0x19);
        }
        if (((*(char *)((longlong)plVar14 + 0x19) == '\0') && ((ulonglong)plVar14[4] <= uVar5)) &&
           (plVar14 != plVar2)) {
          lVar3 = plVar14[5];
          uStack_200 = uVar5;
          lVar10 = lVar3 + -1;
          FUN_1000d0120(lStack_1e8 + 0x480,&uStack_200);
          if ((lVar10 != -1) && (lVar13 = FUN_10021b5c0(plVar4,lVar10), lVar13 == 0)) {
            FUN_1000edaf0(plVar4,lVar10,lVar3);
            goto code_r0x0001000f0d54;
          }
        }
        else {
          uStack_200 = uVar5;
          FUN_1000d0120(lStack_1e8 + 0x480,&uStack_200);
        }
        FUN_10021fab0(plVar4,uVar5);
      }
code_r0x0001000f0d54:
      cVar6 = func_0x0001000b56b0(auStack_58);
      uVar7 = uStack_208;
    } while (cVar6 != '\0');
  }
  FUN_1015efaf0(uStack_40 ^ (ulonglong)auStack_238);
  return;
}

