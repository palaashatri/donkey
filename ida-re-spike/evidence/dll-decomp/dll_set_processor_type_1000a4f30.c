// requested: set_processor_type
// resolved: set_processor_type @ 1000a4f30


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
  longlong lVar9;
  undefined8 *puVar10;
  ulonglong uVar11;
  ulonglong uVar12;
  undefined8 uVar13;
  longlong lVar14;
  undefined8 uVar15;
  uint uVar16;
  undefined *puVar17;
  char *pcVar18;
  ulonglong uVar19;
  int iVar20;
  undefined8 *puVar21;
  bool bVar22;
  undefined1 auStack_e8 [32];
  char cStack_c8;
  ulonglong uStack_c0;
  int iStack_b8;
  undefined *puStack_b0;
  longlong lStack_a8;
  undefined8 uStack_a0;
  undefined8 *puStack_98;
  undefined *puStack_90;
  longlong lStack_88;
  undefined8 uStack_80;
  longlong lStack_78;
  longlong lStack_70;
  undefined8 uStack_68;
  char acStack_58 [16];
  ulonglong uStack_48;
  
                    /* 0xa4f30  1669  set_processor_type */
  plVar2 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  uStack_48 = _DAT_101fb7140 ^ (ulonglong)auStack_e8;
  iVar20 = 0;
  bVar22 = false;
  uStack_c0 = uStack_c0 & 0xffffffff00000000;
  lVar9 = *plVar2;
  lVar14 = *(longlong *)(lVar9 + 0x5d8);
  iStack_b8 = param_2;
  if ((((param_2 == 1) && (*(char *)(lVar9 + 0x9c) != '\0')) &&
      (cVar4 = FUN_1001da1c0(lVar9,0x2d,0x10), cVar4 == '\0')) || (param_1 == (char *)0x0))
  goto code_r0x0001000a3f7a;
  lVar9 = func_0x0001015f0dd2(param_1,0x3a);
  lStack_78 = lVar9;
  if (lVar9 != 0) {
    uVar16 = (int)lVar9 - (int)param_1;
    if (0xf < uVar16) {
      uVar16 = 0xf;
    }
    qstrncpy(acStack_58,param_1,(longlong)(int)(uVar16 + 1));
    param_1 = acStack_58;
    lStack_78 = lVar9 + 1;
  }
  if ((param_2 == 1) && (*(char *)(*plVar2 + 0x9c) != '\0')) {
    puVar10 = (undefined8 *)FUN_1000a1e40(plVar2,&puStack_b0);
    uStack_c0 = CONCAT44(uStack_c0._4_4_,1);
    puVar17 = &UNK_10198c24b;
    if (puVar10[1] != 0) {
      puVar17 = (undefined *)*puVar10;
    }
    iVar8 = _stricmp(param_1,puVar17);
    bVar22 = true;
    if (iVar8 == 0) goto code_r0x0001000a3f26;
    cVar4 = '\x01';
  }
  else {
code_r0x0001000a3f26:
    cVar4 = '\0';
  }
  if ((bVar22) && (puStack_b0 != (undefined *)0x0)) {
    lStack_a8 = 0;
    func_0x0001003afc60();
    puStack_b0 = (undefined *)0x0;
    uStack_a0 = 0;
  }
  if (cVar4 != '\0') goto code_r0x0001000a3f7a;
  cStack_c8 = cVar4;
  if (*(longlong *)(lVar14 + 0x28) == 0) {
    cVar4 = FUN_1000a2f40(*plVar2,param_1,param_2);
    if (cVar4 == '\0') {
      if (param_2 != 1) goto code_r0x0001000a3f7a;
      goto code_r0x0001000a4546;
    }
    cStack_c8 = '\x01';
  }
  uStack_c0 = 0xffffffff;
  uVar19 = 0xffffffff;
  bVar22 = false;
  puVar10 = *(undefined8 **)(plVar2[2] + 0x18);
  pcVar18 = (char *)*puVar10;
  puStack_98 = puVar10;
  if (pcVar18 == (char *)0x0) {
code_r0x0001000a400c:
    if ((int)uVar19 == -1) goto code_r0x0001000a4016;
code_r0x0001000a40de:
    cVar4 = cStack_c8;
    if (cStack_c8 == '\0') {
code_r0x0001000a40f9:
      uStack_c0 = uStack_c0 & 0xffffffff00000000;
    }
    else {
      uStack_c0 = CONCAT44(uStack_c0._4_4_,1);
      if (*(int *)(*plVar2 + 0x98) == 2) goto code_r0x0001000a40f9;
    }
    cVar5 = func_0x0001003b6bc0();
    if (cVar5 != '\0') {
      cVar4 = '\0';
      cStack_c8 = '\0';
code_r0x0001000a410f:
      lVar9 = FUN_10004bce0(2,uVar19 & 0xffffffff,uStack_c0 & 0xffffffff);
      if (-1 < lVar9) {
        if ((((cVar4 != '\0') && (*(int *)(*plVar2 + 0x98) == 2)) && (*(int *)(plVar2[2] + 4) != 0))
           && ((*(uint *)(plVar2[2] + 8) & 0x10002000) != 0x10002000)) {
          FUN_1001deb30(*plVar2,3,4,0);
          FUN_1001deb30(*plVar2,3,2,((byte)*(undefined4 *)(plVar2[2] + 8) & 6) == 6);
          FUN_10026e910(plVar2,0);
        }
        func_0x00010010aa70(*plVar2,0);
        puVar10 = (undefined8 *)FUN_1000a1e40(plVar2,&lStack_70);
        puVar17 = &UNK_10198c24b;
        if (puVar10[1] != 0) {
          puVar17 = (undefined *)*puVar10;
        }
        iVar8 = _stricmp(param_1,puVar17);
        if (lStack_70 != 0) {
          uStack_68 = 0;
          func_0x0001003afc60();
        }
        if (iVar8 != 0) {
          FUN_10004bc80(&UNK_101995090,param_1);
        }
        if ((!bVar22) && (param_1 != (char *)0x0)) {
          uVar12 = func_0x0001015f0e20(param_1);
          uVar19 = 0x10;
          if (uVar12 < 0x10) {
            uVar19 = uVar12;
          }
          FUN_1001deac0(*plVar2,1,param_1,uVar19);
        }
        iVar8 = iStack_b8;
        if (iStack_b8 == 3) {
          *(undefined1 *)(*plVar2 + 0x9c) = 1;
          uVar15 = FUN_1001da070(*plVar2,0x14);
          uVar13 = FUN_1001da070(*plVar2,0x13);
          FUN_1000edaf0(plVar2,uVar13,uVar15,0x28);
          uVar15 = FUN_1001da070(*plVar2,0x14);
          uVar13 = FUN_1001da070(*plVar2,0x13);
          FUN_1000edaf0(plVar2,uVar13,uVar15,200);
          cVar4 = cStack_c8;
        }
        if (cRam0000000101fdda80 == '\0') {
          plVar1 = *(longlong **)(plVar2[2] + 0x28);
          lVar9 = *plVar1;
          while (lVar9 != 0) {
            iVar20 = iVar20 + 1;
            plVar1 = plVar1 + 1;
            lVar9 = *plVar1;
          }
          bVar6 = FUN_1001da070(*plVar2,8);
          if (iVar20 <= (int)(uint)bVar6) {
            FUN_1001dea50(*plVar2,8,0);
          }
          uVar7 = FUN_1001da070(*plVar2,8);
          FUN_1000a45c0(plVar2,uVar7);
        }
        func_0x00010008b1f0(*plVar2);
        if (cVar4 != '\0') {
          if ((iVar8 == 1) && (*(int *)(*plVar2 + 0x98) != 2)) goto code_r0x0001000a45a6;
          FUN_1002b0960(*plVar2);
        }
        lVar9 = lStack_78;
        if ((lStack_78 != 0) && (lVar14 = FUN_10004bce0(9,lStack_78,1), lVar14 < 0)) {
          FUN_10004a6a0(&UNK_1019950e0,param_1,lVar9);
          pcVar3 = (code *)swi(3);
          (*pcVar3)();
          return;
        }
        if ((cVar4 != '\0') && (cRam0000000101fdda80 == '\0')) {
          init_plugins(0x40);
        }
        goto code_r0x0001000a3f7a;
      }
      goto code_r0x0001000a4129;
    }
    if (cVar4 == '\0') goto code_r0x0001000a410f;
    lVar9 = *plVar2;
    if (*(int *)(lVar9 + 0x98) != 0) {
      if (param_1 != (char *)0x0) {
        uVar11 = func_0x0001015f0e20(param_1);
        uVar12 = 0x10;
        if (uVar11 < 0x10) {
          uVar12 = uVar11;
        }
        FUN_1001deac0(lVar9,1,param_1,uVar12);
      }
      FUN_1002a1470(*(longlong *)(*plVar2 + 0x668) + 0x28,1);
      if (*(int *)(*plVar2 + 0x98) == 2) {
        FUN_1001de4a0();
      }
      else {
        cVar5 = func_0x0001001da2f0(*plVar2,0);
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
      goto code_r0x0001000a410f;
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
        uVar19 = (longlong)puVar10 - (longlong)puStack_98 >> 3;
        param_1 = pcVar18;
        goto code_r0x0001000a400c;
      }
      puVar10 = puVar10 + 1;
      pcVar18 = (char *)*puVar10;
    } while (pcVar18 != (char *)0x0);
    uVar19 = uStack_c0 & 0xffffffff;
code_r0x0001000a4016:
    if (*(int *)(*plVar2 + 0x98) == 2) {
      puVar10 = *(undefined8 **)(*(longlong *)(*plVar2 + 0x668) + 0x538);
      FUN_1002b2640();
      *(undefined1 *)((longlong)plVar2 + 0x731) = 1;
      puStack_98 = puVar10;
      func_0x000100364290(&puStack_98);
      iVar8 = iStack_b8;
      cVar4 = FUN_1000a2f40(*plVar2,param_1,iStack_b8);
      if (cVar4 == '\0') {
        if (iVar8 == 1) {
code_r0x0001000a4546:
          FUN_1000a3330(0);
          pcVar3 = (code *)swi(3);
          (*pcVar3)();
          return;
        }
        goto code_r0x0001000a3f7a;
      }
      cStack_c8 = '\x01';
      bVar22 = false;
      puVar10 = *(undefined8 **)(plVar2[2] + 0x18);
      pcVar18 = (char *)*puVar10;
      puVar21 = puVar10;
      while (pcVar18 != (char *)0x0) {
        bVar22 = *pcVar18 == '-';
        if (bVar22) {
          pcVar18 = pcVar18 + 1;
        }
        iVar8 = _stricmp(param_1,pcVar18);
        if (iVar8 == 0) {
          uStack_c0 = (longlong)puVar21 - (longlong)puVar10 >> 3;
          param_1 = pcVar18;
          break;
        }
        puVar21 = puVar21 + 1;
        pcVar18 = (char *)*puVar21;
      }
      uVar19 = uStack_c0 & 0xffffffff;
    }
    if ((int)uVar19 != -1) goto code_r0x0001000a40de;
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
code_r0x0001000a4129:
    iVar20 = iStack_b8;
    puStack_90 = (undefined *)0x0;
    lStack_88 = 0;
    uStack_80 = 0;
    if ((iStack_b8 == 3) || (*(char *)(*plVar2 + 0x9c) == '\0')) {
      if (*(int *)(*plVar2 + 0x98) != 2) {
        puStack_90 = (undefined *)qvector_reserve(&puStack_90,0,0x36,1);
        lStack_88 = 0x36;
        func_0x0001015f0dc6(puStack_90,&UNK_101995028,0x35);
        puStack_90[0x35] = 0;
      }
    }
    else {
      puVar10 = (undefined8 *)FUN_1000a1e40(plVar2,&lStack_70);
      puVar17 = &UNK_10198c24b;
      if (puVar10[1] != 0) {
        puVar17 = (undefined *)*puVar10;
      }
      FUN_10002cc20(&puStack_90,&UNK_101995000,puVar17);
      if (lStack_70 != 0) {
        uStack_68 = 0;
        func_0x0001003afc60();
      }
    }
    puStack_b0 = (undefined *)0x0;
    lStack_a8 = 0;
    uStack_a0 = 0;
    puVar17 = &UNK_10198c24b;
    if (lStack_88 != 0) {
      puVar17 = puStack_90;
    }
    FUN_10002cc20(&puStack_b0,&UNK_101995060,param_1,puVar17);
    if (iVar20 != 1) {
      puVar17 = &UNK_10198c24b;
      if (lStack_a8 != 0) {
        puVar17 = puStack_b0;
      }
      FUN_10004c210(&UNK_10198f5c4,puVar17);
      if (puStack_b0 != (undefined *)0x0) {
        lStack_a8 = 0;
        func_0x0001003afc60();
        puStack_b0 = (undefined *)0x0;
        uStack_a0 = 0;
      }
      if (puStack_90 != (undefined *)0x0) {
        lStack_88 = 0;
        func_0x0001003afc60();
      }
code_r0x0001000a3f7a:
      FUN_1015efaf0(uStack_48 ^ (ulonglong)auStack_e8);
      return;
    }
  }
  uVar15 = func_0x00010002b570(&puStack_b0);
  FUN_1000a3330(&UNK_10198f5c4,uVar15);
code_r0x0001000a45a6:
  FUN_10004a6a0(&UNK_1019950b0);
  pcVar3 = (code *)swi(3);
  (*pcVar3)();
  return;
}

