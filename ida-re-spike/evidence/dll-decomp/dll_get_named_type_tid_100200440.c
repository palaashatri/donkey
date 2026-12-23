// requested: get_named_type_tid
// resolved: get_named_type_tid @ 100200440


undefined8 get_named_type_tid(undefined8 param_1)

{
  undefined8 *puVar1;
  undefined8 *puVar2;
  undefined8 uVar3;
  undefined *puVar4;
  undefined1 auStackX_10 [24];
  undefined *puStack_28;
  longlong lStack_20;
  
                    /* 0x200440  701  get_named_type_tid */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  FUN_1001ff3a0(&puStack_28,param_1);
  puVar4 = &UNK_10198c24b;
  if (lStack_20 != 0) {
    puVar4 = puStack_28;
  }
  puVar2 = (undefined8 *)FUN_1003637b0(auStackX_10,*puVar1,puVar4,0,0);
  uVar3 = FUN_100074370(puVar1,*puVar2);
  if (puStack_28 == (undefined *)0x0) {
    return uVar3;
  }
  lStack_20 = 0;
  func_0x0001003afc60();
  return uVar3;
}

