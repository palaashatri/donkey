// requested: vcred_ask_user
// resolved: vcred_ask_user @ 1003745f0


undefined8 vcred_ask_user(longlong *param_1,undefined8 *param_2,undefined8 *param_3,uint param_4)

{
  longlong *plVar1;
  longlong lVar2;
  longlong lVar3;
  longlong lVar4;
  longlong lVar5;
  longlong lVar6;
  undefined8 uVar7;
  char cVar8;
  int iVar9;
  uint uVar10;
  undefined *puVar11;
  longlong lVar12;
  undefined *puVar13;
  undefined8 uVar14;
  longlong lStack_118;
  longlong lStack_110;
  longlong lStack_108;
  longlong alStack_100 [9];
  ushort auStack_b8 [8];
  undefined *puStack_a8;
  longlong lStack_a0;
  undefined8 uStack_98;
  undefined *puStack_90;
  ulonglong uStack_88;
  undefined8 uStack_80;
  longlong lStack_78;
  longlong lStack_70;
  longlong lStack_68;
  undefined2 uStack_60;
  longlong lStack_58;
  undefined8 uStack_50;
  undefined8 uStack_48;
  longlong lStack_40;
  undefined8 uStack_38;
  undefined8 uStack_30;
  
  lStack_118 = 0;
  lStack_110 = 0;
  lStack_108 = 0;
  alStack_100[0] = 0;
  alStack_100[1] = 0;
  alStack_100[2] = 0;
  alStack_100[3] = 0;
  alStack_100[4] = 0;
  alStack_100[5] = 0;
  alStack_100[6] = 0;
  alStack_100[7] = 0;
  alStack_100[8] = 0;
  uVar14 = 2;
  if ((*(uint *)(param_1 + 0x15) >> 9 & 1) == 0) {
    auStack_b8[0] = 0;
  }
  else {
    auStack_b8[0] = 2;
  }
  if ((*(uint *)(param_1 + 0x15) >> 10 & 1) != 0) {
    auStack_b8[0] = auStack_b8[0] | 1;
  }
  FUN_100372ea0(param_1 + 1,alStack_100,0);
  if ((ulonglong)param_1[9] < 2) {
    (**(code **)(*param_1 + 0x18))(param_1,&lStack_118,0);
  }
  else if (&lStack_118 != param_1 + 8) {
    if (param_1[9] == 1) {
      lStack_110 = 0;
    }
    else {
      FUN_10002b4d0(&lStack_118,param_1[8]);
    }
  }
  FUN_100372ea0(param_1 + 0xb,alStack_100 + 3,0);
  if ((ulonglong)param_1[0x13] < 2) {
    (**(code **)(*param_1 + 0x20))(param_1,alStack_100 + 6,0);
  }
  else if (alStack_100 + 6 != param_1 + 0x12) {
    if (param_1[0x13] == 1) {
      alStack_100[7] = 0;
    }
    else {
      FUN_10002b4d0(alStack_100 + 6,param_1[0x12]);
    }
  }
  iVar9 = FUN_10012a280(&UNK_1019c2200,FUN_100373580,&lStack_118,alStack_100,param_1 + 5,&lStack_118
                        ,auStack_b8,alStack_100 + 3,param_1 + 0xf,alStack_100 + 6);
  if (iVar9 < 1) {
    uVar14 = 0;
  }
  else {
    lStack_78 = 0;
    lStack_70 = 0;
    lStack_68 = 0;
    uStack_60 = 0;
    lStack_58 = 0;
    uStack_50 = 0;
    uStack_48 = 0;
    lStack_40 = 0;
    uStack_38 = 0;
    uStack_30 = 0;
    cVar8 = FUN_100373e90(&lStack_78,alStack_100,0);
    if (cVar8 != '\0') {
      lVar12 = param_1[1];
      lVar2 = param_1[2];
      lVar3 = param_1[3];
      param_1[1] = lStack_78;
      param_1[2] = lStack_70;
      param_1[3] = lStack_68;
      *(undefined2 *)(param_1 + 4) = uStack_60;
      lStack_78 = lVar12;
      lStack_70 = lVar2;
      lStack_68 = lVar3;
    }
    if (lStack_78 != 0) {
      lStack_70 = 0;
      func_0x0001003afc60(lStack_78);
      lStack_78 = 0;
      lStack_68 = 0;
    }
    uStack_60 = 0;
    if (lStack_58 != 0) {
      uStack_50 = 0;
      func_0x0001003afc60();
      lStack_58 = 0;
      uStack_48 = 0;
    }
    if (lStack_40 != 0) {
      uStack_38 = 0;
      func_0x0001003afc60();
      lStack_40 = 0;
      uStack_30 = 0;
    }
    cVar8 = FUN_100373e90(&lStack_78,alStack_100 + 3,0);
    if (cVar8 == '\0') {
      lVar12 = lStack_78;
    }
    else {
      lVar12 = param_1[0xb];
      param_1[0xb] = lStack_78;
      param_1[0xc] = lStack_70;
      param_1[0xd] = lStack_68;
      *(undefined2 *)(param_1 + 0xe) = uStack_60;
    }
    if (lStack_40 != 0) {
      func_0x0001003afc60();
    }
    if (lStack_58 != 0) {
      func_0x0001003afc60();
    }
    if (lVar12 != 0) {
      func_0x0001003afc60(lVar12);
    }
    uVar10 = *(uint *)(param_1 + 0x15) | 0x400;
    if ((auStack_b8[0] & 1) == 0) {
      uVar10 = *(uint *)(param_1 + 0x15) & 0xfffffbff;
    }
    *(uint *)(param_1 + 0x15) = uVar10;
    plVar1 = param_1 + 0x12;
    if (param_2 != (undefined8 *)0x0) {
      lVar12 = *plVar1;
      lVar2 = param_1[0x13];
      lVar3 = param_1[0x14];
      *plVar1 = alStack_100[6];
      param_1[0x13] = alStack_100[7];
      param_1[0x14] = alStack_100[8];
      lVar4 = param_1[8];
      lVar5 = param_1[9];
      lVar6 = param_1[10];
      param_1[8] = lStack_118;
      param_1[9] = lStack_110;
      param_1[10] = lStack_108;
      lStack_118 = lVar4;
      lStack_110 = lVar5;
      lStack_108 = lVar6;
      alStack_100[6] = lVar12;
      alStack_100[7] = lVar2;
      alStack_100[8] = lVar3;
      cVar8 = (**(code **)*param_2)(param_2,param_1);
      lVar12 = param_1[8];
      lVar2 = param_1[9];
      lVar3 = param_1[10];
      param_1[8] = lStack_118;
      param_1[9] = lStack_110;
      param_1[10] = lStack_108;
      lVar4 = *plVar1;
      lVar5 = param_1[0x13];
      lVar6 = param_1[0x14];
      *plVar1 = alStack_100[6];
      param_1[0x13] = alStack_100[7];
      param_1[0x14] = alStack_100[8];
      alStack_100[7] = lVar5;
      alStack_100[6] = lVar4;
      lStack_108 = lVar3;
      alStack_100[8] = lVar6;
      lStack_110 = lVar2;
      lStack_118 = lVar12;
      if (cVar8 == '\0') goto code_r0x0001003724df;
    }
    uVar10 = *(uint *)(param_1 + 0x15) | 0x200;
    if (((byte)auStack_b8[0] & 2) == 0) {
      uVar10 = *(uint *)(param_1 + 0x15) & 0xfffffdff;
    }
    *(uint *)(param_1 + 0x15) = uVar10;
    lVar12 = *plVar1;
    lVar2 = param_1[0x13];
    lVar3 = param_1[0x14];
    *plVar1 = alStack_100[6];
    param_1[0x13] = alStack_100[7];
    param_1[0x14] = alStack_100[8];
    lVar4 = param_1[8];
    lVar5 = param_1[9];
    lVar6 = param_1[10];
    param_1[8] = lStack_118;
    param_1[9] = lStack_110;
    param_1[10] = lStack_108;
    puStack_a8 = (undefined *)0x0;
    lStack_a0 = 0;
    uStack_98 = 0;
    puStack_90 = (undefined *)0x0;
    uStack_88 = 0;
    uStack_80 = 0;
    lStack_118 = lVar4;
    lStack_110 = lVar5;
    lStack_108 = lVar6;
    alStack_100[6] = lVar12;
    alStack_100[7] = lVar2;
    alStack_100[8] = lVar3;
    FUN_1003c1f30(&puStack_90);
    puVar13 = puStack_90;
    puVar11 = &UNK_10198c24b;
    if (uStack_88 != 0) {
      puVar11 = puStack_90;
    }
    iVar9 = func_0x0001015f0e32(puVar11,&UNK_1019c214c);
    if (iVar9 == 0) {
      if (puVar13 != (undefined *)0x0) {
        uStack_88 = 0;
        func_0x0001003afc60(puVar13);
        puStack_90 = (undefined *)0x0;
        uStack_80 = 0;
      }
    }
    else {
      set_registry_name(&UNK_1019c214c);
    }
    uVar14 = 1;
    if ((*(uint *)(param_1 + 0x15) & 0x200) == 0) {
      cVar8 = FUN_100373310(param_1,&puStack_a8);
      reg_delete(&UNK_1019c23f8,0);
    }
    else {
      cVar8 = (**(code **)(*param_1 + 0x28))();
      reg_int_op(&UNK_1019c23f8,1,1,0);
    }
    if (1 < uStack_88) {
      set_registry_name(puStack_90);
    }
    if (puStack_90 != (undefined *)0x0) {
      uStack_88 = 0;
      func_0x0001003afc60();
    }
    if (cVar8 == '\0') {
      if ((param_4 & 1) == 0) {
        puVar13 = &UNK_10198c24b;
        if (lStack_a0 != 0) {
          puVar13 = puStack_a8;
        }
        FUN_10004c210(&UNK_1019c2380,puVar13);
      }
      if (param_3 != (undefined8 *)0x0) {
        puVar13 = (undefined *)*param_3;
        lVar12 = param_3[1];
        uVar7 = param_3[2];
        *param_3 = puStack_a8;
        param_3[1] = lStack_a0;
        param_3[2] = uStack_98;
        puStack_a8 = puVar13;
        lStack_a0 = lVar12;
        uStack_98 = uVar7;
      }
    }
    lVar12 = param_1[0x12];
    lVar2 = param_1[0x13];
    lVar3 = param_1[0x14];
    param_1[0x12] = alStack_100[6];
    param_1[0x13] = alStack_100[7];
    param_1[0x14] = alStack_100[8];
    lVar4 = param_1[8];
    lVar5 = param_1[9];
    lVar6 = param_1[10];
    param_1[8] = lStack_118;
    param_1[9] = lStack_110;
    param_1[10] = lStack_108;
    lStack_118 = lVar4;
    lStack_110 = lVar5;
    lStack_108 = lVar6;
    alStack_100[6] = lVar12;
    alStack_100[7] = lVar2;
    alStack_100[8] = lVar3;
    if (puStack_a8 != (undefined *)0x0) {
      lStack_a0 = 0;
      func_0x0001003afc60(puStack_a8);
      puStack_a8 = (undefined *)0x0;
      uStack_98 = 0;
    }
  }
code_r0x0001003724df:
  if (alStack_100[6] != 0) {
    alStack_100[7] = 0;
    func_0x0001003afc60(alStack_100[6]);
    alStack_100[6] = 0;
    alStack_100[8] = 0;
  }
  if (alStack_100[3] != 0) {
    alStack_100[4] = 0;
    func_0x0001003afc60();
    alStack_100[3] = 0;
    alStack_100[5] = 0;
  }
  if (alStack_100[0] != 0) {
    alStack_100[1] = 0;
    func_0x0001003afc60();
    alStack_100[0] = 0;
    alStack_100[2] = 0;
  }
  if (lStack_118 != 0) {
    lStack_110 = 0;
    func_0x0001003afc60();
  }
  return uVar14;
}

