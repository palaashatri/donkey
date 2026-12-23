// requested: lexcompare_tinfo
// resolved: lexcompare_tinfo @ 1000e21e0


/* WARNING: Removing unreachable block (ram,0x0001000c71d8) */
/* WARNING: Removing unreachable block (ram,0x0001000c7292) */
/* WARNING: Removing unreachable block (ram,0x0001000c7297) */
/* WARNING: Removing unreachable block (ram,0x0001000c72ea) */
/* WARNING: Removing unreachable block (ram,0x0001000c720d) */
/* WARNING: Removing unreachable block (ram,0x0001000c7212) */
/* WARNING: Removing unreachable block (ram,0x0001000c72b4) */
/* WARNING: Removing unreachable block (ram,0x0001000c7239) */
/* WARNING: Removing unreachable block (ram,0x0001000c7243) */

ulonglong lexcompare_tinfo(ulonglong param_1,ulonglong param_2)

{
  undefined8 *puVar1;
  undefined8 uVar2;
  ulonglong uVar3;
  ulonglong uVar4;
  longlong *plVar5;
  code *pcVar6;
  byte bVar7;
  byte bVar8;
  uint uVar9;
  uint uVar10;
  ulonglong *puVar11;
  ulonglong uVar12;
  longlong lVar13;
  undefined *puVar14;
  undefined *puVar15;
  uint uVar16;
  ulonglong *puVar17;
  undefined8 *puVar18;
  ulonglong uVar19;
  int iVar20;
  bool bVar21;
  bool bVar22;
  longlong alStack_48 [2];
  
                    /* 0xe21e0  1061  lexcompare_tinfo */
  plVar5 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  if (param_1 == param_2) {
    return 0;
  }
  bVar7 = (byte)param_1;
  uVar2 = *(undefined8 *)(*plVar5 + 0x700);
  bVar8 = (byte)param_2;
  bVar21 = (bVar7 & 0xc0) < (bVar8 & 0xc0);
  bVar22 = (bVar7 & 0xc0) == (bVar8 & 0xc0);
  if (!bVar22) goto code_r0x0001000d5e51;
  uVar10 = 0;
  if (param_1 < 0x100) {
    puVar11 = (ulonglong *)0x0;
  }
  else {
    puVar11 = (ulonglong *)FUN_1000d2390(uVar2,param_1,param_2,0);
    if ((*(byte *)((longlong)puVar11 + 0x44) & 0x70) == 0x70) {
      if (*puVar11 < 0x100) {
        puVar11 = (ulonglong *)0x0;
      }
      else {
        puVar11 = (ulonglong *)FUN_1000d2390(uVar2);
      }
    }
  }
  if (param_2 < 0x100) {
    puVar17 = (ulonglong *)0x0;
  }
  else {
    puVar17 = (ulonglong *)FUN_1000d2390(uVar2,param_2);
    if ((*(byte *)((longlong)puVar17 + 0x44) & 0x70) == 0x70) {
      if (*puVar17 < 0x100) {
        puVar17 = (ulonglong *)0x0;
      }
      else {
        puVar17 = (ulonglong *)FUN_1000d2390(uVar2);
      }
    }
  }
  if (puVar11 == (ulonglong *)0x0) {
    if (puVar17 != (ulonglong *)0x0) {
      return 0xffffffff;
    }
    if ((bVar7 != bVar8) && (uVar10 = 0xffffffff, bVar8 < bVar7)) {
      uVar10 = 1;
    }
    return (ulonglong)uVar10;
  }
  if (puVar17 == (ulonglong *)0x0) {
    return 1;
  }
  if (puVar11 == puVar17) {
    return 0;
  }
  if (puVar11[4] != 0) {
    if (puVar17[4] == 0) {
      return 1;
    }
    plVar5 = *(longlong **)(*plVar5 + 0x700);
    puVar18 = *(undefined8 **)puVar17[4];
    puVar1 = *(undefined8 **)puVar11[4];
    if (puVar1 == puVar18) {
      alStack_48[0] = 0;
      alStack_48[1] = 0;
      uVar10 = FUN_1000da0a0(*(undefined8 *)(*plVar5 + 0x668),alStack_48 + 3,puVar11,0);
      uVar9 = FUN_1000da0a0(*(undefined8 *)(*plVar5 + 0x668),alStack_48,puVar17,0);
      if ((uVar10 != 0) && (uVar9 != 0)) {
        if (uVar10 == uVar9) {
          uVar16 = 0;
        }
        else {
          uVar16 = 1;
          if (uVar10 < uVar9) {
            uVar16 = 0xffffffff;
          }
        }
        if (alStack_48[0] != 0) {
          alStack_48[1] = 0;
          func_0x0001003afc60();
        }
        return (ulonglong)uVar16;
      }
      if (uVar10 != 0) {
        if (alStack_48[0] != 0) {
          alStack_48[1] = 0;
          func_0x0001003afc60(alStack_48[0]);
        }
        return 0xffffffff;
      }
      if (uVar9 == 0) {
        if (alStack_48[0] == 0) {
          if (under_debugger != '\0') {
            pcVar6 = (code *)swi(3);
            uVar12 = (*pcVar6)();
            return uVar12;
          }
          interr(0x428);
          goto code_r0x0001000c7313;
        }
        alStack_48[1] = 0;
        func_0x0001003afc60(alStack_48[0]);
      }
      else if (alStack_48[0] != 0) {
        alStack_48[1] = 0;
        func_0x0001003afc60(alStack_48[0]);
      }
    }
    else {
      if (puVar1 == (undefined8 *)0x0) {
        return 0xffffffff;
      }
      if (puVar18 != (undefined8 *)0x0) {
        uVar12 = func_0x0001015f0e32(*puVar1,*puVar18);
        if ((int)uVar12 != 0) {
          return uVar12;
        }
code_r0x0001000c7313:
        if (under_debugger == '\0') {
          interr(0x4c4);
          pcVar6 = (code *)swi(3);
          uVar12 = (*pcVar6)();
          return uVar12;
        }
        pcVar6 = (code *)swi(3);
        uVar12 = (*pcVar6)();
        return uVar12;
      }
    }
    return 1;
  }
  if (puVar17[4] != 0) {
    return 0xffffffff;
  }
  alStack_48[1] = 0;
  alStack_48[0] = 0;
  bVar7 = FUN_1000d1370(puVar11,*plVar5,2,param_1,0,0);
  alStack_48[1] = 0;
  alStack_48[0] = 0;
  bVar8 = FUN_1000d1370(puVar17,*plVar5,2,param_2,0,0);
  if (bVar7 != bVar8) {
    uVar10 = 0xffffffff;
    if (bVar8 < bVar7) {
      uVar10 = 1;
    }
    return (ulonglong)uVar10;
  }
  bVar8 = bVar7 & 0xf;
  if (bVar8 == 10) {
    uVar12 = func_0x0001000ca790(puVar11,puVar17);
    if ((int)uVar12 != 0) {
      return uVar12;
    }
    bVar21 = *(byte *)((longlong)puVar11 + 0x1c) < *(byte *)((longlong)puVar17 + 0x1c);
    bVar22 = *(byte *)((longlong)puVar11 + 0x1c) == *(byte *)((longlong)puVar17 + 0x1c);
    if (!bVar22) goto code_r0x0001000d5e51;
    uVar12 = func_0x0001000ca790(puVar11 + 1,puVar17 + 1);
    if ((int)uVar12 != 0) {
      return uVar12;
    }
    iVar20 = (int)puVar11[3];
    if (iVar20 != (int)puVar17[3]) {
      uVar12 = 0xffffffff;
      if ((int)puVar17[3] < iVar20) {
        uVar12 = 1;
      }
      return uVar12;
    }
    if (iVar20 == 0) goto code_r0x0001000d5edb;
    uVar12 = func_0x0001000ca790(puVar11 + 2,puVar17 + 2);
  }
  else {
    if (bVar8 == 0xb) {
      uVar12 = func_0x0001000ca790(puVar11,puVar17);
      if ((int)uVar12 != 0) {
        return uVar12;
      }
      bVar21 = (uint)puVar11[1] < (uint)puVar17[1];
      bVar22 = false;
      if ((uint)puVar11[1] == (uint)puVar17[1]) {
        bVar21 = *(uint *)((longlong)puVar11 + 0xc) < *(uint *)((longlong)puVar17 + 0xc);
        bVar22 = false;
        if (*(uint *)((longlong)puVar11 + 0xc) == *(uint *)((longlong)puVar17 + 0xc))
        goto code_r0x0001000d5edb;
      }
code_r0x0001000d5e51:
      uVar12 = 0xffffffff;
      if (!bVar21 && !bVar22) {
        uVar12 = 1;
      }
      return uVar12;
    }
    if (bVar8 == 0xc) {
      uVar12 = FUN_1000d5960(*puVar11,*puVar17);
    }
    else if (bVar8 == 0xd) {
      if (((bVar7 & 0x30) == 0) || ((bVar7 & 0x30) == 0x10)) {
        uVar12 = FUN_1000d6090(*puVar11,*puVar17);
      }
      else {
        if ((bVar7 & 0x30) != 0x20) {
          if (under_debugger == '\0') {
            interr(0x429);
            pcVar6 = (code *)swi(3);
            uVar12 = (*pcVar6)();
            return uVar12;
          }
          pcVar6 = (code *)swi(3);
          uVar12 = (*pcVar6)();
          return uVar12;
        }
        uVar12 = FUN_1000d57e0(*puVar11,*puVar17);
      }
    }
    else {
      if (bVar8 != 0xe) {
        uVar12 = 0;
        goto code_r0x0001000d5edb;
      }
      uVar12 = func_0x0001000ca750(puVar11,puVar17);
    }
  }
  if ((int)uVar12 != 0) {
    return uVar12;
  }
code_r0x0001000d5edb:
  puVar18 = (undefined8 *)puVar11[5];
  plVar5 = (longlong *)puVar17[5];
  if (puVar18 == (undefined8 *)0x0) {
    if (plVar5 == (longlong *)0x0) {
      return uVar12;
    }
    return 0xffffffff;
  }
  if (plVar5 == (longlong *)0x0) {
    return 1;
  }
  uVar12 = puVar18[1];
  if (uVar12 != plVar5[1]) {
    uVar10 = 0xffffffff;
    if ((ulonglong)plVar5[1] < uVar12) {
      uVar10 = 1;
    }
    return (ulonglong)uVar10;
  }
  iVar20 = 0;
  if (uVar12 != 0) {
    puVar18 = (undefined8 *)*puVar18;
    puVar11 = (ulonglong *)(*plVar5 + 0x20);
    lVar13 = *plVar5 - (longlong)puVar18;
    do {
      puVar14 = &UNK_10198c24b;
      puVar15 = puVar14;
      if (puVar11[-3] != 0) {
        puVar15 = *(undefined **)((longlong)puVar18 + lVar13);
      }
      if (puVar18[1] != 0) {
        puVar14 = (undefined *)*puVar18;
      }
      uVar10 = func_0x0001015f0e32(puVar14,puVar15);
      if (uVar10 != 0) goto code_r0x0001000d5ffe;
      uVar3 = puVar18[4];
      uVar4 = *puVar11;
      uVar19 = uVar4;
      if (uVar3 < uVar4) {
        uVar19 = uVar3;
      }
      if (uVar19 != 0) {
        uVar10 = func_0x0001015f0dde(puVar18[3],puVar11[-1]);
        if (uVar10 != 0) goto code_r0x0001000d5ffe;
        if (uVar3 != uVar4) {
          uVar10 = 0xffffffff;
          if (uVar4 < uVar3) {
            uVar10 = 1;
          }
          if (uVar10 != 0) goto code_r0x0001000d5ffe;
        }
      }
      iVar20 = iVar20 + 1;
      puVar11 = puVar11 + 6;
      puVar18 = puVar18 + 6;
    } while ((ulonglong)(longlong)iVar20 < uVar12);
  }
  uVar10 = 0;
code_r0x0001000d5ffe:
  return (ulonglong)uVar10;
}

