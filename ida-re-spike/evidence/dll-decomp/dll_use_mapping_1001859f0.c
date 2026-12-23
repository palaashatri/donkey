// requested: use_mapping
// resolved: use_mapping @ 1001859f0


longlong use_mapping(longlong param_1)

{
  longlong *plVar1;
  
                    /* 0x1859f0  1843  use_mapping */
  plVar1 = (longlong *)FUN_10013ab00(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x7e0,param_1);
  if (plVar1 == (longlong *)0x0) {
    return param_1;
  }
  return (plVar1[2] - *plVar1) + param_1;
}

