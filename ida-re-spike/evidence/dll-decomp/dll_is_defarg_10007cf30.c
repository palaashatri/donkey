// requested: is_defarg
// resolved: is_defarg @ 10007cf30


ulonglong is_defarg(ulonglong param_1,byte param_2)

{
  uint uVar1;
  ulonglong uVar2;
  
  param_2 = param_2 & 0xf;
  uVar2 = 0;
  if (param_2 == 0xf) {
    uVar2 = 0;
    do {
      if ((param_1 & 0xfL << (((1 < (uint)uVar2) + '\x05' + (char)uVar2) * '\x04' & 0x3fU)) == 0)
      goto code_r0x0001000707ec;
      uVar1 = (uint)uVar2 + 1;
      uVar2 = (ulonglong)uVar1;
    } while ((int)uVar1 < 8);
  }
  else if ((param_2 < 8) &&
          ((param_1 & 0xfL << (((1 < param_2) + '\x05' + param_2) * '\x04' & 0x3f)) == 0)) {
code_r0x0001000707ec:
    return uVar2 & 0xffffffffffffff00;
  }
  return CONCAT71((int7)(uVar2 >> 8),1);
}

