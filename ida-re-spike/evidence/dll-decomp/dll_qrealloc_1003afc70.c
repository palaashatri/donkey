// requested: qrealloc
// resolved: qrealloc @ 1003afc70


longlong qrealloc(undefined8 param_1,longlong param_2)

{
  undefined4 *puVar1;
  longlong lVar2;
  
                    /* 0x3afc70  1409  qrealloc */
  if (param_2 == 0) {
    free();
    return 0;
  }
  if (param_2 < 1) {
    puVar1 = (undefined4 *)_errno();
    *puVar1 = 0xc;
  }
  else {
    lVar2 = realloc();
    if (lVar2 != 0) {
      return lVar2;
    }
  }
  func_0x0001003b4090(1);
  return 0;
}

