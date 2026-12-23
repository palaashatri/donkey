// requested: is_spec_ea
// resolved: is_spec_ea @ 1000846e0


undefined8 is_spec_ea(undefined8 param_1)

{
  char cVar1;
  longlong lVar2;
  
                    /* 0x846e0  1026  is_spec_ea */
  lVar2 = FUN_10013ab00(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x538,param_1);
  if (lVar2 == 0) {
    cVar1 = '\b';
  }
  else {
    cVar1 = *(char *)(lVar2 + 0xb8);
  }
  if ((((cVar1 == '\x01') || (cVar1 == '\x06')) || (cVar1 == '\n')) || (cVar1 == '\v')) {
    return 1;
  }
  return 0;
}

