// requested: is_numop
// resolved: is_numop @ 10007d4c0


ulonglong is_numop(ulonglong param_1,byte param_2)

{
  ulonglong in_RAX;
  byte bVar1;
  ulonglong uVar2;
  uint uVar3;
  
  param_2 = param_2 & 0xf;
  if (param_2 == 0xf) {
    uVar3 = 0;
    do {
      bVar1 = ((1 < uVar3) + '\x05' + (char)uVar3) * '\x04';
      uVar2 = 0xfL << (bVar1 & 0x3f) & param_1;
      if (((uVar2 == 2L << (bVar1 & 0x3f)) || (uVar2 == 7L << (bVar1 & 0x3f))) ||
         ((uVar2 == 6L << (bVar1 & 0x3f) || (in_RAX = 1L << (bVar1 & 0x3f), uVar2 == in_RAX)))) {
        return 1;
      }
      uVar3 = uVar3 + 1;
    } while ((int)uVar3 < 8);
  }
  else if ((param_2 < 8) &&
          ((((bVar1 = ((1 < param_2) + '\x05' + param_2) * '\x04',
             in_RAX = 0xfL << (bVar1 & 0x3f) & param_1, in_RAX == 2L << (bVar1 & 0x3f) ||
             (bVar1 = ((1 < param_2) + '\x05' + param_2) * '\x04',
             in_RAX = 0xfL << (bVar1 & 0x3f) & param_1, in_RAX == 7L << (bVar1 & 0x3f))) ||
            (bVar1 = ((1 < param_2) + '\x05' + param_2) * '\x04',
            in_RAX = 0xfL << (bVar1 & 0x3f) & param_1, in_RAX == 6L << (bVar1 & 0x3f))) ||
           (bVar1 = ((1 < param_2) + '\x05' + param_2) * '\x04',
           (0xfL << (bVar1 & 0x3f) & param_1) == 1L << (bVar1 & 0x3f))))) {
    return CONCAT71((int7)(in_RAX >> 8),1);
  }
  return in_RAX & 0xffffffffffffff00;
}

