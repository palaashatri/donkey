// requested: create_bytearray_linput
// resolved: create_bytearray_linput @ 1003befc0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 * create_bytearray_linput(undefined8 param_1,longlong param_2)

{
  undefined8 *puVar1;
  undefined4 *puVar2;
  
                    /* 0x3befc0  215  create_bytearray_linput */
  puVar1 = (undefined8 *)FUN_1015ef998(0x20);
  if (puVar1 != (undefined8 *)0x0) {
    puVar1[3] = param_1;
    *puVar1 = &UNK_1019c8608;
    puVar1[1] = param_2;
    *(undefined4 *)(puVar1 + 2) = 0;
    if (puVar1 != (undefined8 *)0x0) {
      if ((-1 < param_2) && (-1 < *(int *)(puVar1 + 2))) {
        puVar2 = (undefined4 *)FUN_1015ef998(0x38);
        if (puVar2 == (undefined4 *)0x0) {
          puRam0000000000000008 = puVar1;
          FUN_1003be200(0);
          return (undefined4 *)0x0;
        }
        *puVar2 = 4;
        *(undefined8 **)(puVar2 + 2) = puVar1;
        FUN_1003be200(puVar2);
        return puVar2;
      }
      if (_UNK_1019c8610 == FUN_1003be030) {
        *puVar1 = &UNK_1019b2190;
        func_0x0001015ef9d4(puVar1,0x20);
        return (undefined4 *)0x0;
      }
      (*_UNK_1019c8610)(puVar1,1);
    }
  }
  return (undefined4 *)0x0;
}

