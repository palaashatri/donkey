// requested: set_processor_type
// resolved: set_processor_type @ 1000a1c30


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void set_processor_type(char *param_1,int param_2)

{
  longlong *plVar1;
  longlong *plVar2;
  code *pcVar3;
  char cVar4;
  char cVar5;
  byte bVar6;
  undefined1 uVar7;
  int iVar8;
  undefined4 uVar9;
  longlong lVar10;
  undefined8 *puVar11;
  ulonglong uVar12;
  ulonglong uVar13;
  longlong lVar14;
  undefined8 uVar15;
  uint uVar16;
  undefined *puVar17;
  char *pcVar18;
  int iVar19;
  ulonglong uVar20;
  undefined8 *puVar21;
  bool bVar22;
  undefined1 auStack_e8 [32];
  char cStack_c8;
  undefined8 uStack_c0;
  int iStack_b8;
  undefined *puStack_b0;
  longlong lStack_a8;
  undefined8 uStack_a0;
  ulonglong uStack_98;
  undefined *puStack_90;
  longlong lStack_88;
  undefined8 uStack_80;
  longlong lStack_78;
  longlong lStack_70;
  undefined8 uStack_68;
  char acStack_58 [16];
  ulonglong uStack_48;
  
                    /* 0xa1c30  1668  set_processor_type */
  plVar2 = *(longlong **)(lRam0000000101fc2c48 + 0x5a8);
  uStack_48 = _DAT_101f9c240 ^ (ulonglong)auStack_e8;
  iVar19 = 0;
  bVar22 = false;
  uStack_c0 = (undefined8 *)((ulonglong)uStack_c0 & 0xffffffff00000000);
  lVar10 = *plVar2;
  lVar14 = *(longlong *)(lVar10 + 0x518);
  iStack_b8 = param_2;
  if ((((param_2 == 1) && (*(char *)(lVar10 + 0x9c) != '\0')) &&
      (cVar4 = FUN_1001d1320(lVar10,0x2d,0x10), cVar4 == '\0')) || (param_1 == (char *)0x0))
  goto code_r0x0001000a0d58;
  lVar10 = func_0x0001015e16a2(param_1,0x3a);
  lStack_78 = lVar10;
  if (lVar10 != 0) {
    uVar16 = (int)lVar10 - (int)param_1;
    if (0xf < uVar16) {
      uVar16 = 0xf;
    }
    qstrncpy(acStack_58,param_1,(longlong)(int)(uVar16 + 1));
    param_1 = acStack_58;
    lStack_78 = lVar10 + 1;
  }
  if ((param_2 == 1) && (*(char *)(*plVar2 + 0x9c) != '\0')) {
    puVar11 = (undefined8 *)FUN_10009ebc0(plVar2,&puStack_b0);
    uStack_c0 = (undefined8 *)CONCAT44(uStack_c0._4_4_,1);
    puVar17 = &UNK_101974243;
    if (puVar11[1] != 0) {
      puVar17 = (undefined *)*puVar11;
    }
    iVar8 = _stricmp(param_1,puVar17);
    bVar22 = true;
    if (iVar8 == 0) goto code_r0x0001000a0d04;
    cVar4 = '\x01';
  }
  else {
code_r0x0001000a0d04:
    cVar4 = '\0';
  }
  if ((bVar22) && (puStack_b0 != (undefined *)0x0)) {
    lStack_a8 = 0;
    func_0x0001003a0e10();
    puStack_b0 = (undefined *)0x0;
    uStack_a0 = 0;
  }
  if (cVar4 != '\0') goto code_r0x0001000a0d58;
  cStack_c8 = cVar4;
  if (*(longlong *)(lVar14 + 0x28) == 0) {
    cVar4 = FUN_10009fcc0(*plVar2,param_1,param_2);
    if (cVar4 == '\0') {
      if (param_2 != 1) goto code_r0x0001000a0d58;
      goto code_r0x0001000a12d6;
    }
    cStack_c8 = '\x01';
  }
  uStack_98 = 0xffffffff;
  uVar20 = 0xffffffff;
  bVar22 = false;
  puVar11 = *(undefined8 **)(plVar2[2] + 0x18);
  pcVar18 = (char *)*puVar11;
  uStack_c0 = puVar11;
  if (pcVar18 == (char *)0x0) {
code_r0x0001000a0dec:
    if ((int)uVar20 == -1) goto code_r0x0001000a0df6;
code_r0x0001000a0ec1:
    cVar4 = cStack_c8;
    if ((cStack_c8 == '\0') || (*(int *)(*plVar2 + 0x98) == 2)) {
      uVar9 = 0;
      uStack_c0 = (undefined8 *)((ulonglong)uStack_c0._4_4_ << 0x20);
      if (cStack_c8 != '\0') goto code_r0x0001000a0eea;
code_r0x0001000a0f54:
      lVar10 = FUN_10004b450(2,uVar20 & 0xffffffff,uVar9);
      if (-1 < lVar10) {
        if (((cVar4 != '\0') && (*(int *)(*plVar2 + 0x98) == 2)) && (*(int *)(plVar2[2] + 4) != 0))
        {
          FUN_1001d5c40(*plVar2,3,2,((byte)*(undefined4 *)(plVar2[2] + 8) & 6) == 6);
          FUN_100262de0(plVar2,0);
        }
        func_0x000100104940(*plVar2,0);
        puVar11 = (undefined8 *)FUN_10009ebc0(plVar2,&lStack_70);
        puVar17 = &UNK_101974243;
        if (puVar11[1] != 0) {
          puVar17 = (undefined *)*puVar11;
        }
        iVar8 = _stricmp(param_1,puVar17);
        if (lStack_70 != 0) {
          uStack_68 = 0;
          func_0x0001003a0e10();
        }
        if (iVar8 != 0) {
          FUN_10004b3f0(&UNK_10197c9d0,param_1);
        }
        if ((!bVar22) && (param_1 != (char *)0x0)) {
          uVar13 = func_0x0001015e16f0(param_1);
          uVar20 = 0x10;
          if (uVar13 < 0x10) {
            uVar20 = uVar13;
          }
          FUN_1001d5bd0(*plVar2,1,param_1,uVar20);
        }
        if (iStack_b8 == 3) {
          *(undefined1 *)(*plVar2 + 0x9c) = 1;
          uVar9 = FUN_1001d11d0(*plVar2,0x14);
          uVar15 = FUN_1001d11d0(*plVar2,0x13);
          FUN_1000e9090(plVar2,uVar15,uVar9,0x28);
          uVar9 = FUN_1001d11d0(*plVar2,0x14);
          uVar15 = FUN_1001d11d0(*plVar2,0x13);
          FUN_1000e9090(plVar2,uVar15,uVar9,200);
        }
        iVar8 = iStack_b8;
        if (cRam0000000101fc2b90 == '\0') {
          plVar1 = *(longlong **)(plVar2[2] + 0x28);
          lVar10 = *plVar1;
          while (lVar10 != 0) {
            iVar19 = iVar19 + 1;
            plVar1 = plVar1 + 1;
            lVar10 = *plVar1;
          }
          bVar6 = FUN_1001d11d0(*plVar2,8);
          if (iVar19 <= (int)(uint)bVar6) {
            FUN_1001d5b60(*plVar2,8,0);
          }
          uVar7 = FUN_1001d11d0(*plVar2,8);
          FUN_1000a1350(plVar2,uVar7);
        }
        func_0x0001000885d0(*plVar2);
        if (cVar4 != '\0') {
          if ((iVar8 == 1) && (*(int *)(*plVar2 + 0x98) != 2)) goto code_r0x0001000a1336;
          FUN_1002a3dd0(*plVar2);
        }
        lVar10 = lStack_78;
        if ((lStack_78 != 0) && (lVar14 = FUN_10004b450(9,lStack_78,1), lVar14 < 0)) {
          FUN_100049e40(&UNK_10197ca20,param_1,lVar10);
          pcVar3 = (code *)swi(3);
          (*pcVar3)();
          return;
        }
        if ((cVar4 != '\0') && (cRam0000000101fc2b90 == '\0')) {
          init_plugins(0x40);
        }
        goto code_r0x0001000a0d58;
      }
      goto code_r0x0001000a0f6d;
    }
    uStack_c0 = (undefined8 *)CONCAT44(uStack_c0._4_4_,1);
code_r0x0001000a0eea:
    lVar10 = *plVar2;
    if (*(int *)(lVar10 + 0x98) != 0) {
      if (param_1 != (char *)0x0) {
        uVar12 = func_0x0001015e16f0(param_1);
        uVar13 = 0x10;
        if (uVar12 < 0x10) {
          uVar13 = uVar12;
        }
        FUN_1001d5bd0(lVar10,1,param_1,uVar13);
      }
      FUN_100295670(*(longlong *)(*plVar2 + 0x5a8) + 0x28,1);
      if (*(int *)(*plVar2 + 0x98) == 2) {
        FUN_1001d55a0();
      }
      else {
        cVar5 = func_0x0001001d1450(*plVar2,0);
        if (cVar5 == '\0') {
          if (under_debugger == '\0') {
            interr(0x572);
            pcVar3 = (code *)swi(3);
            (*pcVar3)();
            return;
          }
          pcVar3 = (code *)swi(3);
          (*pcVar3)();
          return;
        }
      }
      uVar9 = (undefined4)uStack_c0;
      goto code_r0x0001000a0f54;
    }
    if (under_debugger != '\0') {
      pcVar3 = (code *)swi(3);
      (*pcVar3)();
      return;
    }
    interr(0x570);
  }
  else {
    do {
      bVar22 = *pcVar18 == '-';
      if (bVar22) {
        pcVar18 = pcVar18 + 1;
      }
      iVar8 = _stricmp(param_1,pcVar18);
      if (iVar8 == 0) {
        uVar20 = (longlong)puVar11 - (longlong)uStack_c0 >> 3;
        param_1 = pcVar18;
        goto code_r0x0001000a0dec;
      }
      puVar11 = puVar11 + 1;
      pcVar18 = (char *)*puVar11;
    } while (pcVar18 != (char *)0x0);
    uVar20 = uStack_98 & 0xffffffff;
code_r0x0001000a0df6:
    if (*(int *)(*plVar2 + 0x98) == 2) {
      uVar9 = *(undefined4 *)(*(longlong *)(*plVar2 + 0x5a8) + 0x4f0);
      FUN_1002a5260();
      *(undefined1 *)((longlong)plVar2 + 0x6d9) = 1;
      uStack_c0 = (undefined8 *)CONCAT44(uStack_c0._4_4_,uVar9);
      func_0x000100356760(&uStack_c0);
      iVar8 = iStack_b8;
      cVar4 = FUN_10009fcc0(*plVar2,param_1,iStack_b8);
      if (cVar4 == '\0') {
        if (iVar8 == 1) {
code_r0x0001000a12d6:
          FUN_1000a0110(0);
          pcVar3 = (code *)swi(3);
          (*pcVar3)();
          return;
        }
        goto code_r0x0001000a0d58;
      }
      cStack_c8 = '\x01';
      bVar22 = false;
      puVar11 = *(undefined8 **)(plVar2[2] + 0x18);
      pcVar18 = (char *)*puVar11;
      puVar21 = puVar11;
      while (pcVar18 != (char *)0x0) {
        bVar22 = *pcVar18 == '-';
        if (bVar22) {
          pcVar18 = pcVar18 + 1;
        }
        iVar8 = _stricmp(param_1,pcVar18);
        if (iVar8 == 0) {
          uStack_98 = (longlong)puVar21 - (longlong)puVar11 >> 3;
          param_1 = pcVar18;
          break;
        }
        puVar21 = puVar21 + 1;
        pcVar18 = (char *)*puVar21;
      }
      uVar20 = uStack_98 & 0xffffffff;
    }
    if ((int)uVar20 != -1) goto code_r0x0001000a0ec1;
    if (cStack_c8 != '\0') {
      if (under_debugger == '\0') {
        interr(0x573);
        pcVar3 = (code *)swi(3);
        (*pcVar3)();
        return;
      }
      pcVar3 = (code *)swi(3);
      (*pcVar3)();
      return;
    }
code_r0x0001000a0f6d:
    iVar19 = iStack_b8;
    puStack_90 = (undefined *)0x0;
    lStack_88 = 0;
    uStack_80 = 0;
    if ((iStack_b8 == 3) || (*(char *)(*plVar2 + 0x9c) == '\0')) {
      if (*(int *)(*plVar2 + 0x98) != 2) {
        puStack_90 = (undefined *)qvector_reserve(&puStack_90,0,0x36,1);
        lStack_88 = 0x36;
        func_0x0001015e1696(puStack_90,&UNK_10197c968,0x35);
        puStack_90[0x35] = 0;
      }
    }
    else {
      puVar11 = (undefined8 *)FUN_10009ebc0(plVar2,&lStack_70);
      puVar17 = &UNK_101974243;
      if (puVar11[1] != 0) {
        puVar17 = (undefined *)*puVar11;
      }
      FUN_10002cae0(&puStack_90,&UNK_10197c940,puVar17);
      if (lStack_70 != 0) {
        uStack_68 = 0;
        func_0x0001003a0e10();
      }
    }
    puStack_b0 = (undefined *)0x0;
    lStack_a8 = 0;
    uStack_a0 = 0;
    puVar17 = &UNK_101974243;
    if (lStack_88 != 0) {
      puVar17 = puStack_90;
    }
    FUN_10002cae0(&puStack_b0,&UNK_10197c9a0,param_1,puVar17);
    if (iVar19 != 1) {
      puVar17 = &UNK_101974243;
      if (lStack_a8 != 0) {
        puVar17 = puStack_b0;
      }
      FUN_10004b970(&UNK_1019775bc,puVar17);
      if (puStack_b0 != (undefined *)0x0) {
        lStack_a8 = 0;
        func_0x0001003a0e10();
        puStack_b0 = (undefined *)0x0;
        uStack_a0 = 0;
      }
      if (puStack_90 != (undefined *)0x0) {
        lStack_88 = 0;
        func_0x0001003a0e10();
      }
code_r0x0001000a0d58:
      FUN_1015e03c0(uStack_48 ^ (ulonglong)auStack_e8);
      return;
    }
  }
  uVar15 = func_0x00010002b420(&puStack_b0);
  FUN_1000a0110(&UNK_1019775bc,uVar15);
code_r0x0001000a1336:
  FUN_100049e40(&UNK_10197c9f0);
  pcVar3 = (code *)swi(3);
  (*pcVar3)();
  return;
}

