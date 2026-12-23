// requested: get_item_flag
// resolved: get_item_flag @ 1000975e0


undefined8
get_item_flag(undefined8 param_1,undefined4 param_2,undefined8 param_3,undefined1 param_4)

{
  undefined8 uVar1;
  char cVar2;
  undefined8 uVar3;
  undefined *puStack_38;
  undefined8 uStack_30;
  undefined8 uStack_28;
  
                    /* 0x975e0  670  get_item_flag */
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  uVar3 = FUN_10006d8f0(uVar1,param_3,0);
  puStack_38 = &UNK_101993d30;
  uStack_28 = 0;
  uStack_30 = uVar1;
  cVar2 = FUN_100096e80(uVar1,&puStack_38,param_1,param_2,param_3,uVar3,param_4);
  if (cVar2 == '\0') {
    if (((uint)uVar3 & 0x600) == 0x200) {
      uVar3 = FUN_100075170(uVar1,param_3);
      uVar3 = FUN_10006d8f0(uVar1,uVar3,0);
    }
    uStack_28 = uVar3;
  }
  return uStack_28;
}

