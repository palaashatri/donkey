// requested: get_radix
// resolved: get_radix @ 10007c980


undefined8 get_radix(ulonglong param_1,uint param_2)

{
  char cVar1;
  longlong lVar2;
  uint uVar3;
  ulonglong uVar4;
  undefined8 uVar5;
  ulonglong uVar6;
  ulonglong uVar7;
  
                    /* 0x7c980  758  get_radix */
  uVar4 = *(ulonglong *)(lRam0000000101fddb40 + 0x668);
  uVar5 = 2;
  if ((((uint)param_1 & 0x600) != 0x200) && ((int)param_2 < 8)) {
    cVar1 = (char)param_2;
    if (param_2 < 8) {
      uVar6 = 0xfL << (((1 < param_2) + '\x05' + cVar1) * '\x04' & 0x3fU);
      uVar3 = ((1 < param_2) + 5 + param_2) * 4;
      uVar4 = (ulonglong)uVar3;
      uVar7 = 1L << ((byte)uVar3 & 0x3f);
    }
    else {
      uVar6 = 0;
      uVar7 = 0;
    }
    if ((uVar6 & param_1) == uVar7) {
      return 0x10;
    }
    if (param_2 < 8) {
      uVar6 = 0xfL << (((1 < param_2) + '\x05' + cVar1) * '\x04' & 0x3fU);
      uVar3 = ((1 < param_2) + 5 + param_2) * 4;
      uVar4 = (ulonglong)uVar3;
      uVar7 = 2L << ((byte)uVar3 & 0x3f);
    }
    else {
      uVar6 = 0;
      uVar7 = 0;
    }
    if ((uVar6 & param_1) == uVar7) {
      return 10;
    }
    if (param_2 < 8) {
      uVar6 = 0xfL << (((1 < param_2) + '\x05' + cVar1) * '\x04' & 0x3fU);
      uVar3 = ((1 < param_2) + 5 + param_2) * 4;
      uVar4 = (ulonglong)uVar3;
      uVar7 = 7L << ((byte)uVar3 & 0x3f);
    }
    else {
      uVar6 = 0;
      uVar7 = 0;
    }
    if ((uVar6 & param_1) == uVar7) {
      return 8;
    }
    if (param_2 < 8) {
      uVar7 = 0xfL << (((1 < param_2) + '\x05' + cVar1) * '\x04' & 0x3fU);
      uVar3 = ((1 < param_2) + 5 + param_2) * 4;
      uVar4 = (ulonglong)uVar3;
      uVar6 = 6L << ((byte)uVar3 & 0x3f);
    }
    else {
      uVar7 = 0;
      uVar6 = 0;
    }
    if ((uVar7 & param_1) == uVar6) {
      return 2;
    }
  }
  lVar2 = get_ph(uVar4);
  uVar3 = *(uint *)(lVar2 + 8) & 0xc0;
  if (uVar3 == 0x40) {
    uVar5 = 8;
  }
  else {
    if (uVar3 == 0x80) {
      return 10;
    }
    if (uVar3 != 0xc0) {
      return 0x10;
    }
  }
  return uVar5;
}

