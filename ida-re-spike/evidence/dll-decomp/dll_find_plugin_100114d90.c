// requested: find_plugin
// resolved: find_plugin @ 100114d90


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined8 find_plugin(undefined *param_1,char param_2)

{
  longlong *plVar1;
  undefined8 uVar2;
  undefined8 uVar3;
  char cVar4;
  int iVar5;
  longlong lVar6;
  longlong lVar7;
  undefined *puVar8;
  undefined8 uVar9;
  longlong lVar10;
  undefined *puVar11;
  longlong *plVar12;
  undefined *puVar13;
  longlong *plVar14;
  undefined *puStack_a8;
  longlong lStack_a0;
  undefined8 uStack_98;
  longlong lStack_90;
  undefined8 uStack_88;
  undefined8 uStack_80;
  undefined *puStack_78;
  undefined8 uStack_70;
  undefined8 uStack_68;
  longlong lStack_60;
  undefined8 uStack_58;
  undefined8 uStack_50;
  
                    /* 0x114d90  459  find_plugin */
  cVar4 = func_0x00010009beb0();
  if ((cVar4 == '\0') || (lVar10 = *(longlong *)(lRam0000000101fc2c48 + 0x5f0), lVar10 == 0)) {
    if (lRam0000000101fc2d50 != 0) {
      qmutex_lock();
    }
    if (lRam0000000101fc2d50 != 0) {
      qmutex_lock();
    }
    uVar9 = uRam0000000101fc2d58;
    if (puRam0000000101fc2d60 != (undefined8 *)0x0) {
      uVar9 = *puRam0000000101fc2d60;
    }
    if (lRam0000000101fc2d50 != 0) {
      qmutex_unlock();
    }
    lVar10 = FUN_1001120c0(uVar9,param_1);
    if (lVar10 == 0) {
      uVar9 = 0;
    }
    else {
      uVar9 = *(undefined8 *)(lVar10 + 0x30);
    }
    if (lRam0000000101fc2d50 != 0) {
      qmutex_unlock();
    }
    return uVar9;
  }
  if (param_1 == (undefined *)0x0) {
code_r0x00010010f138:
    uVar9 = 0;
  }
  else {
    iVar5 = func_0x0001015e1702(param_1,&UNK_1019804a0);
    puVar13 = &UNK_10197ff68;
    if (iVar5 != 0) {
      puVar13 = param_1;
    }
    lVar6 = FUN_1001120c0(*(undefined8 *)(lVar10 + 8),puVar13);
    if (((lVar6 == 0) && (param_2 != '\0')) && (lVar6 = FUN_1001102e0(lVar10,puVar13,0), lVar6 == 0)
       ) {
      puStack_78 = (undefined *)0x0;
      uStack_70 = 0;
      uStack_68 = 0;
      lStack_60 = 0;
      uStack_58 = 0;
      uStack_50 = 0;
      cVar4 = qisabspath(puVar13);
      uStack_98 = 0;
      if (cVar4 == '\0') {
        puStack_a8 = (undefined *)0x0;
        lStack_a0 = 0;
        lVar7 = func_0x0001015e16f0(puVar13);
        lVar6 = lVar7 + 1;
        puVar8 = (undefined *)0x0;
        if (lVar6 != 0) {
          puVar8 = (undefined *)qvector_reserve(&puStack_a8,0,lVar6,1);
          puStack_a8 = puVar8;
        }
        lStack_a0 = lVar6;
        func_0x0001015e1696(puVar8,puVar13,lVar7);
        lVar6 = lStack_a0;
        puVar13 = puStack_a8;
        puStack_a8[lVar7] = 0;
        plVar1 = plRam0000000101fc2d90;
        plVar12 = (longlong *)plRam0000000101fc2d90[1];
        cVar4 = *(char *)((longlong)plVar12 + 0x19);
        plVar14 = plRam0000000101fc2d90;
        while (cVar4 == '\0') {
          puVar8 = &UNK_101974243;
          if (lVar6 != 0) {
            puVar8 = puVar13;
          }
          puVar11 = &UNK_101974243;
          if (plVar12[5] != 0) {
            puVar11 = (undefined *)plVar12[4];
          }
          iVar5 = func_0x0001015e1702(puVar11,puVar8);
          if (iVar5 < 0) {
            plVar12 = plVar12 + 2;
          }
          else {
            plVar14 = plVar12;
          }
          plVar12 = (longlong *)*plVar12;
          cVar4 = *(char *)((longlong)plVar12 + 0x19);
        }
        if (*(char *)((longlong)plVar14 + 0x19) == '\0') {
          puVar8 = &UNK_101974243;
          if (plVar14[5] != 0) {
            puVar8 = (undefined *)plVar14[4];
          }
          puVar11 = &UNK_101974243;
          if (lVar6 != 0) {
            puVar11 = puVar13;
          }
          iVar5 = func_0x0001015e1702(puVar11,puVar8);
          if (iVar5 < 0) goto code_r0x00010010f0ca;
        }
        else {
code_r0x00010010f0ca:
          plVar14 = plVar1;
        }
        if (plVar14 == plVar1) {
          puVar8 = &UNK_101974243;
          if (lVar6 != 0) {
            puVar8 = puVar13;
          }
          FUN_10004b3f0(&UNK_101980548,puVar8);
          if (puStack_a8 != (undefined *)0x0) {
            lStack_a0 = 0;
            func_0x0001003a0e10(puStack_a8);
            puStack_a8 = (undefined *)0x0;
            uStack_98 = 0;
          }
          if (lStack_60 != 0) {
            uStack_58 = 0;
            func_0x0001003a0e10();
            lStack_60 = 0;
            uStack_50 = 0;
          }
          if (puStack_78 != (undefined *)0x0) {
            uStack_70 = 0;
            func_0x0001003a0e10();
          }
          goto code_r0x00010010f138;
        }
        FUN_10010e3c0(&puStack_78,plVar14 + 7);
        if (puStack_a8 != (undefined *)0x0) {
          lStack_a0 = 0;
          func_0x0001003a0e10();
        }
      }
      else {
        puStack_a8 = (undefined *)0x0;
        lStack_a0 = 0;
        lStack_90 = 0;
        uStack_88 = 0;
        uStack_80 = 0;
        lVar6 = func_0x0001015e16f0(puVar13);
        if (lVar6 == 0) {
          lStack_a0 = 0;
        }
        else {
          FUN_10002b380(&puStack_a8,puVar13,lVar6);
        }
        plugin_name_from_path_or_name(&lStack_90,puVar13);
        uVar9 = uStack_98;
        lVar6 = lStack_a0;
        puVar13 = puStack_a8;
        puStack_a8 = (undefined *)0x0;
        lStack_a0 = 0;
        uStack_98 = 0;
        if (puStack_78 != (undefined *)0x0) {
          uStack_70 = 0;
          func_0x0001003a0e10();
        }
        uVar3 = uStack_80;
        uVar2 = uStack_88;
        lVar7 = lStack_90;
        puStack_78 = puVar13;
        uStack_70 = lVar6;
        uStack_68 = uVar9;
        lStack_90 = 0;
        uStack_88 = 0;
        uStack_80 = 0;
        if (lStack_60 != 0) {
          uStack_58 = 0;
          func_0x0001003a0e10(lStack_60);
        }
        lStack_60 = lVar7;
        uStack_58 = uVar2;
        uStack_50 = uVar3;
        if (lStack_90 != 0) {
          uStack_88 = 0;
          func_0x0001003a0e10();
          lStack_90 = 0;
          uStack_80 = 0;
        }
        if (puStack_a8 != (undefined *)0x0) {
          lStack_a0 = 0;
          func_0x0001003a0e10();
        }
      }
      lVar6 = FUN_1001127f0(0,lVar10,&puStack_78,0,0,0,0);
      if ((lVar6 != 0) && ((*(byte *)(lVar6 + 0x90) & 0x10) == 0)) {
        (*_callui)(0x33);
      }
      if (lStack_60 != 0) {
        uStack_58 = 0;
        func_0x0001003a0e10();
        lStack_60 = 0;
        uStack_50 = 0;
      }
      if (puStack_78 != (undefined *)0x0) {
        uStack_70 = 0;
        func_0x0001003a0e10();
        puStack_78 = (undefined *)0x0;
        uStack_68 = 0;
      }
    }
    uVar9 = FUN_10010f400(lVar10,lVar6,param_2);
  }
  return uVar9;
}

