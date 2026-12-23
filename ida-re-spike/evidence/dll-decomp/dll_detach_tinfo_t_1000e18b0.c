// requested: detach_tinfo_t
// resolved: detach_tinfo_t @ 1000e18b0


undefined8 detach_tinfo_t(ulonglong *param_1)

{
  ulonglong uVar1;
  ulonglong uVar2;
  longlong lVar3;
  code *pcVar4;
  longlong lVar5;
  char cVar6;
  longlong lVar7;
  ulonglong *puVar8;
  longlong *plVar9;
  undefined8 uVar10;
  ulonglong uStackX_8;
  longlong lStackX_10;
  longlong alStackX_18 [2];
  undefined8 in_stack_ffffffffffffff30;
  undefined4 uVar11;
  longlong lStack_b8;
  ulonglong uStack_b0;
  ulonglong uStack_a8;
  longlong alStack_a0 [9];
  undefined *puStack_58;
  undefined8 uStack_50;
  longlong lStack_48;
  undefined8 uStack_40;
  
                    /* 0xe18b0  332  detach_tinfo_t */
  uVar11 = (undefined4)((ulonglong)in_stack_ffffffffffffff30 >> 0x20);
  if (*param_1 < 0x100) {
    return 1;
  }
  lVar7 = FUN_1000d2390(*(undefined8 *)(lRam0000000101fddb40 + 0x700));
  if ((*(longlong *)(lVar7 + 0x20) == 0) && (*(uint *)(lVar7 + 0x40) < 2)) {
    return 1;
  }
  lStack_b8 = 0;
  uStack_b0 = 0;
  uStack_a8 = 0;
  alStack_a0[6] = 0;
  alStack_a0[7] = 0;
  alStack_a0[8] = 0;
  alStack_a0[3] = 0;
  alStack_a0[4] = 0;
  alStack_a0[5] = 0;
  alStack_a0[0] = 0;
  alStack_a0[1] = 0;
  alStack_a0[2] = 0;
  uVar2 = *param_1;
  if (0xff < uVar2) {
    plVar9 = *(longlong **)(lRam0000000101fddb40 + 0x668);
    uVar10 = *(undefined8 *)(*plVar9 + 0x700);
    uStackX_8 = uVar2;
    FUN_1000df720(uVar10,uVar2);
    puVar8 = (ulonglong *)FUN_1000d2390(uVar10,uVar2);
    if ((*(byte *)((longlong)puVar8 + 0x44) & 0x70) == 0x70) {
      if (*puVar8 < 0x100) goto code_r0x0001000e19d9;
      puVar8 = (ulonglong *)FUN_1000d2390(uVar10);
    }
    if (((puVar8 != (ulonglong *)0x0) &&
        (cVar6 = FUN_1000d7d90(puVar8,*plVar9,uVar2 & 0xff,1), cVar6 != '\0')) &&
       (uVar2 = puVar8[9], uVar2 != 0)) {
      lVar7 = func_0x0001015f0e20(uVar2);
      if (lVar7 == 0) {
        alStack_a0[1] = 0;
      }
      else {
        FUN_10002b4d0(alStack_a0,uVar2,lVar7);
      }
    }
  }
code_r0x0001000e19d9:
  plVar9 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  uVar10 = *(undefined8 *)(*plVar9 + 0x700);
  uVar2 = *param_1;
  FUN_1000df720(uVar10,uVar2);
  if (uVar2 < 0x100) {
    if ((char)uVar2 == '\0') {
      if (under_debugger == '\0') {
        interr(0x3d8);
        pcVar4 = (code *)swi(3);
        uVar10 = (*pcVar4)();
        return uVar10;
      }
      pcVar4 = (code *)swi(3);
      uVar10 = (*pcVar4)();
      return uVar10;
    }
    lVar7 = uStack_b0 - 1;
    if (uStack_b0 == 0) {
      lVar7 = 0;
    }
    uVar1 = lVar7 + 2;
    if (uStack_a8 < uVar1) {
      lStack_b8 = qvector_reserve(&lStack_b8,lStack_b8,uVar1,1);
    }
    *(char *)(lStack_b8 + lVar7) = (char)uVar2;
    *(undefined1 *)(lStack_b8 + 1 + lVar7) = 0;
    uStack_b0 = uVar1;
  }
  else {
    uVar10 = FUN_1000d2390(uVar10,uVar2);
    cVar6 = FUN_1000dbd30(uVar10,*plVar9,&lStack_b8,alStack_a0 + 6,alStack_a0 + 3,
                          CONCAT44(uVar11,0x110),uVar2 & 0xff,0);
    if (cVar6 == '\0') {
      if (alStack_a0[0] != 0) {
        alStack_a0[1] = 0;
        func_0x0001003afc60();
        alStack_a0[0] = 0;
        alStack_a0[2] = 0;
      }
      if (alStack_a0[3] != 0) {
        alStack_a0[4] = 0;
        func_0x0001003afc60();
        alStack_a0[3] = 0;
        alStack_a0[5] = 0;
      }
      if (alStack_a0[6] != 0) {
        alStack_a0[7] = 0;
        func_0x0001003afc60();
        alStack_a0[6] = 0;
        alStack_a0[8] = 0;
      }
      if (lStack_b8 != 0) {
        uStack_b0 = 0;
        func_0x0001003afc60();
      }
      return 0;
    }
  }
  lVar5 = alStack_a0[0];
  uStackX_8 = *param_1;
  plVar9 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  FUN_1000df720(*(undefined8 *)(*plVar9 + 0x700));
  uStack_50 = 4;
  puStack_58 = &UNK_101996a68;
  lStack_48 = *plVar9;
  uStack_40 = 0;
  FUN_1000e06b0(*(undefined8 *)(lRam0000000101fddb40 + 0x668),alStack_a0 + 9,0,&uStackX_8,0,0);
  lVar7 = lRam0000000101fddb40;
  alStackX_18[0] = lStack_b8;
  uStackX_8 = alStack_a0[6];
  lStackX_10 = alStack_a0[3];
  puVar8 = &uStackX_8;
  if (alStack_a0[6] == 0) {
    puVar8 = (ulonglong *)0x0;
  }
  plVar9 = &lStackX_10;
  if (alStack_a0[3] == 0) {
    plVar9 = (longlong *)0x0;
  }
  lVar3 = *(longlong *)(lRam0000000101fddb40 + 0x700);
  if (*(char *)(lVar3 + 0x45) != '\0') {
    if (under_debugger == '\0') {
      interr(0xbc4);
      pcVar4 = (code *)swi(3);
      uVar10 = (*pcVar4)();
      return uVar10;
    }
    pcVar4 = (code *)swi(3);
    uVar10 = (*pcVar4)();
    return uVar10;
  }
  *(undefined1 *)(lVar3 + 0x45) = 1;
  cVar6 = FUN_1000cf4a0(*(undefined8 *)(lVar7 + 0x668),param_1,uStack_40,alStackX_18,puVar8,plVar9,
                        lVar5);
  *(undefined1 *)(lVar3 + 0x45) = 0;
  if (cVar6 != '\0') {
    FUN_1000df720(*(undefined8 *)(lVar7 + 0x700),*param_1);
    if (alStack_a0[0] != 0) {
      alStack_a0[1] = 0;
      func_0x0001003afc60();
      alStack_a0[0] = 0;
      alStack_a0[2] = 0;
    }
    if (alStack_a0[3] != 0) {
      alStack_a0[4] = 0;
      func_0x0001003afc60();
      alStack_a0[3] = 0;
      alStack_a0[5] = 0;
    }
    if (alStack_a0[6] != 0) {
      alStack_a0[7] = 0;
      func_0x0001003afc60();
      alStack_a0[6] = 0;
      alStack_a0[8] = 0;
    }
    if (lStack_b8 != 0) {
      uStack_b0 = 0;
      func_0x0001003afc60();
    }
    return 1;
  }
  if (under_debugger == '\0') {
    interr(0xc30);
    pcVar4 = (code *)swi(3);
    uVar10 = (*pcVar4)();
    return uVar10;
  }
  pcVar4 = (code *)swi(3);
  uVar10 = (*pcVar4)();
  return uVar10;
}

