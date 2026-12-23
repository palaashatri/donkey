// requested: vcred_write
// resolved: vcred_write @ 100374890


ulonglong vcred_write(longlong param_1,longlong param_2)

{
  byte bVar1;
  longlong *plVar2;
  longlong lVar3;
  ulonglong uVar4;
  undefined *puVar5;
  undefined *puVar6;
  undefined *puVar7;
  undefined *puVar8;
  bool bVar9;
  longlong alStack_88 [3];
  undefined *puStack_70;
  longlong lStack_68;
  undefined8 uStack_60;
  undefined *puStack_58;
  longlong lStack_50;
  undefined8 uStack_48;
  undefined *puStack_40;
  longlong lStack_38;
  undefined8 uStack_30;
  
  uVar4 = *(ulonglong *)(param_1 + 0x30);
  if ((uVar4 < 2) || (*(ulonglong *)(param_1 + 0x10) < 2)) {
    if (param_2 != 0) {
      puVar6 = &UNK_1019c23e0;
      if (uVar4 < 2) {
        puVar6 = &UNK_1019c23c8;
      }
      lVar3 = func_0x0001015f0e20(puVar6);
      if (lVar3 == 0) {
        *(undefined8 *)(param_2 + 8) = 0;
        uVar4 = 0;
      }
      else {
        uVar4 = FUN_10002b4d0(param_2,puVar6,lVar3);
      }
    }
    return uVar4 & 0xffffffffffffff00;
  }
  puStack_40 = (undefined *)0x0;
  lStack_38 = 0;
  uStack_30 = 0;
  FUN_100372ea0(param_1 + 8,alStack_88 + 9,1);
  puVar6 = &UNK_10198c24b;
  puVar8 = &UNK_10198c24b;
  if (lStack_38 != 0) {
    puVar8 = puStack_40;
  }
  reg_str_set(&UNK_10199e280,&UNK_1019c2158,puVar8);
  puStack_58 = (undefined *)0x0;
  lStack_50 = 0;
  uStack_48 = 0;
  FUN_100373610(param_1,alStack_88 + 6);
  puVar8 = puStack_58;
  bVar9 = lStack_50 != 0;
  puVar5 = &UNK_10198c24b;
  if (lStack_50 != 0) {
    puVar5 = puStack_58;
  }
  puVar7 = &UNK_10198c24b;
  if (*(longlong *)(param_1 + 0xb8) != 0) {
    puVar7 = *(undefined **)(param_1 + 0xb0);
  }
  reg_str_set(&UNK_1019c23a0,puVar5,puVar7);
  puVar5 = &UNK_10198c24b;
  if (bVar9) {
    puVar5 = puVar8;
  }
  reg_int_op(&UNK_1019c23b0,1,(*(uint *)(param_1 + 0xa8) & 0x400) != 0,puVar5);
  if (1 < *(ulonglong *)(param_1 + 0x60)) {
    puStack_70 = (undefined *)0x0;
    lStack_68 = 0;
    uStack_60 = 0;
    FUN_100372ea0(param_1 + 0x58,alStack_88 + 3,1);
    puVar5 = puStack_70;
    puVar7 = &UNK_10198c24b;
    if (bVar9) {
      puVar7 = puVar8;
    }
    puVar8 = &UNK_10198c24b;
    if (lStack_68 != 0) {
      puVar8 = puStack_70;
    }
    reg_str_set(&UNK_1019c23bc,puVar7,puVar8);
    if (puVar5 != (undefined *)0x0) {
      qfree(puVar5);
    }
  }
  plVar2 = (longlong *)FUN_1003752d0();
  puStack_70 = (undefined *)0x0;
  lStack_68 = 0;
  uStack_60 = 0;
  FUN_100372ea0(param_1 + 8,alStack_88 + 3,0);
  puVar8 = puStack_70;
  bVar1 = 1;
  if (1 < *(ulonglong *)(param_1 + 0x48)) {
    alStack_88[0] = 0;
    alStack_88[1] = 0;
    alStack_88[2] = 0;
    FUN_1000497a0(alStack_88,*(undefined8 *)(param_1 + 0x40));
    puVar5 = &UNK_10198c24b;
    if (lStack_68 != 0) {
      puVar5 = puVar8;
    }
    puVar7 = &UNK_10198c24b;
    if (*(longlong *)(param_1 + 0x30) != 0) {
      puVar7 = *(undefined **)(param_1 + 0x28);
    }
    bVar1 = (**(code **)(*plVar2 + 0x10))(plVar2,puVar7,puVar5,&UNK_1019c2140,alStack_88,param_2);
    if (alStack_88[0] != 0) {
      alStack_88[1] = 0;
      qfree();
    }
    if (bVar1 == 0) goto code_r0x000100372e0b;
  }
  if (1 < *(ulonglong *)(param_1 + 0x98)) {
    alStack_88[0] = 0;
    alStack_88[1] = 0;
    alStack_88[2] = 0;
    FUN_1000497a0(alStack_88,*(undefined8 *)(param_1 + 0x90));
    puVar5 = &UNK_10198c24b;
    if (lStack_68 != 0) {
      puVar5 = puVar8;
    }
    if (*(longlong *)(param_1 + 0x30) != 0) {
      puVar6 = *(undefined **)(param_1 + 0x28);
    }
    bVar1 = (**(code **)(*plVar2 + 0x10))(plVar2,puVar6,puVar5,&UNK_1019c21f0,alStack_88,param_2);
    if (alStack_88[0] != 0) {
      alStack_88[1] = 0;
      qfree();
    }
  }
code_r0x000100372e0b:
  if (puVar8 != (undefined *)0x0) {
    qfree(puVar8);
  }
  if (puStack_58 != (undefined *)0x0) {
    qfree();
  }
  if (puStack_40 != (undefined *)0x0) {
    qfree();
  }
  return (ulonglong)bVar1;
}

