// requested: term_kernel
// resolved: term_kernel @ 1000571b0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void term_kernel(void)

{
  longlong lVar1;
  char cVar2;
  int iVar3;
  longlong lVar4;
  longlong lVar5;
  undefined8 uVar6;
  longlong *plVar7;
  longlong lVar8;
  longlong lVar9;
  longlong *plVar10;
  undefined *puVar11;
  undefined1 auStack_528 [32];
  undefined8 uStack_508;
  longlong *plStack_4f8;
  longlong lStack_4f0;
  ulonglong uStack_4e8;
  longlong lStack_4e0;
  longlong lStack_4d8;
  longlong lStack_4d0;
  longlong lStack_4c8;
  longlong lStack_4c0;
  longlong lStack_4b8;
  undefined1 auStack_4a8 [4];
  undefined1 auStack_4a4 [580];
  undefined8 uStack_260;
  undefined1 auStack_248 [272];
  undefined1 auStack_138 [264];
  undefined *puStack_30;
  ulonglong uStack_28;
  
                    /* 0x571b0  1769  term_kernel */
  if (cRam0000000101fdda82 != '\0') {
    return;
  }
  puStack_30 = &UNK_1000571c2;
  cVar2 = netnode_inited();
  while (cVar2 != '\0') {
    puStack_30 = &UNK_1000571cb;
    term_database();
    puStack_30 = &UNK_1000571d0;
    cVar2 = netnode_inited();
  }
  puStack_30 = &UNK_1000571de;
  term_plugins(0x80);
  puStack_30 = &UNK_1000571e3;
  FUN_1000577e0();
  puStack_30 = &UNK_1000571e8;
  func_0x0001000a50c0();
  puStack_30 = &UNK_1000571ed;
  func_0x00010011dbb0();
  puStack_30 = &UNK_1000571f2;
  func_0x00010011fa90();
  puStack_30 = &UNK_1000571f7;
  func_0x000100126480();
  puStack_30 = &UNK_100057203;
  FUN_1004247d0(uRam0000000101fddb40);
  puStack_30 = &UNK_10005720c;
  FUN_1003aedb0(0,0);
  puStack_30 = &UNK_100057211;
  FUN_10009f1e0();
  lVar9 = lRam0000000101fdda90;
  uStack_28 = _DAT_101fb7140 ^ (ulonglong)auStack_528;
  if (1 < uRam0000000101fdda98) {
    uStack_508 = 0;
    qmakepath(auStack_248,0x104,lRam0000000101fdda90,&UNK_101990814);
    uStack_260 = 0xffffffffffffffff;
    plStack_4f8 = (longlong *)0x0;
    lStack_4f0 = 0;
    uStack_4e8 = 0;
    iVar3 = qfindfirst(auStack_248,auStack_4a8,0);
    while (iVar3 == 0) {
      lStack_4e0 = 0;
      lStack_4d8 = 0;
      lStack_4d0 = 0;
      lVar4 = func_0x0001015f0e20(auStack_4a4);
      lVar8 = lVar4 + 1;
      lVar5 = 0;
      if (lVar8 != 0) {
        lVar5 = qvector_reserve(&lStack_4e0,0,lVar8,1);
        lStack_4e0 = lVar5;
      }
      lStack_4d8 = lVar8;
      func_0x0001015f0dc6(lVar5,auStack_4a4,lVar4);
      lVar1 = lStack_4d0;
      lVar5 = lStack_4d8;
      lVar8 = lStack_4e0;
      *(undefined1 *)(lStack_4e0 + lVar4) = 0;
      if ((&lStack_4e0 < plStack_4f8) || (plStack_4f8 + uStack_4e8 * 3 <= &lStack_4e0)) {
        if (uStack_4e8 < lStack_4f0 + 1U) {
          plStack_4f8 = (longlong *)qvector_reserve(&plStack_4f8,plStack_4f8,lStack_4f0 + 1U,0x18);
        }
        plVar10 = plStack_4f8 + lStack_4f0 * 3;
        *plVar10 = lStack_4e0;
        lStack_4e0 = 0;
        plVar10[1] = lStack_4d8;
        plVar10[2] = lStack_4d0;
        lStack_4d0 = 0;
      }
      else {
        lStack_4c8 = lStack_4e0;
        lStack_4e0 = 0;
        lStack_4c0 = lStack_4d8;
        lStack_4d8 = 0;
        lStack_4b8 = lStack_4d0;
        lStack_4d0 = 0;
        if (uStack_4e8 < lStack_4f0 + 1U) {
          plStack_4f8 = (longlong *)qvector_reserve(&plStack_4f8,plStack_4f8,lStack_4f0 + 1U,0x18);
        }
        plStack_4f8[lStack_4f0 * 3] = lVar8;
        plStack_4f8[lStack_4f0 * 3 + 1] = lVar5;
        plStack_4f8[lStack_4f0 * 3 + 2] = lVar1;
      }
      lStack_4f0 = lStack_4f0 + 1;
      if (lStack_4e0 != 0) {
        lStack_4d8 = 0;
        func_0x0001003afc60();
      }
      iVar3 = func_0x0001003c17a0(auStack_4a8);
    }
    plVar10 = plStack_4f8 + lStack_4f0 * 3;
    for (plVar7 = plStack_4f8; plVar7 != plVar10; plVar7 = plVar7 + 3) {
      puVar11 = &UNK_10198c24b;
      if (plVar7[1] != 0) {
        puVar11 = (undefined *)*plVar7;
      }
      uStack_508 = 0;
      uVar6 = qmakepath(auStack_138,0x104,lVar9,puVar11);
      qunlink(uVar6);
    }
    qrmdir(lVar9);
    if (lRam0000000101fdda90 != 0) {
      uRam0000000101fdda98 = 0;
      func_0x0001003afc60();
      lRam0000000101fdda90 = 0;
      uRam0000000101fddaa0 = 0;
    }
    if (plStack_4f8 != (longlong *)0x0) {
      plVar10 = plStack_4f8;
      if (lStack_4f0 != 0) {
        lVar8 = 0;
        lVar9 = lStack_4f0;
        do {
          if (*(longlong *)(lVar8 + (longlong)plVar10) != 0) {
            *(undefined8 *)(lVar8 + 8 + (longlong)plVar10) = 0;
            func_0x0001003afc60();
            *(undefined8 *)(lVar8 + (longlong)plVar10) = 0;
            *(undefined8 *)(lVar8 + 0x10 + (longlong)plVar10) = 0;
            plVar10 = plStack_4f8;
          }
          lVar8 = lVar8 + 0x18;
          lVar9 = lVar9 + -1;
        } while (lVar9 != 0);
      }
      lStack_4f0 = 0;
      func_0x0001003afc60(plVar10);
      plStack_4f8 = (longlong *)0x0;
      uStack_4e8 = 0;
    }
    qfindclose(auStack_4a8);
  }
  FUN_1015efaf0(uStack_28 ^ (ulonglong)auStack_528);
  return;
}

