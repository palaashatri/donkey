// requested: init_plugins
// resolved: init_plugins @ 10011b160


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void init_plugins(int param_1)

{
  longlong *plVar1;
  longlong lVar2;
  code *pcVar3;
  longlong *plVar4;
  char cVar5;
  int iVar6;
  undefined *puVar7;
  undefined *puVar8;
  undefined8 *puVar9;
  undefined8 *puVar10;
  undefined8 *puVar11;
  longlong *plVar12;
  longlong lVar13;
  longlong lVar14;
  longlong lVar15;
  longlong lVar16;
  longlong lVar17;
  undefined8 *puStackX_18;
  longlong lStack_b8;
  longlong lStack_b0;
  ulonglong uStack_a8;
  undefined8 *puStack_a0;
  longlong lStack_98;
  undefined8 uStack_90;
  longlong lStack_88;
  longlong lStack_80;
  longlong lStack_78;
  undefined8 uStack_70;
  longlong lStack_68;
  longlong lStack_60;
  undefined *puStack_58;
  undefined8 **ppuStack_50;
  
                    /* 0x11b160  951  init_plugins */
  cVar5 = func_0x00010009ef90();
  if (cVar5 == '\0') {
    lVar15 = 0;
  }
  else {
    lVar15 = *(longlong *)(lRam0000000101fddb40 + 0x6b0);
  }
  if (lRam0000000101fddc40 == 0) {
    lRam0000000101fddc40 = qmutex_create();
    if (param_1 != 0x80) {
      if (under_debugger == '\0') {
        interr(0x9e0);
        pcVar3 = (code *)swi(3);
        (*pcVar3)();
        return;
      }
      pcVar3 = (code *)swi(3);
      (*pcVar3)();
      return;
    }
    if (lRam0000000101fddc40 != 0) {
      qmutex_lock(lRam0000000101fddc40);
    }
    puStack_a0 = (undefined8 *)0x0;
    lStack_98 = 0;
    uStack_90 = 0;
    get_ida_subdirs(&puStack_a0,&UNK_101990288,0);
    puVar11 = puStack_a0 + lStack_98 * 3;
    puVar9 = puStack_a0;
    puVar10 = puStack_a0;
    lVar16 = lStack_98;
    while( true ) {
      puStack_a0 = puVar10;
      lStack_98 = lVar16;
      if (puVar9 == puVar11) break;
      if ((debug & 0x20) != 0) {
        puVar8 = &UNK_10198c24b;
        if (puVar9[1] != 0) {
          puVar8 = (undefined *)*puVar9;
        }
        FUN_10004bc80(&UNK_101998c28,puVar8);
      }
      puStack_58 = &UNK_101998b98;
      ppuStack_50 = (undefined8 **)0x101fddc80;
      puVar8 = &UNK_10198c24b;
      if (puVar9[1] != 0) {
        puVar8 = (undefined *)*puVar9;
      }
      FUN_100114dc0(puVar8,&puStack_58,0,10);
      puStack_58 = &UNK_101993c58;
      puVar9 = puVar9 + 3;
      puVar10 = puStack_a0;
      lVar16 = lStack_98;
    }
    if (puVar10 != (undefined8 *)0x0) {
      if (lVar16 != 0) {
        lVar13 = 0;
        do {
          plVar12 = (longlong *)((longlong)puVar10 + lVar13);
          if (*plVar12 != 0) {
            plVar12[1] = 0;
            func_0x0001003afc60();
            *plVar12 = 0;
            plVar12[2] = 0;
            puVar10 = puStack_a0;
          }
          lVar13 = lVar13 + 0x18;
          lVar16 = lVar16 + -1;
        } while (lVar16 != 0);
      }
      lStack_98 = 0;
      func_0x0001003afc60(puVar10);
      puStack_a0 = (undefined8 *)0x0;
      uStack_90 = 0;
    }
    if (lRam0000000101fddc40 != 0) {
      qmutex_unlock();
    }
    if (lVar15 == 0) {
      if (lRam0000000101fddc40 != 0) {
        qmutex_lock();
      }
      if (lRam0000000101fddc40 != 0) {
        qmutex_lock();
      }
      if (puRam0000000101fddc50 == (undefined8 *)0x0) {
        puVar11 = puRam0000000101fddc48;
      }
      else {
        puVar11 = (undefined8 *)*puRam0000000101fddc50;
      }
      if (lRam0000000101fddc40 != 0) {
        qmutex_unlock();
      }
      cVar5 = qisabspath(&UNK_101998c50);
      if (cVar5 != '\0') {
        while ((puVar11 != (undefined8 *)0x0 &&
               (iVar6 = _stricmp(puVar11[1],&UNK_101998c50), iVar6 != 0))) {
          puVar11 = (undefined8 *)*puVar11;
        }
      }
      if (lRam0000000101fddc40 != 0) {
        qmutex_unlock();
      }
      FUN_100116bc0(0);
    }
    else {
      FUN_1001150d0(lVar15,&UNK_101998c50,1);
      FUN_100116bc0(lVar15);
    }
  }
  else {
    FUN_100116bc0();
    if (param_1 == 0) {
      if ((debug & 0x20) != 0) {
        FUN_10004bc80(&UNK_101998c60);
      }
      FUN_1001164f0(lVar15,0,0);
    }
  }
  if ((debug & 0x20) != 0) {
    puVar8 = &UNK_10198f3cf;
    if (param_1 == 0) {
      puVar8 = &UNK_101998c80;
    }
    FUN_10004bc80(&UNK_101998c90,puVar8);
  }
  lStack_b8 = 0;
  lStack_b0 = 0;
  uStack_a8 = 0;
  puStack_a0 = (undefined8 *)0x0;
  lStack_98 = 0;
  uStack_90 = 0;
  lStack_88 = 0;
  lStack_80 = 0;
  lStack_78 = 0;
  lStack_88 = qvector_reserve(&lStack_88,0,4,1);
  lStack_80 = 4;
  func_0x0001015f0dc6(lStack_88,&UNK_101990290,3);
  *(undefined1 *)(lStack_88 + 3) = 0;
  FUN_100056800(&puStack_a0,&lStack_88);
  if (lStack_88 != 0) {
    lStack_80 = 0;
    func_0x0001003afc60();
  }
  puStack_58 = &UNK_101998c48;
  ppuStack_50 = &puStack_a0;
  for_all_extlangs(&puStack_58,0);
  if (uStack_a8 < uRam0000000101fddc88) {
    lStack_b8 = qvector_reserve(&lStack_b8,lStack_b8,uRam0000000101fddc88,0x30);
  }
  plVar12 = (longlong *)*plRam0000000101fddc80;
  cVar5 = *(char *)((longlong)plVar12 + 0x19);
  lVar16 = lStack_b8;
  puVar11 = puStack_a0;
  while (puStack_a0 = puVar11, cVar5 == '\0') {
    puStackX_18 = puVar11 + lStack_98 * 3;
    if (puVar11 != puStackX_18) {
      do {
        puVar8 = &UNK_10198c24b;
        if (plVar12[8] != 0) {
          puVar8 = (undefined *)plVar12[7];
        }
        lVar16 = get_file_ext(puVar8);
        if (lVar16 != 0) {
          puVar8 = &UNK_10198c24b;
          if (puVar11[1] != 0) {
            puVar8 = (undefined *)*puVar11;
          }
          iVar6 = func_0x0001015f0e32(puVar8,lVar16);
          if (iVar6 == 0) {
            lStack_88 = 0;
            lStack_80 = 0;
            lStack_78 = 0;
            lVar16 = plVar12[8];
            if (lVar16 == 0) {
              lVar13 = 0;
            }
            else {
              lVar13 = qalloc_or_throw(lVar16);
              lStack_88 = lVar13;
              lStack_78 = lVar16;
              func_0x0001015f0de4(lVar13,plVar12[7],lVar16);
              lStack_80 = lVar16;
            }
            lVar17 = lStack_80;
            uStack_70 = 0;
            lStack_68 = 0;
            lStack_60 = 0;
            lVar16 = plVar12[0xb];
            if (lVar16 != 0) {
              uStack_70 = qalloc_or_throw(lVar16);
              lStack_60 = lVar16;
              func_0x0001015f0de4(uStack_70,plVar12[10],lVar16);
              lStack_68 = lVar16;
            }
            lVar16 = lStack_68;
            if (uStack_a8 < lStack_b0 + 1U) {
              lStack_b8 = qvector_reserve(&lStack_b8,lStack_b8,lStack_b0 + 1U,0x30);
            }
            *(longlong *)(lStack_b8 + lStack_b0 * 0x30) = lVar13;
            *(longlong *)(lStack_b8 + 8 + lStack_b0 * 0x30) = lVar17;
            *(longlong *)(lStack_b8 + 0x10 + lStack_b0 * 0x30) = lVar17;
            *(undefined8 *)(lStack_b8 + 0x18 + lStack_b0 * 0x30) = uStack_70;
            *(longlong *)(lStack_b8 + 0x20 + lStack_b0 * 0x30) = lVar16;
            *(longlong *)(lStack_b8 + 0x28 + lStack_b0 * 0x30) = lVar16;
            lStack_b0 = lStack_b0 + 1;
          }
        }
        puVar11 = puVar11 + 3;
      } while (puVar11 != puStackX_18);
      lVar16 = lStack_b8;
    }
    plVar1 = (longlong *)plVar12[2];
    if (*(char *)((longlong)plVar1 + 0x19) == '\0') {
      cVar5 = *(char *)(*plVar1 + 0x19);
      plVar12 = plVar1;
      plVar1 = (longlong *)*plVar1;
      while (cVar5 == '\0') {
        cVar5 = *(char *)(*plVar1 + 0x19);
        plVar12 = plVar1;
        plVar1 = (longlong *)*plVar1;
      }
    }
    else {
      cVar5 = *(char *)(plVar12[1] + 0x19);
      plVar4 = (longlong *)plVar12[1];
      plVar1 = plVar12;
      while ((plVar12 = plVar4, cVar5 == '\0' && (plVar1 == (longlong *)plVar12[2]))) {
        cVar5 = *(char *)(plVar12[1] + 0x19);
        plVar4 = (longlong *)plVar12[1];
        plVar1 = plVar12;
      }
    }
    puVar11 = puStack_a0;
    cVar5 = *(char *)((longlong)plVar12 + 0x19);
  }
  lVar13 = lStack_b0 * 0x30 + lVar16;
  FUN_100113f90(lVar16,lVar13,(lVar13 - lVar16) / 0x30,(ulonglong)puStackX_18 & 0xff);
  if (puStack_a0 != (undefined8 *)0x0) {
    puVar11 = puStack_a0;
    if (lStack_98 != 0) {
      lVar13 = 0;
      lVar16 = lStack_98;
      do {
        if (*(longlong *)((longlong)puVar11 + lVar13) != 0) {
          *(undefined8 *)((longlong)puVar11 + lVar13 + 8) = 0;
          func_0x0001003afc60();
          *(undefined8 *)((longlong)puVar11 + lVar13) = 0;
          *(undefined8 *)((longlong)puVar11 + lVar13 + 0x10) = 0;
          puVar11 = puStack_a0;
        }
        lVar13 = lVar13 + 0x18;
        lVar16 = lVar16 + -1;
      } while (lVar16 != 0);
    }
    lStack_98 = 0;
    func_0x0001003afc60(puVar11);
  }
  lVar17 = lStack_b0 * 0x30 + lStack_b8;
  lVar16 = lStack_b8;
  lVar13 = lStack_b0;
  do {
    lStack_b0 = lVar13;
    if (lVar16 == lVar17) {
      lVar15 = 0;
      if (lStack_b8 != 0) {
        if (lVar13 != 0) {
          do {
            plVar12 = (longlong *)(lStack_b8 + lVar15);
            if (plVar12[3] != 0) {
              plVar12[4] = 0;
              func_0x0001003afc60();
              plVar12[3] = 0;
              plVar12[5] = 0;
            }
            if (*plVar12 != 0) {
              plVar12[1] = 0;
              func_0x0001003afc60();
              *plVar12 = 0;
              plVar12[2] = 0;
            }
            lVar15 = lVar15 + 0x30;
            lVar13 = lVar13 + -1;
          } while (lVar13 != 0);
        }
        lStack_b0 = 0;
        func_0x0001003afc60(lStack_b8);
      }
      return;
    }
    lVar13 = *(longlong *)(lVar15 + 0x30);
    lVar14 = *(longlong *)(lVar15 + 0x38) * 0x68 + lVar13;
    if (lVar13 != lVar14) {
      lVar2 = *(longlong *)(lVar16 + 0x20);
      do {
        puVar8 = &UNK_10198c24b;
        if (lVar2 != 0) {
          puVar8 = *(undefined **)(lVar16 + 0x18);
        }
        puVar7 = &UNK_10198c24b;
        if (*(longlong *)(lVar13 + 0x20) != 0) {
          puVar7 = *(undefined **)(lVar13 + 0x18);
        }
        iVar6 = func_0x0001015f0e32(puVar7,puVar8);
        if (iVar6 == 0) {
          if (((lVar13 != 0) && ((*(byte *)(lVar13 + 0x60) & 0x40) != 0)) &&
             (cVar5 = (*_callui)(0x35), cVar5 == '\0')) goto code_r0x00010011605b;
          break;
        }
        lVar13 = lVar13 + 0x68;
      } while (lVar13 != lVar14);
    }
    FUN_1001188d0(0,lVar15,lVar16,0,0,0,param_1);
code_r0x00010011605b:
    lVar16 = lVar16 + 0x30;
    lVar13 = lStack_b0;
  } while( true );
}

