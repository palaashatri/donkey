// requested: declaration_compiler_t__compile2
// resolved: declaration_compiler_t__compile2 @ 1002fbc40


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void declaration_compiler_t__compile2
               (longlong param_1,undefined8 param_2,longlong *param_3,char *param_4,uint param_5)

{
  undefined8 *puVar1;
  uint uVar2;
  code *pcVar3;
  char cVar4;
  int iVar5;
  undefined8 uVar6;
  undefined8 uVar7;
  ulonglong uVar8;
  ulonglong uVar9;
  longlong lVar10;
  longlong lVar11;
  undefined *puVar12;
  longlong *plVar13;
  longlong *plVar14;
  undefined8 *puVar15;
  longlong lVar16;
  ulonglong uVar17;
  ulonglong uVar19;
  longlong lVar18;
  undefined1 auStack_178 [32];
  undefined8 uStack_158;
  char cStack_148;
  undefined *puStack_140;
  ulonglong uStack_138;
  ulonglong uStack_130;
  longlong lStack_128;
  undefined8 uStack_118;
  longlong lStack_110;
  undefined8 uStack_108;
  undefined8 uStack_100;
  longlong lStack_f8;
  undefined8 uStack_f0;
  undefined8 uStack_e8;
  undefined1 uStack_e0;
  undefined *puStack_d8;
  ulonglong uStack_d0;
  ulonglong uStack_c0;
  longlong lStack_b8;
  ulonglong uStack_b0;
  longlong lStack_a8;
  char *pcStack_a0;
  undefined *puStack_98;
  longlong lStack_90;
  undefined8 uStack_88;
  ulonglong uStack_80;
  undefined1 auStack_78 [40];
  undefined4 uStack_50;
  int iStack_4c;
  int iStack_48;
  ulonglong uStack_40;
  
                    /* 0x2fbc40  262  declaration_compiler_t__compile2 */
  lVar16 = *(longlong *)(param_1 + 0x20);
  uStack_50 = 0x2cb83e;
  iStack_4c = 1;
  FUN_1002da5e0();
  puVar15 = (undefined8 *)*param_3;
  puVar1 = puVar15 + param_3[1] * 3;
  for (; puVar15 != puVar1; puVar15 = puVar15 + 3) {
    lVar18 = puVar15[1];
    uVar6 = 0;
    lVar10 = 0;
    if (lVar18 != 0) {
      uStack_50 = 0x2cb887;
      iStack_4c = 1;
      uVar6 = qalloc_or_throw(lVar18);
      uStack_50 = 0x2cb898;
      iStack_4c = 1;
      func_0x0001015f0de4(uVar6,*puVar15,lVar18);
      lVar10 = lVar18;
    }
    uVar17 = *(longlong *)(lVar16 + 0x50) + 1;
    if (*(ulonglong *)(lVar16 + 0x58) < uVar17) {
      uStack_50 = 0x2cb8bb;
      iStack_4c = 1;
      uVar7 = qvector_reserve(lVar16 + 0x48,*(undefined8 *)(lVar16 + 0x48),uVar17,0x18);
      *(undefined8 *)(lVar16 + 0x48) = uVar7;
    }
    lVar18 = *(longlong *)(lVar16 + 0x50);
    lVar11 = *(longlong *)(lVar16 + 0x48);
    *(undefined8 *)(lVar11 + lVar18 * 0x18) = uVar6;
    *(longlong *)(lVar11 + 8 + lVar18 * 0x18) = lVar10;
    *(longlong *)(lVar11 + 0x10 + lVar18 * 0x18) = lVar10;
    *(longlong *)(lVar16 + 0x50) = *(longlong *)(lVar16 + 0x50) + 1;
  }
  uStack_40 = _DAT_101fb7140 ^ (ulonglong)auStack_178;
  lStack_a8 = lVar16;
  pcStack_a0 = param_4;
  if ((param_4 == (char *)0x0) || (*param_4 == '\0')) {
    FUN_1002da5a0(lVar16,&UNK_1019b9e80);
    FUN_1002d1a50(lVar16);
    goto DAT_1002cc34e;
  }
  *(undefined8 *)(lVar16 + 0x10) = param_2;
  *(uint *)(lVar16 + 0x78) = param_5;
  if ((_debug & 0x4000) != 0) {
    *(uint *)(lVar16 + 0x78) = param_5 | 2;
  }
  uVar17 = **(ulonglong **)(lVar16 + 8);
  if (-1 < (longlong)uVar17) {
    lStack_128 = *(longlong *)(lRam0000000101fddb40 + 0x748);
    if ((uVar17 >> 10 & 1) == 0) {
      if (*(char *)(lStack_128 + 0x78) == '\0') {
        uVar8 = uVar17 & 0xfffffffffffffbff;
      }
      else {
        uVar8 = uVar17 | 0x400;
      }
      **(ulonglong **)(lVar16 + 8) = uVar8;
    }
    if ((uVar17 >> 0xb & 1) == 0) {
      uVar8 = **(ulonglong **)(lVar16 + 8);
      if (*(char *)(lStack_128 + 0x79) == '\0') {
        uVar8 = uVar8 & 0xfffffffffffff7ff;
      }
      else {
        uVar8 = uVar8 | 0x800;
      }
      **(ulonglong **)(lVar16 + 8) = uVar8;
    }
    uVar8 = *(ulonglong *)(lStack_128 + 0x80);
    if ((((byte)uVar17 ^ (byte)uVar8) & 0xf) != 0) {
      **(ulonglong **)(lVar16 + 8) =
           (uVar8 ^ **(ulonglong **)(lVar16 + 8)) & 0xfffffffffffffff0 ^ uVar8;
    }
    if ((*(longlong *)(lVar16 + 0x50) == 0) && (1 < *(ulonglong *)(lStack_128 + 0x50))) {
      parse_command_line(lVar16 + 0x48,0,*(undefined8 *)(lStack_128 + 0x48),0);
    }
    plVar13 = (longlong *)(lVar16 + 0x60);
    if ((*(longlong *)(lVar16 + 0x68) == 0) && (1 < *(ulonglong *)(lStack_128 + 0x68))) {
      uVar17 = *(ulonglong *)(lStack_128 + 0x60);
      uVar8 = (uVar17 - 1) + *(ulonglong *)(lStack_128 + 0x68);
      uStack_b0 = uVar8;
      if (uVar17 < uVar8) {
        do {
          uVar9 = func_0x0001015f0da8(uVar17,&UNK_101993de0);
          uVar19 = uVar8;
          if (uVar9 != 0) {
            uVar19 = uVar9;
          }
          lVar18 = uVar19 - uVar17;
          if (lVar18 != 0) {
            uVar8 = *(longlong *)(lVar16 + 0x68) + 1;
            if (*(ulonglong *)(lVar16 + 0x70) < uVar8) {
              lVar10 = qvector_reserve(plVar13,*plVar13,uVar8,0x18);
              *plVar13 = lVar10;
            }
            plVar14 = (longlong *)(*plVar13 + *(longlong *)(lVar16 + 0x68) * 0x18);
            *plVar14 = 0;
            plVar14[1] = 0;
            plVar14[2] = 0;
            *(longlong *)(lVar16 + 0x68) = *(longlong *)(lVar16 + 0x68) + 1;
            lStack_b8 = plVar14[1] + -1;
            if (plVar14[1] == 0) {
              lStack_b8 = 0;
            }
            uStack_c0 = lStack_b8 + 1 + lVar18;
            if ((ulonglong)plVar14[2] < uStack_c0) {
              lVar10 = qvector_reserve(plVar14,*plVar14,uStack_c0,1);
              *plVar14 = lVar10;
            }
            plVar14[1] = uStack_c0;
            *(undefined1 *)(lVar18 + lStack_b8 + *plVar14) = 0;
            func_0x0001015f0dc6(lStack_b8 + *plVar14,uVar17,lVar18);
            uVar8 = uStack_b0;
          }
          uVar17 = uVar9 + 1;
          if (uVar9 == 0) {
            uVar17 = uVar8;
          }
        } while (uVar17 < uVar8);
        lVar16 = lStack_a8;
        param_4 = pcStack_a0;
      }
      lVar18 = *(longlong *)(lStack_128 + 0x68) + -1;
      if (*(longlong *)(lStack_128 + 0x68) == 0) {
        lVar18 = 0;
      }
      if (lVar18 != 0) {
        strncmp(lVar18 + *(longlong *)(lStack_128 + 0x60) + -1,&UNK_101993de0,1);
      }
    }
  }
  uVar17 = **(ulonglong **)(lVar16 + 8);
  if ((uVar17 >> 0xb & 1) == 0) {
    if ((*(uint *)(lVar16 + 0x78) & 0x400000) != 0) {
      uVar17 = uVar17 | 0x1000;
      goto code_r0x0001002cbc2a;
    }
  }
  else {
    uVar17 = uVar17 & 0xffffffffffffefff;
code_r0x0001002cbc2a:
    **(ulonglong **)(lVar16 + 8) = uVar17;
  }
  uVar17 = **(ulonglong **)(lVar16 + 8);
  if ((uVar17 >> 10 & 1) != 0) {
    **(ulonglong **)(lVar16 + 8) = uVar17 | 0x200;
  }
  FUN_1002d46b0(lVar16,&puStack_d8,&UNK_1019b9e98,1);
  if (uStack_d0 < 2) {
    FUN_1002d4aa0(&puStack_d8);
    uStack_88 = 0;
    puStack_98 = (undefined *)0x0;
    lStack_90 = 0;
    puStack_98 = (undefined *)qvector_reserve(&puStack_98,0,8,1);
    lStack_90 = 8;
    func_0x0001015f0dc6(puStack_98,&UNK_1019b9e98,7);
    puStack_98[7] = 0;
    FUN_100056800(lVar16 + 0x48,&puStack_98);
    if (puStack_98 != (undefined *)0x0) {
      lStack_90 = 0;
      func_0x0001003afc60();
    }
    FUN_100057aa0(lVar16 + 0x48,&puStack_d8);
  }
  cVar4 = FUN_1002db990(lVar16);
  if (cVar4 == '\0') {
    FUN_1002d1a50(lVar16);
  }
  else {
    puVar12 = &UNK_10198c24b;
    if (uStack_d0 != 0) {
      puVar12 = puStack_d8;
    }
    puStack_98 = (undefined *)0x0;
    lStack_90 = 0;
    uStack_88 = 0;
    uStack_80 = 0;
    uVar6 = func_0x0001015f0e20(puVar12);
    FUN_100085fb0(&puStack_98,puVar12,uVar6);
    FUN_1015c1a30(auStack_78,&puStack_98);
    if (0xf < uStack_80) {
      if ((0xfff < uStack_80 + 1) &&
         ((undefined *)0x1f < puStack_98 + (-8 - *(longlong *)(puStack_98 + -8)))) {
        uStack_158 = 0;
        _invoke_watson(0,0,0,0);
        pcVar3 = (code *)swi(3);
        (*pcVar3)();
        return;
      }
      func_0x0001015ef9d4();
    }
    if ((iStack_4c == 0xf) && ((iStack_48 == 0x1b || (iStack_48 == 0)))) {
      uStack_88 = 0;
      puStack_98 = (undefined *)0x0;
      lStack_90 = 0;
      puStack_98 = (undefined *)qvector_reserve(&puStack_98,0,0x13,1);
      lStack_90 = 0x13;
      func_0x0001015f0dc6(puStack_98,&UNK_1019b9ea0,0x12);
      puStack_98[0x12] = 0;
      FUN_100056800(lVar16 + 0x48,&puStack_98);
      if (puStack_98 != (undefined *)0x0) {
        lStack_90 = 0;
        func_0x0001003afc60();
      }
    }
    puStack_140 = (undefined *)0x0;
    uStack_138 = 0;
    uStack_130 = 0;
    if ((*(byte *)(lVar16 + 0x78) & 0x40) == 0) {
      lVar18 = func_0x0001015f0e20(param_4);
      if (lVar18 != 0) {
        uVar17 = lVar18 + 1;
        puVar12 = (undefined *)0x0;
        if (uVar17 != 0) {
          puVar12 = (undefined *)qvector_reserve(&puStack_140,0,uVar17,1);
          puStack_140 = puVar12;
        }
        uStack_138 = uVar17;
        func_0x0001015f0dc6(puVar12,param_4,lVar18);
        puStack_140[lVar18] = 0;
      }
      if ((*(uint *)(lVar16 + 0x78) & 0x200000) != 0) {
        lVar18 = func_0x0001015f0dd2(param_4,0);
        if (*(char *)(lVar18 + -1) != ';') {
          lVar18 = uStack_138 - 1;
          if (uStack_138 == 0) {
            lVar18 = 0;
          }
          uVar17 = lVar18 + 2;
          if (uStack_130 < uVar17) {
            puStack_140 = (undefined *)qvector_reserve(&puStack_140,puStack_140,uVar17,1);
          }
          puStack_140[lVar18] = 0x3b;
          puStack_140[lVar18 + 1] = 0;
          uStack_138 = uVar17;
        }
      }
      FUN_10002b4d0(lVar16 + 0x18,&UNK_1019b9ed0,8);
code_r0x0001002cc0ef:
      puVar12 = &UNK_10198c24b;
      if (uStack_138 != 0) {
        puVar12 = puStack_140;
      }
      lVar18 = func_0x0001015f0da8(puVar12,&UNK_1019b9ee0);
      if ((lVar18 != 0) && (lVar18 - (longlong)puVar12 != -1)) {
        **(ulonglong **)(lVar16 + 8) = **(ulonglong **)(lVar16 + 8) | 0x1000;
      }
      if (1 < uStack_138) {
        FUN_1002daaa0(lVar16,&puStack_140);
      }
      FUN_1002cf090(*(longlong *)(lVar16 + 8) + 8);
      lVar18 = 0;
      if (*(longlong *)(lVar16 + 0x2d8) != 0) {
        plVar13 = *(longlong **)(lVar16 + 0x2d0);
        uVar2 = *(uint *)(lVar16 + 0x78);
        plVar14 = plVar13 + *(longlong *)(lVar16 + 0x2d8) * 8;
        for (; plVar13 != plVar14; plVar13 = plVar13 + 8) {
          if ((((int)plVar13[7] == 4) || ((int)plVar13[7] == 5)) || ((uVar2 & 0x100) == 0)) {
            uStack_118 = 0xffffffffffffffff;
            lStack_110 = 0;
            uStack_108 = 0;
            uStack_100 = 0;
            lStack_f8 = 0;
            uStack_f0 = 0;
            uStack_e8 = 0;
            uStack_e0 = 0;
            if (&lStack_f8 != plVar13) {
              lVar10 = plVar13[1] + -1;
              if (plVar13[1] == 0) {
                lVar10 = 0;
              }
              if (lVar10 != 0) {
                FUN_10002b4d0(&lStack_f8,*plVar13);
              }
            }
            if ((*(longlong *)(lVar16 + 0x2b8) != 0) &&
               (((iVar5 = *(int *)((longlong)plVar13 + 0x3c), iVar5 == 0x14fd || (iVar5 == 0x14ff))
                || ((iVar5 == 0x1500 || (iVar5 == 0x1501)))))) {
              FUN_1002dc110(lVar16,&lStack_f8);
            }
            if (&lStack_110 != plVar13 + 3) {
              lVar10 = plVar13[4] + -1;
              if (plVar13[4] == 0) {
                lVar10 = 0;
              }
              if (lVar10 == 0) {
                uStack_108 = 0;
              }
              else {
                FUN_10002b4d0(&lStack_110,plVar13[3]);
              }
            }
            iVar5 = (int)plVar13[6];
            if (((**(ulonglong **)(lVar16 + 8) & 0x4000000000000000) != 0) && (iVar5 != -1)) {
              iVar5 = iVar5 + -1;
            }
            uStack_118 = CONCAT44(*(undefined4 *)((longlong)plVar13 + 0x34),iVar5);
            if (((int)plVar13[7] == 4) || ((int)plVar13[7] == 5)) {
              uStack_e0 = 0;
            }
            else {
              uStack_e0 = 1;
            }
            FUN_1002da2c0(*(ulonglong **)(lVar16 + 8) + 1,&uStack_118);
            if (((int)plVar13[7] == 4) || ((int)plVar13[7] == 5)) {
              lVar18 = lVar18 + 1;
            }
            if (lStack_f8 != 0) {
              uStack_f0 = 0;
              func_0x0001003afc60();
              lStack_f8 = 0;
              uStack_e8 = 0;
            }
            if (lStack_110 != 0) {
              uStack_108 = 0;
              func_0x0001003afc60();
            }
          }
        }
      }
      FUN_1002d1400(lVar16,&UNK_1019b9f08,lVar18);
    }
    else {
      cVar4 = qfileexist();
      if (cVar4 == '\0') {
        FUN_1002da5a0(lVar16,&UNK_1019b9eb8,param_4);
        FUN_1002d1a50(lVar16);
      }
      else {
        lVar18 = func_0x0001015f0e20(param_4);
        if (lVar18 == 0) {
          *(undefined8 *)(lVar16 + 0x20) = 0;
        }
        else {
          FUN_10002b4d0(lVar16 + 0x18,param_4,lVar18);
        }
        puStack_98 = (undefined *)0x0;
        lStack_90 = 0;
        uStack_88 = 0;
        lVar18 = openR(param_4);
        if (lVar18 == 0) {
          lVar18 = qstrerror(0xffffffff);
          if ((lVar18 != 0) && (lVar10 = func_0x0001015f0e20(lVar18), lVar10 != 0)) {
            FUN_10002b4d0(&puStack_98,lVar18,lVar10);
          }
        }
        else {
          cStack_148 = '\0';
          lVar10 = qfsize(lVar18);
          if (lVar10 < 1) {
            FUN_10002b4d0(&puStack_98,&UNK_1019b9de8,0xf);
            qfclose(lVar18);
          }
          else {
            uVar17 = lVar10 + 1;
            if (uStack_138 < uVar17) {
              if (uStack_130 < uVar17) {
                puStack_140 = (undefined *)qvector_reserve(&puStack_140,puStack_140,uVar17,1);
              }
              func_0x0001015f0dcc(puStack_140 + uStack_138,0,uVar17 - uStack_138);
code_r0x0001002cbf34:
              uStack_138 = uVar17;
            }
            else if ((uVar17 != uStack_138) && (uVar17 < uStack_138)) goto code_r0x0001002cbf34;
            puStack_140[lVar10] = 0;
            lVar11 = qfread(lVar18,puStack_140,lVar10);
            if (lVar11 == lVar10) {
              cStack_148 = '\x01';
              puStack_140[lVar10] = 0;
            }
            else {
              lVar10 = qstrerror(0xffffffff);
              if ((lVar10 != 0) && (lVar11 = func_0x0001015f0e20(lVar10), lVar11 != 0)) {
                FUN_10002b4d0(&puStack_98,lVar10,lVar11);
              }
            }
            qfclose(lVar18);
            if (cStack_148 != '\0') {
              if (puStack_98 != (undefined *)0x0) {
                lStack_90 = 0;
                func_0x0001003afc60();
              }
              goto code_r0x0001002cc0ef;
            }
          }
        }
        puVar12 = &UNK_10198c24b;
        if (lStack_90 != 0) {
          puVar12 = puStack_98;
        }
        FUN_1002da5a0(lVar16,&UNK_101990938,param_4,puVar12);
        FUN_1002d1a50(lVar16);
        if (puStack_98 != (undefined *)0x0) {
          lStack_90 = 0;
          func_0x0001003afc60();
        }
      }
    }
    if (puStack_140 != (undefined *)0x0) {
      uStack_138 = 0;
      func_0x0001003afc60();
      puStack_140 = (undefined *)0x0;
      uStack_130 = 0;
    }
    FUN_1000891c0(auStack_78);
  }
  if (puStack_d8 != (undefined *)0x0) {
    uStack_d0 = 0;
    func_0x0001003afc60();
  }
DAT_1002cc34e:
  FUN_1015efaf0(uStack_40 ^ (ulonglong)auStack_178);
  return;
}

