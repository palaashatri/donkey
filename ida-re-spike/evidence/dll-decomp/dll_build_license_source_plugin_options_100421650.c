// requested: build_license_source_plugin_options
// resolved: build_license_source_plugin_options @ 100421650


undefined1 build_license_source_plugin_options(undefined8 param_1,longlong *param_2)

{
  ulonglong uVar1;
  undefined1 uVar2;
  undefined8 *puVar3;
  longlong lVar4;
  longlong *plVar5;
  longlong lVar6;
  longlong lStack_118;
  longlong lStack_110;
  undefined8 uStack_108;
  longlong lStack_100;
  longlong lStack_f8;
  undefined8 uStack_f0;
  undefined1 *puStack_e8;
  undefined8 uStack_e0;
  undefined8 uStack_d8;
  undefined *puStack_c8;
  longlong alStack_c0 [3];
  undefined2 uStack_a8;
  longlong lStack_a0;
  undefined8 uStack_98;
  undefined8 uStack_90;
  longlong lStack_88;
  undefined8 uStack_80;
  undefined8 uStack_78;
  longlong lStack_70;
  undefined8 uStack_68;
  undefined8 uStack_60;
  undefined2 uStack_58;
  longlong lStack_50;
  undefined8 uStack_48;
  undefined8 uStack_40;
  longlong lStack_38;
  undefined8 uStack_30;
  undefined8 uStack_28;
  uint uStack_20;
  
                    /* 0x421650  114  build_license_source_plugin_options */
  lVar6 = param_2[5];
  if ((char)lVar6 == '\0') {
    uVar1 = param_2[7];
  }
  else {
    uVar1 = param_2[1];
  }
  uVar2 = 0;
  if (1 < uVar1) {
    lStack_118 = 0;
    lStack_110 = 0;
    uStack_108 = 0;
    lStack_118 = qvector_reserve(&lStack_118,0,1,0x30);
    if ((char)lVar6 == '\0') {
      puVar3 = (undefined8 *)(lStack_110 * 0x30 + lStack_118);
      *puVar3 = 0;
      puVar3[1] = 0;
      puVar3[2] = 0;
      puVar3[3] = 0;
      puVar3[4] = 0;
      puVar3[5] = 0;
      lStack_110 = lStack_110 + 1;
      FUN_10002b4d0(puVar3,&UNK_1019cdab0,7);
      if (1 < (ulonglong)param_2[7]) {
        FUN_100049100(puVar3 + 3);
      }
    }
    else {
      puVar3 = (undefined8 *)(lStack_110 * 0x30 + lStack_118);
      *puVar3 = 0;
      puVar3[1] = 0;
      puVar3[2] = 0;
      puVar3[3] = 0;
      puVar3[4] = 0;
      puVar3[5] = 0;
      lStack_110 = lStack_110 + 1;
      FUN_10002b4d0(puVar3,&UNK_1019cdaa4,6);
      puStack_e8 = (undefined1 *)0x0;
      uStack_e0 = 0;
      uStack_d8 = 0;
      puStack_e8 = (undefined1 *)qvector_reserve(&puStack_e8,0,1);
      uStack_e0 = 1;
      *puStack_e8 = 0;
      alStack_c0[0] = 0;
      alStack_c0[1] = 0;
      alStack_c0[2] = 0;
      alStack_c0[0] = qalloc_or_throw(1);
      alStack_c0[2] = 1;
      func_0x0001015f0de4(alStack_c0[0],puStack_e8,1);
      alStack_c0[1] = 1;
      uStack_a8 = 0;
      lStack_a0 = 0;
      uStack_98 = 0;
      uStack_90 = 0;
      lStack_88 = 0;
      uStack_80 = 0;
      uStack_78 = 0;
      puStack_c8 = &UNK_1019b71b0;
      lStack_70 = 0;
      uStack_68 = 0;
      uStack_60 = 0;
      uStack_58 = 0;
      lStack_50 = 0;
      uStack_48 = 0;
      uStack_40 = 0;
      lStack_38 = 0;
      uStack_30 = 0;
      uStack_28 = 0;
      uStack_20 = 0;
      if (puStack_e8 != (undefined1 *)0x0) {
        uStack_e0 = 0;
        func_0x0001003afc60();
        puStack_e8 = (undefined1 *)0x0;
        uStack_d8 = 0;
      }
      if (alStack_c0 != param_2) {
        lVar6 = param_2[1] + -1;
        if (param_2[1] == 0) {
          lVar6 = 0;
        }
        if (lVar6 == 0) {
          alStack_c0[1] = 0;
        }
        else {
          FUN_10002b4d0(alStack_c0,*param_2);
        }
      }
      uStack_a8 = (undefined2)param_2[3];
      if ((char)param_2[4] == '\0') {
        uStack_20 = uStack_20 | 1;
      }
      else {
        uStack_20 = uStack_20 & 0xfffffffe;
      }
      lStack_100 = 0;
      lStack_f8 = 0;
      uStack_f0 = 0;
      FUN_100371730(&puStack_c8,&lStack_100);
      FUN_10041e530(&lStack_118,lStack_110 * 0x30 + lStack_118,lStack_100,
                    lStack_f8 * 0x30 + lStack_100);
      if (lStack_100 != 0) {
        if (lStack_f8 != 0) {
          lVar4 = 0;
          lVar6 = lStack_f8;
          do {
            plVar5 = (longlong *)(lStack_100 + lVar4);
            if (plVar5[3] != 0) {
              plVar5[4] = 0;
              func_0x0001003afc60();
              plVar5[3] = 0;
              plVar5[5] = 0;
            }
            if (*plVar5 != 0) {
              plVar5[1] = 0;
              func_0x0001003afc60();
              *plVar5 = 0;
              plVar5[2] = 0;
            }
            lVar4 = lVar4 + 0x30;
            lVar6 = lVar6 + -1;
          } while (lVar6 != 0);
        }
        lStack_f8 = 0;
        func_0x0001003afc60(lStack_100);
        lStack_100 = 0;
        uStack_f0 = 0;
      }
      puStack_c8 = &UNK_1019b71b0;
      if (lStack_38 != 0) {
        uStack_30 = 0;
        func_0x0001003afc60();
        lStack_38 = 0;
        uStack_28 = 0;
      }
      if (lStack_50 != 0) {
        uStack_48 = 0;
        func_0x0001003afc60();
        lStack_50 = 0;
        uStack_40 = 0;
      }
      if (lStack_70 != 0) {
        uStack_68 = 0;
        func_0x0001003afc60();
        lStack_70 = 0;
        uStack_60 = 0;
      }
      if (lStack_88 != 0) {
        uStack_80 = 0;
        func_0x0001003afc60();
        lStack_88 = 0;
        uStack_78 = 0;
      }
      if (lStack_a0 != 0) {
        uStack_98 = 0;
        func_0x0001003afc60();
        lStack_a0 = 0;
        uStack_90 = 0;
      }
      if (alStack_c0[0] != 0) {
        alStack_c0[1] = 0;
        func_0x0001003afc60();
      }
    }
    build_plugin_options(param_1,&lStack_118,&UNK_101990d90);
    quote_cmdline_arg(param_1);
    if (lStack_118 != 0) {
      if (lStack_110 != 0) {
        lVar4 = 0;
        lVar6 = lStack_110;
        do {
          plVar5 = (longlong *)(lStack_118 + lVar4);
          if (plVar5[3] != 0) {
            plVar5[4] = 0;
            func_0x0001003afc60();
            plVar5[3] = 0;
            plVar5[5] = 0;
          }
          if (*plVar5 != 0) {
            plVar5[1] = 0;
            func_0x0001003afc60();
            *plVar5 = 0;
            plVar5[2] = 0;
          }
          lVar4 = lVar4 + 0x30;
          lVar6 = lVar6 + -1;
        } while (lVar6 != 0);
      }
      lStack_110 = 0;
      func_0x0001003afc60(lStack_118);
    }
    uVar2 = 1;
  }
  return uVar2;
}

