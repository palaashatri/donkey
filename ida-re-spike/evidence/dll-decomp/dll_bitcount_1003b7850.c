// requested: bitcount
// resolved: bitcount @ 1003b7850


ulonglong bitcount(ulonglong param_1)

{
  ulonglong uVar1;
  
                    /* 0x3b7850  96  bitcount */
  param_1 = param_1 - (param_1 >> 1 & 0x5555555555555555);
  uVar1 = (param_1 & 0x3333333333333333) + (param_1 >> 2 & 0x3333333333333333);
  return ((uVar1 >> 4) + uVar1 & 0xf0f0f0f0f0f0f0f) * 0x101010101010101 >> 0x38;
}

