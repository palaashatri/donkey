// requested: dbg_load_exceptions
// resolved: dbg_load_exceptions @ 100179e00


/* WARNING: Removing unreachable block (ram,0x000100174792) */

undefined8 dbg_load_exceptions(ulonglong *param_1)

{
  uint uVar1;
  undefined4 uVar2;
  undefined4 uVar3;
  undefined8 *puVar4;
  longlong lVar5;
  undefined8 uVar6;
  undefined4 *puVar7;
  longlong lVar8;
  longlong lVar9;
  uint uVar10;
  int iVar11;
  ulonglong *puVar12;
  ulonglong uVar13;
  undefined8 uStackX_20;
  undefined4 uStack_108;
  undefined4 uStack_104;
  longlong lStack_100;
  undefined8 uStack_f8;
  undefined8 uStack_f0;
  longlong lStack_e8;
  undefined8 uStack_e0;
  undefined8 uStack_d8;
  longlong lStack_d0;
  longlong lStack_c8;
  longlong lStack_c0;
  longlong lStack_b8;
  undefined8 uStack_b0;
  undefined8 uStack_a8;
  longlong lStack_a0;
  undefined8 uStack_98;
  undefined8 uStack_90;
  undefined4 uStack_88;
  undefined4 uStack_84;
  longlong lStack_80;
  undefined8 uStack_78;
  undefined8 uStack_70;
  longlong lStack_68;
  undefined8 uStack_60;
  undefined8 uStack_58;
  longlong *plStack_50;
  longlong *plStack_48;
  
                    /* 0x179e00  256  dbg_load_exceptions */
  puVar4 = (undefined8 *)FUN_1001746a0(*(undefined8 *)(lRam0000000101fddb40 + 0x668),&uStackX_20);
  lStack_c0 = 0;
  lStack_b8 = 0;
  uStack_b0 = 0;
  lVar5 = netnode_qgetblob(*puVar4,&lStack_c0,1,0,0x45);
  if (lVar5 < 1) {
    uVar6 = 0;
  }
  else {
    if (*param_1 != 0) {
      uVar13 = param_1[1];
      if (uVar13 != 0) {
        lVar5 = 0;
        do {
          lVar9 = *param_1 + lVar5;
          if (*(longlong *)(lVar9 + 0x20) != 0) {
            *(undefined8 *)(lVar9 + 0x28) = 0;
            func_0x0001003afc60();
            *(undefined8 *)(lVar9 + 0x20) = 0;
            *(undefined8 *)(lVar9 + 0x30) = 0;
          }
          if (*(longlong *)(lVar9 + 8) != 0) {
            *(undefined8 *)(lVar9 + 0x10) = 0;
            func_0x0001003afc60();
            *(undefined8 *)(lVar9 + 8) = 0;
            *(undefined8 *)(lVar9 + 0x18) = 0;
          }
          lVar5 = lVar5 + 0x38;
          uVar13 = uVar13 - 1;
        } while (uVar13 != 0);
      }
      param_1[1] = 0;
      func_0x0001003afc60(*param_1);
      *param_1 = 0;
      param_1[2] = 0;
    }
    puVar12 = param_1 + 1;
    lStack_d0 = lStack_c0;
    lStack_c8 = lStack_b8 + lStack_c0;
    uVar1 = unpack_dd(&lStack_d0);
    uVar10 = uVar1;
    if ((int)uVar1 < 0) {
      uVar10 = uVar1 & 0x7fffffff;
    }
    iVar11 = uVar10 - 1;
    if (-1 < iVar11) {
      plStack_50 = &lStack_100;
      plStack_48 = &lStack_e8;
      do {
        uVar2 = unpack_dd(&lStack_d0,lStack_c8);
        uVar3 = unpack_dd(&lStack_d0,lStack_c8);
        lVar5 = unpack_ds(&lStack_d0,lStack_c8,0);
        lStack_100 = 0;
        uStack_f8 = 0;
        uStack_f0 = 0;
        uStack_108 = uVar2;
        uStack_104 = uVar3;
        if (lVar5 != 0) {
          uVar6 = func_0x0001015f0e20(lVar5);
          FUN_10002b4d0(&lStack_100,lVar5,uVar6);
        }
        lStack_e8 = 0;
        uStack_e0 = 0;
        uStack_d8 = 0;
        FUN_10002b4d0(&lStack_e8,&UNK_10198f3cf,0);
        lVar9 = lStack_100;
        uVar3 = uStack_104;
        uVar2 = uStack_108;
        puVar7 = (undefined4 *)*param_1;
        if ((&uStack_108 < puVar7) || (puVar7 + param_1[2] * 0xe <= &uStack_108)) {
          if (param_1[2] < *puVar12 + 1) {
            puVar7 = (undefined4 *)qvector_reserve(param_1,puVar7);
            *param_1 = (ulonglong)puVar7;
          }
          puVar7 = puVar7 + *puVar12 * 0xe;
          *puVar7 = uStack_108;
          puVar7[1] = uStack_104;
          *(longlong *)(puVar7 + 2) = lStack_100;
          lStack_100 = 0;
          *(undefined8 *)(puVar7 + 4) = uStack_f8;
          uStack_f8 = 0;
          *(undefined8 *)(puVar7 + 6) = uStack_f0;
          uStack_f0 = 0;
          *(longlong *)(puVar7 + 8) = lStack_e8;
          lStack_e8 = 0;
          *(undefined8 *)(puVar7 + 10) = uStack_e0;
          uStack_e0 = 0;
          *(undefined8 *)(puVar7 + 0xc) = uStack_d8;
          uStack_d8 = 0;
        }
        else {
          uStack_88 = uStack_108;
          uStack_84 = uStack_104;
          lStack_80 = lStack_100;
          lStack_100 = 0;
          uStackX_20 = uStack_f8;
          uStack_78 = uStack_f8;
          uStack_f8 = 0;
          uStack_a8 = uStack_f0;
          uStack_70 = uStack_f0;
          uStack_f0 = 0;
          lStack_a0 = lStack_e8;
          lStack_68 = lStack_e8;
          lStack_e8 = 0;
          uStack_98 = uStack_e0;
          uStack_60 = uStack_e0;
          uStack_e0 = 0;
          uStack_90 = uStack_d8;
          uStack_58 = uStack_d8;
          uStack_d8 = 0;
          if (param_1[2] < *puVar12 + 1) {
            puVar7 = (undefined4 *)qvector_reserve(param_1,puVar7);
            *param_1 = (ulonglong)puVar7;
          }
          uVar13 = *puVar12;
          puVar7[uVar13 * 0xe] = uVar2;
          puVar7[uVar13 * 0xe + 1] = uVar3;
          *(longlong *)(puVar7 + uVar13 * 0xe + 2) = lVar9;
          *(undefined8 *)(puVar7 + uVar13 * 0xe + 4) = uStackX_20;
          *(undefined8 *)(puVar7 + uVar13 * 0xe + 6) = uStack_a8;
          *(longlong *)(puVar7 + uVar13 * 0xe + 8) = lStack_a0;
          *(undefined8 *)(puVar7 + uVar13 * 0xe + 10) = uStack_98;
          *(undefined8 *)(puVar7 + uVar13 * 0xe + 0xc) = uStack_90;
        }
        *puVar12 = *puVar12 + 1;
        if (lStack_e8 != 0) {
          uStack_e0 = 0;
          func_0x0001003afc60();
          lStack_e8 = 0;
          uStack_d8 = 0;
        }
        if (lStack_100 != 0) {
          uStack_f8 = 0;
          func_0x0001003afc60();
        }
        func_0x0001003afc60(lVar5);
        if ((int)uVar1 < 0) {
          lVar5 = unpack_ds(&lStack_d0,lStack_c8);
          lVar9 = *puVar12 * 0x38 + *param_1;
          if ((lVar5 == 0) || (lVar8 = func_0x0001015f0e20(lVar5), lVar8 == 0)) {
            *(undefined8 *)(lVar9 + -0x10) = 0;
          }
          else {
            FUN_10002b4d0(lVar9 + -0x18,lVar5);
          }
          func_0x0001003afc60(lVar5);
        }
        iVar11 = iVar11 + -1;
      } while (-1 < iVar11);
    }
    uVar6 = 1;
  }
  if (lStack_c0 != 0) {
    lStack_b8 = 0;
    func_0x0001003afc60();
  }
  return uVar6;
}

