// requested: qalloc
// resolved: qalloc @ 1003afb40


longlong qalloc(longlong param_1)

{
  undefined4 *puVar1;
  longlong lVar2;
  
                    /* 0x3afb40  1335  qalloc */
  if (param_1 == 0) {
    return 0;
  }
  if (param_1 < 1) {
    puVar1 = (undefined4 *)_errno();
    *puVar1 = 0xc;
  }
  else {
    lVar2 = malloc();
    if (lVar2 != 0) {
      return lVar2;
    }
  }
  func_0x0001003b4090(1);
  return 0;
}

