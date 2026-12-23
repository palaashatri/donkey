// requested: segtype
// resolved: segtype @ 100084810


undefined1 segtype(undefined8 param_1)

{
  longlong lVar1;
  
                    /* 0x84810  1593  segtype */
  lVar1 = FUN_10013ab00(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x538,param_1);
  if (lVar1 == 0) {
    return 8;
  }
  return *(undefined1 *)(lVar1 + 0xb8);
}

