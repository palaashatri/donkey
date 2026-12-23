// requested: register_custom_data_type
// resolved: register_custom_data_type @ 1000a9ab0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

ulonglong register_custom_data_type(longlong param_1)

{
  ulonglong uVar1;
  
                    /* 0xa9ab0  1544  register_custom_data_type */
  uVar1 = FUN_1000a8a10(*(undefined8 *)(lRam0000000101fddb40 + 0x5f0),param_1,0);
  if ((int)uVar1 == -1) {
    return uVar1;
  }
  if ((*(longlong *)(param_1 + 0x20) != 0) && (*(longlong *)(param_1 + 0x30) != 0)) {
    (*_callui)(0x5d,uVar1 & 0xffffffff,1);
  }
  return uVar1 & 0xffffffff;
}

