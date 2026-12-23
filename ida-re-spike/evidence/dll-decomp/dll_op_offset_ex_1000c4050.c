// requested: op_offset_ex
// resolved: op_offset_ex @ 1000c4050


ulonglong op_offset_ex(ulonglong param_1,int param_2,undefined8 *param_3)

{
  undefined8 *puVar1;
  undefined8 uVar2;
  undefined8 *puVar3;
  uint uVar4;
  bool bVar5;
  char cVar6;
  char cVar7;
  ulonglong uVar8;
  undefined8 uVar9;
  ulonglong uVar10;
  undefined8 *puVar11;
  ulonglong uStack_78;
  ulonglong uStack_70;
  undefined8 *puStack_68;
  ulonglong uStack_60;
  ulonglong uStack_58;
  ulonglong uStack_50;
  undefined8 *puStack_48;
  ulonglong uStack_40;
  ulonglong uStack_38;
  uint uStack_30;
  
                    /* 0xc4050  1250  op_offset_ex */
  puVar3 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  if (param_2 < 0) {
    return 0;
  }
  if (param_3 == (undefined8 *)0x0) {
    return 0;
  }
  if ((((*(uint *)(param_3 + 3) & 0x10) == 0) && ((*(uint *)(param_3 + 3) >> 0xc & 1) == 0)) &&
     (param_3[1] == -1)) {
    return 0;
  }
  uVar8 = FUN_10006d8f0(puVar3,param_1,0);
  if (((uint)uVar8 & 0x600) == 0x400) {
    uVar10 = uVar8 & 0xf0000000;
    if (uVar10 < 0x90000001) {
      if (uVar10 == 0x90000000) {
        return 0;
      }
      if (uVar10 == 0x50000000) {
        return 0;
      }
      if (uVar10 == 0x60000000) {
        return 0;
      }
      if (uVar10 == 0x80000000) {
        return 0;
      }
    }
    else if (((uVar10 - 0xa0000000 & 0xffffffffcfffffff) == 0) && (uVar10 != 0xc0000000)) {
      return 0;
    }
  }
  cVar6 = is_off(uVar8,param_2);
  if ((cVar6 == '\0') &&
     (cVar7 = FUN_100077630(puVar3,param_1,0x55555505500000,param_2), cVar7 == '\0')) {
    return 0;
  }
  puStack_68 = (undefined8 *)*param_3;
  uStack_60 = param_3[1];
  uStack_78 = param_3[2];
  uStack_70 = param_3[3];
  uVar4 = (uint)uStack_70;
  if (puStack_68 != (undefined8 *)0xffffffffffffffff) {
    puStack_68 = (undefined8 *)((ulonglong)puStack_68 & *(ulonglong *)(puVar3[3] + 0x10));
  }
  puVar1 = puStack_68;
  if (((uStack_70 & 0x10) == 0) && ((uVar4 >> 0xc & 1) == 0)) {
    uStack_60 = uStack_60 & *(ulonglong *)(puVar3[3] + 0x10);
  }
  uVar10 = uStack_60;
  uStack_58 = uStack_78;
  uStack_50 = uStack_70;
  if ((cVar6 == '\0') ||
     ((((cVar7 = FUN_1000c2e30(puVar3,&puStack_48,param_1,param_2), cVar7 != '\0' &&
        (uStack_30 == uVar4)) && (uStack_40 == uVar10)) &&
      ((puStack_48 == puVar1 && (uStack_38 == uStack_78)))))) {
    bVar5 = false;
    if (cVar6 != '\0') {
      return 1;
    }
  }
  else {
    bVar5 = true;
  }
  cVar6 = FUN_1000c37e0(puVar3,param_1,param_2,&puStack_68);
  if (cVar6 == '\0') {
    uVar8 = FUN_100067560(puVar3);
    return uVar8 ^ 1;
  }
  FUN_10006c370(0x11,param_1,param_2);
  if ((bVar5) && (((uint)uVar8 & 0x600) == 0x400)) {
    puStack_68 = (undefined8 *)0x0;
    uStack_60 = 0;
    uStack_58 = 0;
    uStack_70 = param_1 + 1;
    uStack_78 = param_1;
    FUN_1000af170(puVar3,&uStack_78,FUN_1000c1d10,&puStack_68);
    puVar1 = puStack_68 + uStack_60;
    for (puVar11 = puStack_68; puVar11 != puVar1; puVar11 = puVar11 + 1) {
      uVar2 = *puVar11;
      uVar9 = FUN_10006d8f0(puVar3,uVar2,0);
      if ((((uint)uVar9 & 0x600) == 0x600) && (cVar6 = is_off(uVar9,0xf), cVar6 != '\0')) {
        FUN_1000c1e80(*puVar3,uVar2,FUN_1000c34f0,0);
      }
    }
    if (puStack_68 != (undefined8 *)0x0) {
      uStack_60 = 0;
      func_0x0001003afc60(puStack_68);
    }
  }
  FUN_1000edaf0(puVar3,param_1,param_1 + 1,0x28);
  return 1;
}

