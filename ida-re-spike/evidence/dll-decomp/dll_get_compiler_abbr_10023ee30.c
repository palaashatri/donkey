// requested: get_compiler_abbr
// resolved: get_compiler_abbr @ 10023ee30


undefined * get_compiler_abbr(byte param_1)

{
  byte *pbVar1;
  uint uVar2;
  
                    /* 0x23ee30  543  get_compiler_abbr */
  uVar2 = 0;
  pbVar1 = &UNK_1019b0190;
  do {
    if (*pbVar1 == (param_1 & 0xf)) {
      if ((longlong)(int)uVar2 * 0x18 == -0x1019b0190) {
        return &UNK_10198c268;
      }
      return *(undefined **)(&UNK_1019b0198 + (longlong)(int)uVar2 * 0x18);
    }
    uVar2 = uVar2 + 1;
    pbVar1 = pbVar1 + 0x18;
  } while (uVar2 < 7);
  return &UNK_10198c268;
}

