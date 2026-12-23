// requested: update_func
// resolved: update_func @ 100224580


ulonglong update_func(undefined8 param_1)

{
  ulonglong uVar1;
  
                    /* 0x224580  1838  update_func */
  uVar1 = FUN_10013bc90(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x588,param_1);
  if ((char)uVar1 != '\0') {
    FUN_10013af10(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x588,param_1);
    FUN_10006c370(0x21,param_1);
    FUN_10013bc10(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x588,param_1);
    uVar1 = uVar1 & 0xff;
  }
  return uVar1;
}

