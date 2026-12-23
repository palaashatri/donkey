// requested: eshift
// resolved: eshift @ 1003c96f0


char eshift(longlong param_1,uint param_2)

{
  ushort uVar1;
  undefined8 uVar2;
  ulonglong uVar3;
  
                    /* 0x3c96f0  411  eshift */
  if (param_2 == 0) {
    return '\x01';
  }
  uVar1 = 0;
  if ((int)param_2 < 0) {
    param_2 = -param_2;
    if (0xf < (int)param_2) {
      uVar3 = (ulonglong)(param_2 >> 4);
      param_2 = param_2 + (param_2 >> 4) * -0x10;
      do {
        uVar1 = uVar1 | *(ushort *)(param_1 + 0x14);
        func_0x0001015f0dc6(param_1 + 6,param_1 + 4,0x10);
        *(undefined2 *)(param_1 + 4) = 0;
        uVar3 = uVar3 - 1;
      } while (uVar3 != 0);
    }
    if (7 < (int)param_2) {
      uVar2 = 0xff;
      uVar3 = (ulonglong)(param_2 >> 3);
      param_2 = param_2 + (param_2 >> 3) * -8;
      do {
        uVar1 = uVar1 | *(ushort *)(param_1 + 0x14) & (ushort)uVar2;
        func_0x0001003c79a0(param_1);
        uVar3 = uVar3 - 1;
      } while (uVar3 != 0);
    }
    for (; 0 < (int)param_2; param_2 = param_2 - 1) {
      uVar1 = uVar1 | *(ushort *)(param_1 + 0x14) & 1;
      func_0x0001003c7820(param_1);
    }
  }
  else {
    if (0xf < (int)param_2) {
      uVar3 = (ulonglong)(param_2 >> 4);
      param_2 = param_2 + (param_2 >> 4) * -0x10;
      do {
        func_0x0001015f0dc6(param_1 + 4,param_1 + 6,0x10);
        *(undefined2 *)(param_1 + 0x14) = 0;
        uVar3 = uVar3 - 1;
      } while (uVar3 != 0);
    }
    if (7 < (int)param_2) {
      uVar3 = (ulonglong)(param_2 >> 3);
      param_2 = param_2 + (param_2 >> 3) * -8;
      do {
        func_0x0001003c7be0(param_1);
        uVar3 = uVar3 - 1;
      } while (uVar3 != 0);
    }
    for (; 0 < (int)param_2; param_2 = param_2 - 1) {
      func_0x0001003c7a70(param_1);
    }
  }
  return (uVar1 != 0) + '\x01';
}

