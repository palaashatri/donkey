// requested: term_plugins
// resolved: term_plugins @ 10011b260


void term_plugins(undefined4 param_1)

{
  longlong lVar1;
  undefined8 *puVar2;
  longlong lVar3;
  undefined8 *puVar4;
  undefined8 *puVar5;
  char cVar6;
  int iVar7;
  longlong lVar8;
  undefined *puVar9;
  undefined *puVar10;
  undefined *puVar11;
  longlong *plVar12;
  longlong *plVar13;
  longlong *plVar14;
  longlong *plVar15;
  bool bVar16;
  undefined8 *puStackX_10;
  longlong *plStack_78;
  longlong *plStack_70;
  undefined *puStack_68;
  longlong lStack_60;
  undefined8 uStack_58;
  
                    /* 0x11b260  1770  term_plugins */
  cVar6 = func_0x00010009ef90();
  if ((cVar6 != '\0') && (*(longlong *)(lRam0000000101fddb40 + 0x6b0) != 0)) {
    FUN_100119f30(*(longlong *)(lRam0000000101fddb40 + 0x6b0),param_1,1);
  }
  if ((char)param_1 < '\0') {
    if (lRam0000000101fddc40 != 0) {
      qmutex_lock();
    }
    puStackX_10 = (undefined8 *)0x0;
    puVar2 = puRam0000000101fddc48;
    plVar13 = plRam0000000101fddca0;
    while( true ) {
      puVar5 = puVar2;
      puVar4 = puStackX_10;
      plRam0000000101fddca0 = plVar13;
      if (puVar5 == (undefined8 *)0x0) break;
      puVar9 = (undefined *)0x0;
      puVar2 = (undefined8 *)*puVar5;
      puStackX_10 = puVar5;
      if (puVar5[0x18] == 0) {
        if (puVar4 == (undefined8 *)0x0) {
          puRam0000000101fddc48 = puVar2;
        }
        else {
          *puVar4 = puVar2;
        }
        if ((debug & 0x20) != 0) {
          FUN_10004bc80(&UNK_101998cd8,puVar5[2]);
        }
        FUN_10011a260(puVar5);
        lVar3 = puVar5[1];
        puStack_68 = (undefined *)0x0;
        lStack_60 = 0;
        uStack_58 = 0;
        if (lVar3 != 0) {
          lVar8 = func_0x0001015f0e20(lVar3);
          lVar1 = lVar8 + 1;
          if (lVar1 != 0) {
            puVar9 = (undefined *)qvector_reserve(&puStack_68,0,lVar1,1);
            puStack_68 = puVar9;
          }
          lStack_60 = lVar1;
          func_0x0001015f0dc6(puVar9,lVar3,lVar8);
          puStack_68[lVar8] = 0;
        }
        lVar3 = lStack_60;
        puVar9 = puStack_68;
        plVar13 = (longlong *)plRam0000000101fddca0[1];
        plVar14 = plRam0000000101fddca0;
        plVar15 = plRam0000000101fddca0;
        if (*(char *)((longlong)plVar13 + 0x19) == '\0') {
          bVar16 = lStack_60 != 0;
          plVar12 = plVar13;
          do {
            puVar11 = &UNK_10198c24b;
            if (lVar3 != 0) {
              puVar11 = puVar9;
            }
            lVar1 = plVar12[5];
            puVar10 = &UNK_10198c24b;
            if (lVar1 != 0) {
              puVar10 = (undefined *)plVar12[4];
            }
            iVar7 = func_0x0001015f0e32(puVar10,puVar11);
            if (iVar7 < 0) {
              plVar12 = plVar12 + 2;
            }
            else {
              if (*(char *)((longlong)plVar14 + 0x19) != '\0') {
                puVar11 = &UNK_10198c24b;
                if (lVar1 != 0) {
                  puVar11 = (undefined *)plVar12[4];
                }
                puVar10 = &UNK_10198c24b;
                if (bVar16) {
                  puVar10 = puVar9;
                }
                iVar7 = func_0x0001015f0e32(puVar10,puVar11);
                if (iVar7 < 0) {
                  plVar14 = plVar12;
                }
              }
              plVar15 = plVar12;
            }
            plVar12 = (longlong *)*plVar12;
          } while (*(char *)((longlong)plVar12 + 0x19) == '\0');
        }
        if (*(char *)((longlong)plVar14 + 0x19) == '\0') {
          plVar13 = (longlong *)*plVar14;
        }
        cVar6 = *(char *)((longlong)plVar13 + 0x19);
        while (cVar6 == '\0') {
          puVar11 = &UNK_10198c24b;
          if (plVar13[5] != 0) {
            puVar11 = (undefined *)plVar13[4];
          }
          puVar10 = &UNK_10198c24b;
          if (lVar3 != 0) {
            puVar10 = puVar9;
          }
          iVar7 = func_0x0001015f0e32(puVar10,puVar11);
          if (iVar7 < 0) {
            plVar12 = (longlong *)*plVar13;
            plVar14 = plVar13;
          }
          else {
            plVar12 = (longlong *)plVar13[2];
          }
          plVar13 = plVar12;
          cVar6 = *(char *)((longlong)plVar12 + 0x19);
        }
        plStack_78 = plVar15;
        plStack_70 = plVar14;
        FUN_10007f620(0x101fddca0,&plStack_78);
        if (puStack_68 != (undefined *)0x0) {
          lStack_60 = 0;
          func_0x0001003afc60();
        }
        func_0x0001003afc60(puVar5[1]);
        puVar5[1] = 0;
        func_0x0001003afc60(puVar5[2]);
        puVar5[2] = 0;
        func_0x0001003afc60(puVar5[0x13]);
        puVar5[0x13] = 0;
        puVar5[6] = 0;
        *puVar5 = 0;
        if (puVar5[0x17] != 0) {
          puVar5[0x18] = 0;
          func_0x0001003afc60();
          puVar5[0x17] = 0;
          puVar5[0x19] = 0;
        }
        if (puVar5[0x14] != 0) {
          puVar5[0x15] = 0;
          func_0x0001003afc60();
          puVar5[0x14] = 0;
          puVar5[0x16] = 0;
        }
        func_0x0001015ef9d4(puVar5);
        puStackX_10 = puVar4;
        plVar13 = plRam0000000101fddca0;
      }
    }
    if (puRam0000000101fddc48 == (undefined8 *)0x0) {
      FUN_10007edf0(0x101fddca0,0x101fddca0,plVar13[1]);
      plVar13[1] = (longlong)plVar13;
      *plVar13 = (longlong)plVar13;
      plVar13[2] = (longlong)plVar13;
      uRam0000000101fddca8 = 0;
    }
    if (lRam0000000101fddc40 != 0) {
      qmutex_free();
    }
    lRam0000000101fddc40 = 0;
  }
  return;
}

