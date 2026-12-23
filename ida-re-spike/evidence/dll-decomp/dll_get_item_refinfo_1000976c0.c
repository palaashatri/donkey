// requested: get_item_refinfo
// resolved: get_item_refinfo @ 1000976c0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void get_item_refinfo(undefined4 *param_1,undefined8 param_2,undefined4 param_3)

{
  undefined8 uVar1;
  char cVar2;
  uint uVar3;
  ulonglong uVar4;
  undefined8 uVar5;
  undefined1 auStack_a8 [32];
  undefined8 uStack_88;
  ulonglong uStack_80;
  undefined1 uStack_78;
  undefined *puStack_68;
  undefined8 uStack_60;
  undefined4 uStack_58;
  undefined4 uStack_54;
  undefined4 uStack_50;
  undefined4 uStack_4c;
  undefined8 uStack_48;
  undefined8 uStack_40;
  char cStack_38;
  ulonglong uStack_30;
  
                    /* 0x976c0  671  get_item_refinfo */
  uStack_30 = _DAT_101fb7140 ^ (ulonglong)auStack_a8;
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  uVar4 = FUN_10006d8f0(uVar1,param_2,0);
  if ((uVar4 >> 10 & 1) != 0) {
    cVar2 = is_off(uVar4,param_3);
    if (cVar2 != '\0') {
      FUN_1000c2e30(uVar1,param_1,param_2,param_3);
      goto code_r0x0001000977b3;
    }
  }
  puStack_68 = &UNK_101993d40;
  cStack_38 = '\0';
  uStack_60 = uVar1;
  uVar3 = FUN_10006d8f0(uVar1,param_2,4);
  uVar5 = param_2;
  if ((uVar3 & 0x600) == 0x200) {
    uVar5 = FUN_100075170(uVar1,param_2);
  }
  uStack_78 = 1;
  uStack_88 = param_2;
  uStack_80 = uVar4;
  FUN_100096e80(uVar1,&puStack_68,uVar5,param_3);
  if (cStack_38 != '\0') {
    *param_1 = uStack_58;
    param_1[1] = uStack_54;
    param_1[2] = uStack_50;
    param_1[3] = uStack_4c;
    *(undefined8 *)(param_1 + 4) = uStack_48;
    *(undefined8 *)(param_1 + 6) = uStack_40;
  }
code_r0x0001000977b3:
  FUN_1015efaf0(uStack_30 ^ (ulonglong)auStack_a8);
  return;
}

