// requested: get_idcv_attr
// resolved: get_idcv_attr @ 100346060


undefined4 get_idcv_attr(undefined8 *param_1,char *param_2,longlong param_3,char param_4)

{
  undefined8 uVar1;
  undefined8 uVar2;
  undefined8 uVar3;
  char cVar4;
  int iVar5;
  undefined4 uVar6;
  undefined8 uVar7;
  longlong lVar8;
  longlong lVar9;
  undefined *puVar10;
  longlong *plVar11;
  undefined *puVar12;
  undefined *puVar13;
  longlong *plVar14;
  longlong *plVar15;
  undefined8 *puStackX_8;
  longlong *plStackX_10;
  undefined *puStack_118;
  longlong lStack_110;
  undefined8 uStack_108;
  undefined8 uStack_100;
  undefined8 uStack_f8;
  undefined8 uStack_f0;
  undefined8 uStack_e8;
  longlong *plStack_e0;
  undefined1 auStack_d8 [160];
  
  puStackX_8 = param_1;
                    /* 0x346060  656  get_idcv_attr */
  qmutex_lock(uRam0000000101fe5a88);
  uVar7 = FUN_10034a670();
  if (param_2 == (char *)0x0) {
    lVar8 = find_idc_gvar();
    if (lVar8 == 0) {
      iVar5 = FUN_100349af0(uVar7,param_3);
      if (iVar5 == 0x7fffffff) {
        set_error_string(0,param_3);
        uVar6 = 0x602;
        goto code_r0x000100346149;
      }
      if (param_1 != (undefined8 *)0x0) {
        free_idcv(param_1);
        *(undefined1 *)param_1 = 6;
        *(int *)(param_1 + 1) = iVar5;
        qmutex_unlock(uRam0000000101fe5a88);
        return 0;
      }
    }
    else if (param_1 != (undefined8 *)0x0) {
      uStack_100 = (undefined *)CONCAT71(uStack_100._1_7_,2);
      uStack_f8 = 0;
      uStack_f0 = 0;
      uStack_e8 = 0;
      copy_idcv(&uStack_100,lVar8);
      uVar7 = *param_1;
      uVar1 = param_1[1];
      uVar2 = param_1[2];
      uVar3 = param_1[3];
      *(undefined4 *)param_1 = (undefined4)uStack_100;
      *(undefined4 *)((longlong)param_1 + 4) = uStack_100._4_4_;
      *(undefined4 *)(param_1 + 1) = (undefined4)uStack_f8;
      *(undefined4 *)((longlong)param_1 + 0xc) = uStack_f8._4_4_;
      *(undefined4 *)(param_1 + 2) = (undefined4)uStack_f0;
      *(undefined4 *)((longlong)param_1 + 0x14) = uStack_f0._4_4_;
      *(undefined4 *)(param_1 + 3) = (undefined4)uStack_e8;
      *(undefined4 *)((longlong)param_1 + 0x1c) = uStack_e8._4_4_;
      uStack_100 = (undefined *)uVar7;
      uStack_f8 = uVar1;
      uStack_f0 = uVar2;
      uStack_e8 = uVar3;
      free_idcv(&uStack_100);
      qmutex_unlock(uRam0000000101fe5a88);
      return 0;
    }
    goto code_r0x00010034632d;
  }
  if (*param_2 != '\x05') {
    uVar6 = 0x5fc;
code_r0x000100346149:
    qmutex_unlock(uRam0000000101fe5a88);
    func_0x0001003b4090(uVar6);
    return uVar6;
  }
  plVar15 = *(longlong **)(param_2 + 8);
  puStack_118 = (undefined *)0x0;
  lStack_110 = 0;
  uStack_108 = 0;
  plStack_e0 = plVar15;
  if (param_3 != 0) {
    lVar9 = func_0x0001015f0e20(param_3);
    lVar8 = lVar9 + 1;
    puVar10 = (undefined *)0x0;
    if (lVar8 != 0) {
      puVar10 = (undefined *)qvector_reserve(&puStack_118,0,lVar8,1);
      puStack_118 = puVar10;
    }
    lStack_110 = lVar8;
    func_0x0001015f0dc6(puVar10,param_3,lVar9);
    puStack_118[lVar9] = 0;
  }
  lVar8 = lStack_110;
  puVar10 = puStack_118;
  plVar15 = (longlong *)*plVar15;
  plVar14 = (longlong *)plVar15[1];
  plStackX_10 = plVar15;
  if (*(char *)((longlong)plVar14 + 0x19) == '\0') {
    do {
      puVar13 = &UNK_10198c24b;
      if (lVar8 != 0) {
        puVar13 = puVar10;
      }
      puVar12 = &UNK_10198c24b;
      if (plVar14[5] != 0) {
        puVar12 = (undefined *)plVar14[4];
      }
      iVar5 = func_0x0001015f0e32(puVar12,puVar13);
      plVar11 = plVar14 + 2;
      if (-1 < iVar5) {
        plVar11 = plVar14;
        plVar15 = plVar14;
      }
      plVar14 = (longlong *)*plVar11;
    } while (*(char *)((longlong)plVar14 + 0x19) == '\0');
    param_1 = puStackX_8;
  }
  if (*(char *)((longlong)plVar15 + 0x19) == '\0') {
    puVar13 = &UNK_10198c24b;
    if (plVar15[5] != 0) {
      puVar13 = (undefined *)plVar15[4];
    }
    puVar12 = &UNK_10198c24b;
    if (lStack_110 != 0) {
      puVar12 = puVar10;
    }
    iVar5 = func_0x0001015f0e32(puVar12,puVar13);
    if (iVar5 < 0) goto code_r0x0001003462ad;
  }
  else {
code_r0x0001003462ad:
    plVar15 = plStackX_10;
  }
  if (puVar10 != (undefined *)0x0) {
    lStack_110 = 0;
    func_0x0001003afc60(puVar10);
    puStack_118 = (undefined *)0x0;
    uStack_108 = 0;
  }
  plVar14 = plStack_e0;
  if (plVar15 == (longlong *)*plStack_e0) {
    plStackX_10 = (longlong *)FUN_10034a590((longlong)*(int *)((longlong)plStack_e0 + 0x14));
    puStack_118 = (undefined *)0x0;
    lStack_110 = 0;
    uStack_108 = 0;
    if (param_3 != 0) {
      lVar9 = func_0x0001015f0e20(param_3);
      lVar8 = lVar9 + 1;
      puVar10 = (undefined *)0x0;
      if (lVar8 != 0) {
        puVar10 = (undefined *)qvector_reserve(&puStack_118,0,lVar8,1);
        puStack_118 = puVar10;
      }
      lStack_110 = lVar8;
      func_0x0001015f0dc6(puVar10,param_3,lVar9);
      puStack_118[lVar9] = 0;
    }
    iVar5 = FUN_100340ff0(plStackX_10,&puStack_118);
    if (puStack_118 != (undefined *)0x0) {
      lStack_110 = 0;
      func_0x0001003afc60();
    }
    if (iVar5 == -1) {
      qmutex_unlock(uRam0000000101fe5a88);
      if (param_4 != '\0') {
        puStack_118 = (undefined *)0x0;
        lStack_110 = 0;
        uStack_108 = 0;
        if (param_3 != 0) {
          lVar9 = func_0x0001015f0e20(param_3);
          lVar8 = lVar9 + 1;
          puVar10 = (undefined *)0x0;
          if (lVar8 != 0) {
            puVar10 = (undefined *)qvector_reserve(&puStack_118,0,lVar8,1);
            puStack_118 = puVar10;
          }
          lStack_110 = lVar8;
          func_0x0001015f0dc6(puVar10,param_3,lVar9);
          puStack_118[lVar9] = 0;
        }
        FUN_10033d320(auStack_d8,0,1);
        cVar4 = FUN_100341420(auStack_d8,plVar14,&puStack_118,&puStackX_8);
        if (cVar4 != '\0') {
          FUN_10033d5c0(auStack_d8);
          if (puStack_118 != (undefined *)0x0) {
            lStack_110 = 0;
            func_0x0001003afc60();
          }
          return 0;
        }
        FUN_10033d5c0(auStack_d8);
        if (puStack_118 != (undefined *)0x0) {
          lStack_110 = 0;
          func_0x0001003afc60();
        }
      }
      uStack_100 = (undefined *)0x0;
      uStack_f8 = 0;
      uStack_f0 = 0;
      lVar8 = FUN_10034a590((longlong)*(int *)((longlong)plVar14 + 0x14));
      puVar10 = &UNK_10198c24b;
      if (*(longlong *)(lVar8 + 0x20) != 0) {
        puVar10 = *(undefined **)(lVar8 + 0x18);
      }
      FUN_10002cc20(&uStack_100,&UNK_1019985b0,puVar10,param_3);
      puVar10 = &UNK_10198c24b;
      if (uStack_f8 != 0) {
        puVar10 = uStack_100;
      }
      set_error_string(0,puVar10);
      uVar6 = func_0x0001003b4090(0x602);
      if (uStack_100 == (undefined *)0x0) {
        return uVar6;
      }
      uStack_f8 = 0;
      func_0x0001003afc60();
      return uVar6;
    }
    if (param_1 != (undefined8 *)0x0) {
      free_idcv(param_1);
      *(undefined1 *)param_1 = 6;
      *(int *)(param_1 + 1) = iVar5;
      qmutex_unlock(uRam0000000101fe5a88);
      return 0;
    }
  }
  else if (param_1 != (undefined8 *)0x0) {
    uStack_100 = (undefined *)CONCAT71(uStack_100._1_7_,2);
    uStack_f8 = 0;
    uStack_f0 = 0;
    uStack_e8 = 0;
    copy_idcv(&uStack_100,plVar15 + 7);
    uVar7 = *param_1;
    uVar1 = param_1[1];
    uVar2 = param_1[2];
    uVar3 = param_1[3];
    *(undefined4 *)param_1 = (undefined4)uStack_100;
    *(undefined4 *)((longlong)param_1 + 4) = uStack_100._4_4_;
    *(undefined4 *)(param_1 + 1) = (undefined4)uStack_f8;
    *(undefined4 *)((longlong)param_1 + 0xc) = uStack_f8._4_4_;
    *(undefined4 *)(param_1 + 2) = (undefined4)uStack_f0;
    *(undefined4 *)((longlong)param_1 + 0x14) = uStack_f0._4_4_;
    *(undefined4 *)(param_1 + 3) = (undefined4)uStack_e8;
    *(undefined4 *)((longlong)param_1 + 0x1c) = uStack_e8._4_4_;
    uStack_100 = (undefined *)uVar7;
    uStack_f8 = uVar1;
    uStack_f0 = uVar2;
    uStack_e8 = uVar3;
    free_idcv(&uStack_100);
  }
code_r0x00010034632d:
  qmutex_unlock(uRam0000000101fe5a88);
  return 0;
}

