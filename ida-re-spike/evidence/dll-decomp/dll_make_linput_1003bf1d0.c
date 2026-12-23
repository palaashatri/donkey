// requested: make_linput
// resolved: make_linput @ 1003bf1d0


undefined4 * make_linput(longlong param_1)

{
  undefined4 *puVar1;
  
                    /* 0x3bf1d0  1109  make_linput */
  if (param_1 == 0) {
    return (undefined4 *)0x0;
  }
  puVar1 = (undefined4 *)FUN_1015ef998(0x38);
  if (puVar1 == (undefined4 *)0x0) {
    lRam0000000000000008 = param_1;
    return (undefined4 *)0x0;
  }
  *puVar1 = 1;
  *(longlong *)(puVar1 + 2) = param_1;
  return puVar1;
}

