// requested: is_c_keyword
// resolved: is_c_keyword @ 10035c410


uint is_c_keyword(undefined8 param_1)

{
  uint in_EAX;
  uint uVar1;
  undefined8 *puVar2;
  
                    /* 0x35c410  980  is_c_keyword */
  puVar2 = (undefined8 *)&UNK_1019c0ba0;
  uVar1 = 0;
  do {
    if (uVar1 != 0x26) {
      in_EAX = func_0x0001015f0e32(*puVar2,param_1);
      if (in_EAX == 0) {
        return 1;
      }
    }
    uVar1 = uVar1 + 1;
    puVar2 = puVar2 + 1;
  } while (uVar1 < 0x84);
  return in_EAX & 0xffffff00;
}

