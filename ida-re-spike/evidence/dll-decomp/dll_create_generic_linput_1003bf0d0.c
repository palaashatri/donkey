// requested: create_generic_linput
// resolved: create_generic_linput @ 1003bf0d0


undefined4 * create_generic_linput(longlong *param_1)

{
  undefined4 *puVar1;
  
                    /* 0x3bf0d0  222  create_generic_linput */
  if (param_1 != (longlong *)0x0) {
    if ((-1 < param_1[1]) && (-1 < (int)param_1[2])) {
      puVar1 = (undefined4 *)FUN_1015ef998(0x38);
      if (puVar1 == (undefined4 *)0x0) {
        puVar1 = (undefined4 *)0x0;
      }
      else {
        *puVar1 = 4;
      }
      *(longlong **)(puVar1 + 2) = param_1;
      FUN_1003be200(puVar1);
      return puVar1;
    }
    (**(code **)(*param_1 + 8))(param_1,1);
  }
  return (undefined4 *)0x0;
}

