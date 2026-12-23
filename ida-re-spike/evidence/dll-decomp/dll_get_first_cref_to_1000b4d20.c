// requested: get_first_cref_to
// resolved: get_first_cref_to @ 1000b4d20


longlong get_first_cref_to(undefined8 param_1)

{
  undefined8 uVar1;
  longlong lVar2;
  ulonglong uVar3;
  longlong lStack_18;
  undefined1 uStack_10;
  
                    /* 0xb4d20  609  get_first_cref_to */
  lVar2 = lRam0000000101fddb40;
  lStack_18 = -1;
  uStack_10 = 0;
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  uVar3 = FUN_10006d8f0(uVar1,param_1,4);
  if ((uVar3 >> 0x10 & 1) == 0) {
    if ((uVar3 >> 0xc & 1) == 0) {
      return lStack_18;
    }
    FUN_1000b2c10(uVar1,&lStack_18,param_1);
  }
  else {
    uStack_10 = 0x15;
    lStack_18 = FUN_100075170(uVar1,param_1);
  }
  if (lStack_18 == -1) {
    return -1;
  }
  *(undefined1 *)(*(longlong *)(lVar2 + 0x668) + 0x730) = uStack_10;
  return lStack_18;
}

