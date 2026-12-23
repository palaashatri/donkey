// requested: is_fltnum
// resolved: is_fltnum @ 10007d000


undefined8 is_fltnum(ulonglong param_1,byte param_2)

{
  uint uVar1;
  byte bVar2;
  
                    /* 0x7d000  997  is_fltnum */
  param_2 = param_2 & 0xf;
  if (param_2 == 0xf) {
    uVar1 = 0;
    do {
      bVar2 = ((1 < uVar1) + '\x05' + (char)uVar1) * '\x04';
      if ((0xfL << (bVar2 & 0x3f) & param_1) == 0xcL << (bVar2 & 0x3f)) {
        return 1;
      }
      uVar1 = uVar1 + 1;
    } while ((int)uVar1 < 8);
  }
  else if ((param_2 < 8) &&
          (bVar2 = ((1 < param_2) + '\x05' + param_2) * '\x04',
          (0xfL << (bVar2 & 0x3f) & param_1) == 0xcL << (bVar2 & 0x3f))) {
    return 1;
  }
  return 0;
}

