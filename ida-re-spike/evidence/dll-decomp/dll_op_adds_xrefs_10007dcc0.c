// requested: op_adds_xrefs
// resolved: op_adds_xrefs @ 10007dcc0


ulonglong op_adds_xrefs(ulonglong param_1,byte param_2)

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
      in_RAX = 5L << (bVar1 & 0x3f);
      if (((uVar2 == in_RAX) || (in_RAX = 10L << (bVar1 & 0x3f), uVar2 == in_RAX)) ||
         ((in_RAX = 0xbL << (bVar1 & 0x3f), uVar2 == in_RAX ||
          (in_RAX = 8L << (bVar1 & 0x3f), uVar2 == in_RAX)))) goto code_r0x000100074582;
      uVar3 = uVar3 + 1;
    } while ((int)uVar3 < 8);
  }
  else if ((param_2 < 8) &&
          ((((bVar1 = ((1 < param_2) + '\x05' + param_2) * '\x04',
             in_RAX = 0xfL << (bVar1 & 0x3f) & param_1, in_RAX == 5L << (bVar1 & 0x3f) ||
             (bVar1 = ((1 < param_2) + '\x05' + param_2) * '\x04',
             in_RAX = 0xfL << (bVar1 & 0x3f) & param_1, in_RAX == 10L << (bVar1 & 0x3f))) ||
            (bVar1 = ((1 < param_2) + '\x05' + param_2) * '\x04',
            in_RAX = 0xfL << (bVar1 & 0x3f) & param_1, in_RAX == 0xbL << (bVar1 & 0x3f))) ||
           (bVar1 = ((1 < param_2) + '\x05' + param_2) * '\x04',
           (0xfL << (bVar1 & 0x3f) & param_1) == 8L << (bVar1 & 0x3f))))) {
code_r0x000100074582:
    return CONCAT71((int7)(in_RAX >> 8),1);
  }
  return in_RAX & 0xffffffffffffff00;
}

