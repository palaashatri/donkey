// requested: declaration_compiler_t__compile
// resolved: declaration_compiler_t__compile @ 1002fbc30


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void declaration_compiler_t__compile
               (longlong param_1,undefined8 param_2,undefined8 param_3,char *param_4,uint param_5)

{
  uint uVar1;
  code *pcVar2;
  char cVar3;
  int iVar4;
  ulonglong uVar5;
  ulonglong uVar6;
  longlong lVar7;
  ulonglong uVar8;
  undefined8 uVar9;
  longlong lVar10;
  undefined *puVar11;
  longlong *plVar12;
  longlong *plVar13;
  longlong lVar14;
  ulonglong uVar16;
  longlong lVar15;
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
  undefined1 auStack_78 [44];
  int iStack_4c;
  int iStack_48;
  ulonglong uStack_40;
  
                    /* 0x2fbc30  261  declaration_compiler_t__compile */
  lVar14 = *(longlong *)(param_1 + 0x20);
  FUN_1002da5e0();
  parse_command_line(lVar14 + 0x48,0,param_3,0);
  uStack_40 = _DAT_101fb7140 ^ (ulonglong)auStack_178;
  lStack_a8 = lVar14;
  pcStack_a0 = param_4;
  if ((param_4 == (char *)0x0) || (*param_4 == '\0')) {
    FUN_1002da5a0(lVar14,&UNK_1019b9e80);
    FUN_1002d1a50(lVar14);
    goto DAT_1002cc34e;
  }
  *(undefined8 *)(lVar14 + 0x10) = param_2;
  *(uint *)(lVar14 + 0x78) = param_5;
  if ((_debug & 0x4000) != 0) {
    *(uint *)(lVar14 + 0x78) = param_5 | 2;
  }
  uVar8 = **(ulonglong **)(lVar14 + 8);
  if (-1 < (longlong)uVar8) {
    lStack_128 = *(longlong *)(lRam0000000101fddb40 + 0x748);
    if ((uVar8 >> 10 & 1) == 0) {
      if (*(char *)(lStack_128 + 0x78) == '\0') {
        uVar5 = uVar8 & 0xfffffffffffffbff;
      }
      else {
        uVar5 = uVar8 | 0x400;
      }
      **(ulonglong **)(lVar14 + 8) = uVar5;
    }
    if ((uVar8 >> 0xb & 1) == 0) {
      uVar5 = **(ulonglong **)(lVar14 + 8);
      if (*(char *)(lStack_128 + 0x79) == '\0') {
        uVar5 = uVar5 & 0xfffffffffffff7ff;
      }
      else {
        uVar5 = uVar5 | 0x800;
      }
      **(ulonglong **)(lVar14 + 8) = uVar5;
    }
    uVar5 = *(ulonglong *)(lStack_128 + 0x80);
    if ((((byte)uVar8 ^ (byte)uVar5) & 0xf) != 0) {
      **(ulonglong **)(lVar14 + 8) =
           (uVar5 ^ **(ulonglong **)(lVar14 + 8)) & 0xfffffffffffffff0 ^ uVar5;
    }
    if ((*(longlong *)(lVar14 + 0x50) == 0) && (1 < *(ulonglong *)(lStack_128 + 0x50))) {
      parse_command_line(lVar14 + 0x48,0,*(undefined8 *)(lStack_128 + 0x48),0);
    }
    plVar12 = (longlong *)(lVar14 + 0x60);
    if ((*(longlong *)(lVar14 + 0x68) == 0) && (1 < *(ulonglong *)(lStack_128 + 0x68))) {
      uVar8 = *(ulonglong *)(lStack_128 + 0x60);
      uVar5 = (uVar8 - 1) + *(ulonglong *)(lStack_128 + 0x68);
      uStack_b0 = uVar5;
      if (uVar8 < uVar5) {
        do {
          uVar6 = func_0x0001015f0da8(uVar8,&UNK_101993de0);
          uVar16 = uVar5;
          if (uVar6 != 0) {
            uVar16 = uVar6;
          }
          lVar15 = uVar16 - uVar8;
          if (lVar15 != 0) {
            uVar5 = *(longlong *)(lVar14 + 0x68) + 1;
            if (*(ulonglong *)(lVar14 + 0x70) < uVar5) {
              lVar7 = qvector_reserve(plVar12,*plVar12,uVar5,0x18);
              *plVar12 = lVar7;
            }
            plVar13 = (longlong *)(*plVar12 + *(longlong *)(lVar14 + 0x68) * 0x18);
            *plVar13 = 0;
            plVar13[1] = 0;
            plVar13[2] = 0;
            *(longlong *)(lVar14 + 0x68) = *(longlong *)(lVar14 + 0x68) + 1;
            lStack_b8 = plVar13[1] + -1;
            if (plVar13[1] == 0) {
              lStack_b8 = 0;
            }
            uStack_c0 = lStack_b8 + 1 + lVar15;
            if ((ulonglong)plVar13[2] < uStack_c0) {
              lVar7 = qvector_reserve(plVar13,*plVar13,uStack_c0,1);
              *plVar13 = lVar7;
            }
            plVar13[1] = uStack_c0;
            *(undefined1 *)(lVar15 + lStack_b8 + *plVar13) = 0;
            func_0x0001015f0dc6(lStack_b8 + *plVar13,uVar8,lVar15);
            uVar5 = uStack_b0;
          }
          uVar8 = uVar6 + 1;
          if (uVar6 == 0) {
            uVar8 = uVar5;
          }
        } while (uVar8 < uVar5);
        lVar14 = lStack_a8;
        param_4 = pcStack_a0;
      }
      lVar15 = *(longlong *)(lStack_128 + 0x68) + -1;
      if (*(longlong *)(lStack_128 + 0x68) == 0) {
        lVar15 = 0;
      }
      if (lVar15 != 0) {
        strncmp(lVar15 + *(longlong *)(lStack_128 + 0x60) + -1,&UNK_101993de0,1);
      }
    }
  }
  uVar8 = **(ulonglong **)(lVar14 + 8);
  if ((uVar8 >> 0xb & 1) == 0) {
    if ((*(uint *)(lVar14 + 0x78) & 0x400000) != 0) {
      uVar8 = uVar8 | 0x1000;
      goto code_r0x0001002cbc2a;
    }
  }
  else {
    uVar8 = uVar8 & 0xffffffffffffefff;
code_r0x0001002cbc2a:
    **(ulonglong **)(lVar14 + 8) = uVar8;
  }
  uVar8 = **(ulonglong **)(lVar14 + 8);
  if ((uVar8 >> 10 & 1) != 0) {
    **(ulonglong **)(lVar14 + 8) = uVar8 | 0x200;
  }
  FUN_1002d46b0(lVar14,&puStack_d8,&UNK_1019b9e98,1);
  if (uStack_d0 < 2) {
    FUN_1002d4aa0(&puStack_d8);
    uStack_88 = 0;
    puStack_98 = (undefined *)0x0;
    lStack_90 = 0;
    puStack_98 = (undefined *)qvector_reserve(&puStack_98,0,8,1);
    lStack_90 = 8;
    func_0x0001015f0dc6(puStack_98,&UNK_1019b9e98,7);
    puStack_98[7] = 0;
    FUN_100056800(lVar14 + 0x48,&puStack_98);
    if (puStack_98 != (undefined *)0x0) {
      lStack_90 = 0;
      func_0x0001003afc60();
    }
    FUN_100057aa0(lVar14 + 0x48,&puStack_d8);
  }
  cVar3 = FUN_1002db990(lVar14);
  if (cVar3 == '\0') {
    FUN_1002d1a50(lVar14);
  }
  else {
    puVar11 = &UNK_10198c24b;
    if (uStack_d0 != 0) {
      puVar11 = puStack_d8;
    }
    puStack_98 = (undefined *)0x0;
    lStack_90 = 0;
    uStack_88 = 0;
    uStack_80 = 0;
    uVar9 = func_0x0001015f0e20(puVar11);
    FUN_100085fb0(&puStack_98,puVar11,uVar9);
    FUN_1015c1a30(auStack_78,&puStack_98);
    if (0xf < uStack_80) {
      if ((0xfff < uStack_80 + 1) &&
         ((undefined *)0x1f < puStack_98 + (-8 - *(longlong *)(puStack_98 + -8)))) {
        uStack_158 = 0;
        _invoke_watson(0,0,0,0);
        pcVar2 = (code *)swi(3);
        (*pcVar2)();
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
      FUN_100056800(lVar14 + 0x48,&puStack_98);
      if (puStack_98 != (undefined *)0x0) {
        lStack_90 = 0;
        func_0x0001003afc60();
      }
    }
    puStack_140 = (undefined *)0x0;
    uStack_138 = 0;
    uStack_130 = 0;
    if ((*(byte *)(lVar14 + 0x78) & 0x40) == 0) {
      lVar15 = func_0x0001015f0e20(param_4);
      if (lVar15 != 0) {
        uVar8 = lVar15 + 1;
        puVar11 = (undefined *)0x0;
        if (uVar8 != 0) {
          puVar11 = (undefined *)qvector_reserve(&puStack_140,0,uVar8,1);
          puStack_140 = puVar11;
        }
        uStack_138 = uVar8;
        func_0x0001015f0dc6(puVar11,param_4,lVar15);
        puStack_140[lVar15] = 0;
      }
      if ((*(uint *)(lVar14 + 0x78) & 0x200000) != 0) {
        lVar15 = func_0x0001015f0dd2(param_4,0);
        if (*(char *)(lVar15 + -1) != ';') {
          lVar15 = uStack_138 - 1;
          if (uStack_138 == 0) {
            lVar15 = 0;
          }
          uVar8 = lVar15 + 2;
          if (uStack_130 < uVar8) {
            puStack_140 = (undefined *)qvector_reserve(&puStack_140,puStack_140,uVar8,1);
          }
          puStack_140[lVar15] = 0x3b;
          puStack_140[lVar15 + 1] = 0;
          uStack_138 = uVar8;
        }
      }
      FUN_10002b4d0(lVar14 + 0x18,&UNK_1019b9ed0,8);
code_r0x0001002cc0ef:
      puVar11 = &UNK_10198c24b;
      if (uStack_138 != 0) {
        puVar11 = puStack_140;
      }
      lVar15 = func_0x0001015f0da8(puVar11,&UNK_1019b9ee0);
      if ((lVar15 != 0) && (lVar15 - (longlong)puVar11 != -1)) {
        **(ulonglong **)(lVar14 + 8) = **(ulonglong **)(lVar14 + 8) | 0x1000;
      }
      if (1 < uStack_138) {
        FUN_1002daaa0(lVar14,&puStack_140);
      }
      FUN_1002cf090(*(longlong *)(lVar14 + 8) + 8);
      lVar15 = 0;
      if (*(longlong *)(lVar14 + 0x2d8) != 0) {
        plVar12 = *(longlong **)(lVar14 + 0x2d0);
        uVar1 = *(uint *)(lVar14 + 0x78);
        plVar13 = plVar12 + *(longlong *)(lVar14 + 0x2d8) * 8;
        for (; plVar12 != plVar13; plVar12 = plVar12 + 8) {
          if ((((int)plVar12[7] == 4) || ((int)plVar12[7] == 5)) || ((uVar1 & 0x100) == 0)) {
            uStack_118 = 0xffffffffffffffff;
            lStack_110 = 0;
            uStack_108 = 0;
            uStack_100 = 0;
            lStack_f8 = 0;
            uStack_f0 = 0;
            uStack_e8 = 0;
            uStack_e0 = 0;
            if (&lStack_f8 != plVar12) {
              lVar7 = plVar12[1] + -1;
              if (plVar12[1] == 0) {
                lVar7 = 0;
              }
              if (lVar7 != 0) {
                FUN_10002b4d0(&lStack_f8,*plVar12);
              }
            }
            if ((*(longlong *)(lVar14 + 0x2b8) != 0) &&
               (((iVar4 = *(int *)((longlong)plVar12 + 0x3c), iVar4 == 0x14fd || (iVar4 == 0x14ff))
                || ((iVar4 == 0x1500 || (iVar4 == 0x1501)))))) {
              FUN_1002dc110(lVar14,&lStack_f8);
            }
            if (&lStack_110 != plVar12 + 3) {
              lVar7 = plVar12[4] + -1;
              if (plVar12[4] == 0) {
                lVar7 = 0;
              }
              if (lVar7 == 0) {
                uStack_108 = 0;
              }
              else {
                FUN_10002b4d0(&lStack_110,plVar12[3]);
              }
            }
            iVar4 = (int)plVar12[6];
            if (((**(ulonglong **)(lVar14 + 8) & 0x4000000000000000) != 0) && (iVar4 != -1)) {
              iVar4 = iVar4 + -1;
            }
            uStack_118 = CONCAT44(*(undefined4 *)((longlong)plVar12 + 0x34),iVar4);
            if (((int)plVar12[7] == 4) || ((int)plVar12[7] == 5)) {
              uStack_e0 = 0;
            }
            else {
              uStack_e0 = 1;
            }
            FUN_1002da2c0(*(ulonglong **)(lVar14 + 8) + 1,&uStack_118);
            if (((int)plVar12[7] == 4) || ((int)plVar12[7] == 5)) {
              lVar15 = lVar15 + 1;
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
      FUN_1002d1400(lVar14,&UNK_1019b9f08,lVar15);
    }
    else {
      cVar3 = qfileexist();
      if (cVar3 == '\0') {
        FUN_1002da5a0(lVar14,&UNK_1019b9eb8,param_4);
        FUN_1002d1a50(lVar14);
      }
      else {
        lVar15 = func_0x0001015f0e20(param_4);
        if (lVar15 == 0) {
          *(undefined8 *)(lVar14 + 0x20) = 0;
        }
        else {
          FUN_10002b4d0(lVar14 + 0x18,param_4,lVar15);
        }
        puStack_98 = (undefined *)0x0;
        lStack_90 = 0;
        uStack_88 = 0;
        lVar15 = openR(param_4);
        if (lVar15 == 0) {
          lVar15 = qstrerror(0xffffffff);
          if ((lVar15 != 0) && (lVar7 = func_0x0001015f0e20(lVar15), lVar7 != 0)) {
            FUN_10002b4d0(&puStack_98,lVar15,lVar7);
          }
        }
        else {
          cStack_148 = '\0';
          lVar7 = qfsize(lVar15);
          if (lVar7 < 1) {
            FUN_10002b4d0(&puStack_98,&UNK_1019b9de8,0xf);
            qfclose(lVar15);
          }
          else {
            uVar8 = lVar7 + 1;
            if (uStack_138 < uVar8) {
              if (uStack_130 < uVar8) {
                puStack_140 = (undefined *)qvector_reserve(&puStack_140,puStack_140,uVar8,1);
              }
              func_0x0001015f0dcc(puStack_140 + uStack_138,0,uVar8 - uStack_138);
code_r0x0001002cbf34:
              uStack_138 = uVar8;
            }
            else if ((uVar8 != uStack_138) && (uVar8 < uStack_138)) goto code_r0x0001002cbf34;
            puStack_140[lVar7] = 0;
            lVar10 = qfread(lVar15,puStack_140,lVar7);
            if (lVar10 == lVar7) {
              cStack_148 = '\x01';
              puStack_140[lVar7] = 0;
            }
            else {
              lVar7 = qstrerror(0xffffffff);
              if ((lVar7 != 0) && (lVar10 = func_0x0001015f0e20(lVar7), lVar10 != 0)) {
                FUN_10002b4d0(&puStack_98,lVar7,lVar10);
              }
            }
            qfclose(lVar15);
            if (cStack_148 != '\0') {
              if (puStack_98 != (undefined *)0x0) {
                lStack_90 = 0;
                func_0x0001003afc60();
              }
              goto code_r0x0001002cc0ef;
            }
          }
        }
        puVar11 = &UNK_10198c24b;
        if (lStack_90 != 0) {
          puVar11 = puStack_98;
        }
        FUN_1002da5a0(lVar14,&UNK_101990938,param_4,puVar11);
        FUN_1002d1a50(lVar14);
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

