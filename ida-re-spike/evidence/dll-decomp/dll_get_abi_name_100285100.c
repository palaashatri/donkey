// requested: get_abi_name
// resolved: get_abi_name @ 100285100


longlong get_abi_name(undefined8 *param_1)

{
  longlong lVar1;
  longlong lVar2;
  
                    /* 0x285100  527  get_abi_name */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x688);
  if ((param_1 != (undefined8 *)0x0) && (param_1 != (undefined8 *)(lVar1 + 0x30))) {
    lVar2 = *(longlong *)(lVar1 + 0x38) + -1;
    if (*(longlong *)(lVar1 + 0x38) == 0) {
      lVar2 = 0;
    }
    if (lVar2 == 0) {
      param_1[1] = 0;
    }
    else {
      FUN_10002b4d0(param_1,*(undefined8 *)(lVar1 + 0x30));
    }
  }
  lVar2 = *(longlong *)(lVar1 + 0x38) + -1;
  if (*(longlong *)(lVar1 + 0x38) == 0) {
    lVar2 = 0;
  }
  return lVar2;
}

