// requested: register_custom_data_format
// resolved: register_custom_data_format @ 1000a9a40


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int register_custom_data_format(longlong param_1)

{
  int iVar1;
  
                    /* 0xa9a40  1543  register_custom_data_format */
  if (*(longlong *)(param_1 + 0x40) != 0) {
    iVar1 = FUN_1000a8720(*(longlong *)(lRam0000000101fddb40 + 0x5f0) + 0x50,param_1,0);
    if (iVar1 != -1) {
      if (*(longlong *)(param_1 + 0x20) != 0) {
        (*_callui)(0x5e,iVar1,1);
      }
      return iVar1;
    }
  }
  return -1;
}

