// requested: pack_idcobj_to_idb
// resolved: pack_idcobj_to_idb @ 100244d10


undefined8 pack_idcobj_to_idb(undefined8 param_1,undefined8 param_2,undefined8 param_3,uint param_4)

{
  int iVar1;
  undefined8 uVar2;
  undefined *puStack_58;
  undefined8 uStack_50;
  undefined1 uStack_48;
  undefined *puStack_40;
  undefined8 uStack_38;
  undefined8 uStack_30;
  undefined **ppuStack_28;
  uint uStack_20;
  undefined8 uStack_18;
  undefined4 uStack_10;
  
                    /* 0x244d10  1265  pack_idcobj_to_idb */
  uStack_48 = 0;
  puStack_58 = &UNK_1019b0fa8;
  uStack_38 = 0;
  uStack_30 = 0;
  ppuStack_28 = &puStack_58;
  uStack_20 = param_4 | 1;
  uStack_18 = uRam0000000101fddb40;
  uStack_10 = 0;
  puStack_40 = &UNK_1019b0f80;
  uStack_50 = param_3;
  iVar1 = FUN_10023fcf0(&puStack_40,param_1,param_2,param_3,0);
  if (iVar1 == 0) {
    return 0;
  }
  uVar2 = func_0x0001003b4090(uStack_10);
  return uVar2;
}

