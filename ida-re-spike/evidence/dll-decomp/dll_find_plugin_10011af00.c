// requested: find_plugin
// resolved: find_plugin @ 10011af00


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined8 find_plugin(undefined *param_1,char param_2)

{
  longlong lVar1;
  longlong *plVar2;
  undefined8 uVar3;
  undefined8 uVar4;
  char cVar5;
  int iVar6;
  longlong lVar7;
  longlong lVar8;
  undefined *puVar9;
  undefined8 uVar10;
  undefined *puVar11;
  longlong *plVar12;
  undefined *puVar13;
  undefined8 *puVar14;
  longlong *plVar15;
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
  
                    /* 0x11af00  460  find_plugin */
  cVar5 = func_0x00010009ef90();
  if ((cVar5 != '\0') && (lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x6b0), lVar1 != 0)) {
    if (param_1 == (undefined *)0x0) {
code_r0x0001001153c8:
      uVar10 = 0;
    }
    else {
      iVar6 = func_0x0001015f0e32(param_1,&UNK_101998c50);
      puVar13 = &UNK_101998720;
      if (iVar6 != 0) {
        puVar13 = param_1;
      }
      lVar7 = FUN_100118210(lVar1,puVar13);
      if (((lVar7 == 0) && (param_2 != '\0')) &&
         (lVar7 = FUN_1001164f0(lVar1,puVar13,0), lVar7 == 0)) {
        puStack_78 = (undefined *)0x0;
        uStack_70 = 0;
        uStack_68 = 0;
        lStack_60 = 0;
        uStack_58 = 0;
        uStack_50 = 0;
        cVar5 = qisabspath(puVar13);
        uStack_98 = 0;
        if (cVar5 == '\0') {
          puStack_a8 = (undefined *)0x0;
          lStack_a0 = 0;
          lVar8 = func_0x0001015f0e20(puVar13);
          lVar7 = lVar8 + 1;
          puVar9 = (undefined *)0x0;
          if (lVar7 != 0) {
            puVar9 = (undefined *)qvector_reserve(&puStack_a8,0,lVar7,1);
            puStack_a8 = puVar9;
          }
          lStack_a0 = lVar7;
          func_0x0001015f0dc6(puVar9,puVar13,lVar8);
          lVar7 = lStack_a0;
          puVar13 = puStack_a8;
          puStack_a8[lVar8] = 0;
          plVar2 = plRam0000000101fddc80;
          plVar12 = (longlong *)plRam0000000101fddc80[1];
          cVar5 = *(char *)((longlong)plVar12 + 0x19);
          plVar15 = plRam0000000101fddc80;
          while (cVar5 == '\0') {
            puVar9 = &UNK_10198c24b;
            if (lVar7 != 0) {
              puVar9 = puVar13;
            }
            puVar11 = &UNK_10198c24b;
            if (plVar12[5] != 0) {
              puVar11 = (undefined *)plVar12[4];
            }
            iVar6 = func_0x0001015f0e32(puVar11,puVar9);
            if (iVar6 < 0) {
              plVar12 = plVar12 + 2;
            }
            else {
              plVar15 = plVar12;
            }
            plVar12 = (longlong *)*plVar12;
            cVar5 = *(char *)((longlong)plVar12 + 0x19);
          }
          if (*(char *)((longlong)plVar15 + 0x19) == '\0') {
            puVar9 = &UNK_10198c24b;
            if (plVar15[5] != 0) {
              puVar9 = (undefined *)plVar15[4];
            }
            puVar11 = &UNK_10198c24b;
            if (lVar7 != 0) {
              puVar11 = puVar13;
            }
            iVar6 = func_0x0001015f0e32(puVar11,puVar9);
            if (iVar6 < 0) goto code_r0x00010011535a;
          }
          else {
code_r0x00010011535a:
            plVar15 = plVar2;
          }
          if (plVar15 == plVar2) {
            puVar9 = &UNK_10198c24b;
            if (lVar7 != 0) {
              puVar9 = puVar13;
            }
            FUN_10004bc80(&UNK_101998cf8,puVar9);
            if (puStack_a8 != (undefined *)0x0) {
              lStack_a0 = 0;
              func_0x0001003afc60(puStack_a8);
              puStack_a8 = (undefined *)0x0;
              uStack_98 = 0;
            }
            if (lStack_60 != 0) {
              uStack_58 = 0;
              func_0x0001003afc60();
              lStack_60 = 0;
              uStack_50 = 0;
            }
            if (puStack_78 != (undefined *)0x0) {
              uStack_70 = 0;
              func_0x0001003afc60();
            }
            goto code_r0x0001001153c8;
          }
          FUN_100114650(&puStack_78,plVar15 + 7);
          if (puStack_a8 != (undefined *)0x0) {
            lStack_a0 = 0;
            func_0x0001003afc60();
          }
        }
        else {
          puStack_a8 = (undefined *)0x0;
          lStack_a0 = 0;
          lStack_90 = 0;
          uStack_88 = 0;
          uStack_80 = 0;
          lVar7 = func_0x0001015f0e20(puVar13);
          if (lVar7 == 0) {
            lStack_a0 = 0;
          }
          else {
            FUN_10002b4d0(&puStack_a8,puVar13,lVar7);
          }
          plugin_name_from_path_or_name(&lStack_90,puVar13);
          uVar10 = uStack_98;
          lVar7 = lStack_a0;
          puVar13 = puStack_a8;
          puStack_a8 = (undefined *)0x0;
          lStack_a0 = 0;
          uStack_98 = 0;
          if (puStack_78 != (undefined *)0x0) {
            uStack_70 = 0;
            func_0x0001003afc60();
          }
          uVar4 = uStack_80;
          uVar3 = uStack_88;
          lVar8 = lStack_90;
          puStack_78 = puVar13;
          uStack_70 = lVar7;
          uStack_68 = uVar10;
          lStack_90 = 0;
          uStack_88 = 0;
          uStack_80 = 0;
          if (lStack_60 != 0) {
            uStack_58 = 0;
            func_0x0001003afc60(lStack_60);
          }
          lStack_60 = lVar8;
          uStack_58 = uVar3;
          uStack_50 = uVar4;
          if (lStack_90 != 0) {
            uStack_88 = 0;
            func_0x0001003afc60();
            lStack_90 = 0;
            uStack_80 = 0;
          }
          if (puStack_a8 != (undefined *)0x0) {
            lStack_a0 = 0;
            func_0x0001003afc60();
          }
        }
        lVar7 = FUN_1001188d0(0,lVar1,&puStack_78,0,0,0,0);
        if ((lVar7 != 0) && ((*(byte *)(lVar7 + 0x90) & 0x10) == 0)) {
          (*_callui)(0x33);
        }
        if (lStack_60 != 0) {
          uStack_58 = 0;
          func_0x0001003afc60();
          lStack_60 = 0;
          uStack_50 = 0;
        }
        if (puStack_78 != (undefined *)0x0) {
          uStack_70 = 0;
          func_0x0001003afc60();
          puStack_78 = (undefined *)0x0;
          uStack_68 = 0;
        }
      }
      uVar10 = FUN_100115690(lVar1,lVar7,param_2);
    }
    return uVar10;
  }
  if (lRam0000000101fddc40 != 0) {
    qmutex_lock();
  }
  if (lRam0000000101fddc40 != 0) {
    qmutex_lock();
  }
  if (puRam0000000101fddc50 == (undefined8 *)0x0) {
    puVar14 = puRam0000000101fddc48;
  }
  else {
    puVar14 = (undefined8 *)*puRam0000000101fddc50;
  }
  if (lRam0000000101fddc40 != 0) {
    qmutex_unlock();
  }
  cVar5 = qisabspath(param_1);
  if (cVar5 == '\0') {
    for (; puVar14 != (undefined8 *)0x0; puVar14 = (undefined8 *)*puVar14) {
      puVar13 = &UNK_10198c24b;
      if (puVar14[0x15] != 0) {
        puVar13 = (undefined *)puVar14[0x14];
      }
      iVar6 = func_0x0001015f0e32(puVar13,param_1);
      if (iVar6 == 0) goto code_r0x00010011b02a;
    }
  }
  else {
    for (; puVar14 != (undefined8 *)0x0; puVar14 = (undefined8 *)*puVar14) {
      iVar6 = _stricmp(puVar14[1],param_1);
      if (iVar6 == 0) goto code_r0x00010011b02a;
    }
  }
code_r0x00010011afc9:
  uVar10 = 0;
code_r0x00010011afcb:
  if (lRam0000000101fddc40 != 0) {
    qmutex_unlock();
  }
  return uVar10;
code_r0x00010011b02a:
  if (puVar14 != (undefined8 *)0x0) {
    uVar10 = puVar14[6];
    goto code_r0x00010011afcb;
  }
  goto code_r0x00010011afc9;
}

