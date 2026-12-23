// requested: ieee_realcvt
// resolved: ieee_realcvt @ 1000be7a0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined8 ieee_realcvt(ushort *param_1,longlong param_2,ushort param_3)

{
  char cVar1;
  bool bVar2;
  bool bVar3;
  char cVar4;
  undefined8 uVar5;
  short sVar6;
  byte bVar7;
  byte bVar8;
  ulonglong uVar9;
  ushort *puVar10;
  short sVar11;
  byte bVar12;
  int iVar13;
  undefined *unaff_RDI;
  ulonglong uVar14;
  uint uVar15;
  ulonglong uVar16;
  longlong lVar17;
  ushort uVar18;
  uint uVar19;
  undefined8 unaff_R15;
  undefined1 auStack_98 [32];
  undefined4 uStack_78;
  undefined *puStack_70;
  undefined4 auStack_68 [2];
  short sStack_60;
  ushort uStack_5e;
  ushort auStack_5c [10];
  short sStack_48;
  short sStack_46;
  ushort auStack_44 [6];
  undefined4 uStack_38;
  undefined2 uStack_34;
  undefined2 uStack_32;
  undefined *puStack_30;
  
                    /* 0xbe7a0  938  ieee_realcvt */
  if ((char)param_3 < '\0') {
    param_3 = param_3 & 0xff7f;
code_r0x0001000be7c6:
    if (((byte)param_3 & 7) == 5) {
      return 0xffffffff;
    }
    bVar3 = false;
    bVar2 = false;
    param_1 = (ushort *)((longlong)param_1 + (ulonglong)((param_3 & 7) * 2));
    if (7 < param_3) {
FUN_1003c64b0:
      param_3 = param_3 - 8;
      uVar9 = _DAT_101fb7140 ^ (ulonglong)auStack_98;
      sStack_48 = (short)uVar9;
      sStack_46 = (short)(uVar9 >> 0x10);
      auStack_44[0] = (ushort)(uVar9 >> 0x20);
      auStack_44[1] = (ushort)(uVar9 >> 0x30);
      if (param_3 == 5) {
        param_3 = 4;
      }
      uVar9 = (ulonglong)param_3;
      uVar19 = (uint)param_3;
      if (param_3 == 0) {
        auStack_68[0] = 0xb;
        uVar15 = 5;
      }
      else if (uVar19 == 1) {
        auStack_68[0] = 0x18;
        uVar15 = 8;
      }
      else if (uVar19 == 3) {
        auStack_68[0] = 0x35;
        uVar15 = 0xb;
      }
      else {
        if (uVar19 != 4) goto DAT_1003c6783;
        auStack_68[0] = 0x40;
        uVar15 = 0xf;
      }
      uStack_38 = (undefined4)unaff_R15;
      uStack_34 = (undefined2)((ulonglong)unaff_R15 >> 0x20);
      uStack_32 = (undefined2)((ulonglong)unaff_R15 >> 0x30);
      puStack_30 = unaff_RDI;
      emovi(param_2,&sStack_60);
      bVar12 = (byte)((ushort)-(ushort)(sStack_60 != 0) >> 8) & 0x80;
      if (uStack_5e == 0) {
code_r0x0001003c6703:
        bVar7 = bVar12;
        if (!bVar3) {
          bVar7 = 0;
        }
        bVar8 = 0;
        if (!bVar3) {
          bVar8 = bVar12;
        }
        *(byte *)param_1 = bVar7;
        *(byte *)((longlong)param_1 + 1) = bVar8;
        if (param_3 != 0) {
          if (bVar3) {
            do {
              param_1 = param_1 + 1;
              *param_1 = 0;
              uVar9 = uVar9 - 1;
            } while (uVar9 != 0);
          }
          else {
            for (uVar9 = (ulonglong)param_3; uVar9 != 0; uVar9 = uVar9 - 1) {
              param_1 = param_1 + -1;
              *param_1 = 0;
            }
          }
        }
      }
      else {
        sVar11 = 0;
        if (uVar15 < 0x10) {
          sVar11 = 1 << (sbyte)uVar15;
        }
        uVar18 = sVar11 - 1U;
        if (uStack_5e != 0x7fff) {
          sVar6 = 0;
          if (uVar15 - 1 < 0x10) {
            sVar6 = 1 << ((byte)(uVar15 - 1) & 0x1f);
          }
          uStack_78 = auStack_68[0];
          cVar4 = emdnorm(&sStack_60,0,0,sVar6 + uStack_5e + -0x4000);
          if ((cVar4 == '\0') || ((ushort)(sVar11 - 1U) <= uStack_5e)) goto DAT_1003c6783;
          if (uStack_5e == 0) goto code_r0x0001003c6703;
          uVar18 = uStack_5e;
        }
        if (param_3 != 4) {
          eshift(&sStack_60,0x10 - uVar15);
        }
        uVar15 = 0xf - uVar15;
        if (0 < (int)uVar15) {
          sVar11 = 0;
          if (uVar15 < 0x10) {
            sVar11 = 1 << ((byte)uVar15 & 0x1f);
          }
          uVar18 = sVar11 - 1U & auStack_5c[0] | uVar18 << ((byte)uVar15 & 0x1f);
        }
        bVar12 = bVar12 | (byte)(uVar18 >> 8);
        bVar7 = (byte)uVar18;
        if (!bVar3) {
          bVar7 = bVar12;
          bVar12 = (byte)uVar18;
        }
        *(byte *)param_1 = bVar12;
        *(byte *)((longlong)param_1 + 1) = bVar7;
        if (uVar19 != 0) {
          if (bVar3) {
            puVar10 = auStack_5c + 1;
            do {
              uVar18 = *puVar10;
              *(char *)((longlong)puVar10 + ((longlong)param_1 - (longlong)(auStack_5c + 1)) + 3) =
                   (char)uVar18;
              puVar10 = puVar10 + 1;
              *(char *)((longlong)puVar10 + ((longlong)param_1 - (longlong)(auStack_5c + 1))) =
                   (char)(uVar18 >> 8);
              uVar9 = uVar9 - 1;
            } while (uVar9 != 0);
          }
          else if ((longlong)(int)uVar19 != 0) {
            lVar17 = 1;
            do {
              uVar18 = auStack_5c[lVar17];
              lVar17 = lVar17 + 1;
              *(char *)(param_1 + -1) = (char)uVar18;
              *(char *)((longlong)param_1 + -1) = (char)(uVar18 >> 8);
              param_1 = param_1 + -1;
            } while (lVar17 <= (int)uVar19);
          }
        }
      }
DAT_1003c6783:
      uVar5 = FUN_1015efaf0(CONCAT26(auStack_44[1],
                                     CONCAT24(auStack_44[0],CONCAT22(sStack_46,sStack_48))) ^
                            (ulonglong)auStack_98);
      return uVar5;
    }
  }
  else {
    puStack_30 = &UNK_1000be7f3;
    cVar4 = getinf_flag(3,0x20);
    if (cVar4 == '\0') goto code_r0x0001000be7c6;
    bVar2 = true;
    bVar3 = bVar2;
    if (7 < param_3) goto FUN_1003c64b0;
  }
  uVar9 = (ulonglong)param_3;
  puStack_30 = (undefined *)(_DAT_101fb7140 ^ (ulonglong)auStack_68);
  bVar12 = 4;
  if (param_3 == 5) {
    uVar9 = 4;
  }
  sVar11 = (short)uVar9;
  iVar13 = (int)uVar9;
  if (iVar13 == 0) {
    uVar19 = 5;
    uVar5 = 0xfffffff5;
  }
  else if (iVar13 == 1) {
    uVar19 = 8;
    uVar5 = 0xfffffff8;
    bVar12 = 7;
  }
  else if (iVar13 == 3) {
    uVar19 = 0xb;
    uVar5 = 0xfffffffb;
    bVar12 = 10;
  }
  else {
    if (iVar13 != 4) goto DAT_1003c6438;
    uVar19 = 0xf;
    uVar5 = 0xffffffff;
    bVar12 = 0xe;
  }
  uVar14 = 0;
  uStack_34 = 0;
  auStack_44[0] = 0;
  auStack_44[1] = 0;
  auStack_44[2] = 0;
  auStack_44[3] = 0;
  auStack_44[4] = 0;
  auStack_44[5] = 0;
  uStack_38 = 0;
  if (bVar2) {
    cVar4 = (char)*param_1;
    cVar1 = *(char *)((longlong)param_1 + 1);
  }
  else {
    cVar4 = *(char *)((longlong)param_1 + 1);
    cVar1 = (char)*param_1;
  }
  uVar15 = 0xf - uVar19;
  uVar18 = CONCAT11(cVar4,cVar1) & 0x7fff;
  sStack_48 = (short)cVar4 >> 7;
  if (0 < (int)uVar15) {
    sVar6 = 0;
    if (uVar15 < 0x10) {
      sVar6 = 1 << ((byte)uVar15 & 0x1f);
    }
    auStack_44[0] = sVar6 - 1U & uVar18;
    uVar18 = uVar18 >> ((byte)uVar15 & 0x1f);
  }
  if (uVar18 == 0) {
    sStack_46 = 0;
  }
  else {
    if (sVar11 == 4) {
      if (bVar2) {
        bVar7 = (byte)param_1[1];
      }
      else {
        bVar7 = *(byte *)((longlong)param_1 + -1);
      }
      if (-1 < (short)((ushort)bVar7 << 8)) goto DAT_1003c6438;
    }
    else {
      auStack_44[0] = auStack_44[0] | (ushort)(1 << (uVar15 & 0x1f));
    }
    sVar6 = 0;
    if (uVar19 < 0x10) {
      sVar6 = 1 << (sbyte)uVar19;
    }
    if (uVar18 == (ushort)(sVar6 - 1U)) {
      sStack_46 = 0x7fff;
    }
    else {
      sVar6 = 0;
      if (uVar19 - 1 < 0x10) {
        sVar6 = 1 << ((byte)(uVar19 - 1) & 0x1f);
      }
      sStack_46 = (uVar18 - sVar6) + 0x4000;
    }
  }
  if (iVar13 != 0) {
    if (bVar2) {
      puVar10 = auStack_44;
      uVar16 = uVar9;
      do {
        puVar10 = puVar10 + 1;
        *puVar10 = CONCAT11(*(char *)((longlong)puVar10 +
                                     (longlong)
                                     ((longlong)param_1 + (2 - (longlong)(auStack_44 + 1)))),
                            *(char *)((longlong)puVar10 +
                                     (longlong)
                                     ((longlong)param_1 + (3 - (longlong)(auStack_44 + 1)))));
        uVar16 = uVar16 - 1;
      } while (uVar16 != 0);
    }
    else {
      uVar9 = (ulonglong)iVar13;
      if (uVar9 != 0) {
        lVar17 = 1;
        do {
          param_1 = param_1 + -1;
          auStack_44[lVar17] = *param_1;
          lVar17 = lVar17 + 1;
        } while (lVar17 <= (longlong)uVar9);
      }
    }
  }
  if (uVar18 == 0) {
    if ((sVar11 == 0) && (auStack_44[0] != 0)) {
      uVar5 = 0xfffffff6;
      if (bVar12 < 0x10) {
        uVar14 = (ulonglong)(ushort)(1 << bVar12);
      }
      sStack_46 = 0x4000 - (short)uVar14;
      goto code_r0x0001003c6400;
    }
    do {
      if (auStack_44[uVar14] != 0) goto DAT_1003c6438;
      uVar14 = uVar14 + 1;
    } while ((longlong)uVar14 <= (longlong)uVar9);
  }
  else if (sVar11 != 4) {
code_r0x0001003c6400:
    puStack_70 = &UNK_1003c640a;
    eshift(&sStack_48,uVar5);
  }
  if (param_2 != 0) {
    puStack_70 = &UNK_1003c641c;
    emovo(&sStack_48,param_2);
  }
DAT_1003c6438:
  puStack_70 = &UNK_1003c644a;
  uVar5 = FUN_1015efaf0((ulonglong)puStack_30 ^ (ulonglong)auStack_68);
  return uVar5;
}

