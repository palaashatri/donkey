// requested: get_func_bitness
// resolved: get_func_bitness @ 100223d20


undefined1 get_func_bitness(undefined8 *param_1)

{
  longlong lVar1;
  
                    /* 0x223d20  633  get_func_bitness */
  if (param_1 != (undefined8 *)0x0) {
    lVar1 = FUN_10013ab00(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x538,*param_1);
    if (lVar1 != 0) {
      return *(undefined1 *)(lVar1 + 0x2b);
    }
  }
  return 0;
}

