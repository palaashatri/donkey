// requested: create_func_table
// resolved: create_func_table @ 1001481d0


undefined8 create_func_table(undefined8 param_1,uint *param_2)

{
  undefined8 uVar1;
  uint uVar2;
  int iVar3;
  undefined *puVar4;
  undefined *puStack_48;
  longlong lStack_40;
  undefined8 uStack_38;
  undefined *puStack_30;
  undefined8 uStack_28;
  undefined8 uStack_20;
  undefined4 uStack_18;
  
                    /* 0x1481d0  221  create_func_table */
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  if (((*param_2 & 0x84000) == 0x4000) || ((*param_2 & 0x400180) != 0)) {
    return 0;
  }
  FUN_100143270(uVar1,param_1);
  uStack_28 = 0xffffffffffffffff;
  puStack_30 = &UNK_10199ce40;
  uStack_18 = 0x11;
  uStack_20 = uVar1;
  FUN_100144d50(uVar1,param_1,param_2,&puStack_30,1);
  uVar2 = FUN_10006d8f0(uVar1,*(undefined8 *)(param_2 + 2),4);
  if (((uVar2 & 0xc000) != 0x4000) ||
     (iVar3 = FUN_100145a70(*(undefined8 *)(param_2 + 2),param_1), iVar3 != 0)) {
    puStack_48 = (undefined *)0x0;
    lStack_40 = 0;
    uStack_38 = 0;
    FUN_10002cc20(&puStack_48,&UNK_10199ce20,param_1);
    puVar4 = &UNK_10198c24b;
    if (lStack_40 != 0) {
      puVar4 = puStack_48;
    }
    FUN_100094aa0(uVar1,*(undefined8 *)(param_2 + 2),puVar4,0x100);
    if (puStack_48 != (undefined *)0x0) {
      lStack_40 = 0;
      func_0x0001003afc60();
    }
  }
  return 1;
}

