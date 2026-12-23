// requested: log2ceil
// resolved: log2ceil @ 1003b7940


uint log2ceil(ulonglong param_1)

{
  uint uVar1;
  ulonglong uVar2;
  uint uVar3;
  ulonglong uVar4;
  
                    /* 0x3b7940  1097  log2ceil */
  uVar1 = 0x20;
  if (param_1 < 0x100000000) {
    uVar1 = 0;
  }
  uVar4 = param_1 >> 0x20;
  if (param_1 < 0x100000000) {
    uVar4 = param_1;
  }
  if (0xffff < uVar4) {
    uVar4 = uVar4 >> 0x10;
    uVar1 = uVar1 | 0x10;
  }
  uVar3 = uVar1 | 8;
  if (uVar4 < 0x100) {
    uVar3 = uVar1;
  }
  uVar2 = uVar4 >> 8;
  if (uVar4 < 0x100) {
    uVar2 = uVar4;
  }
  uVar1 = uVar3 | 4;
  if (uVar2 < 0x10) {
    uVar1 = uVar3;
  }
  uVar4 = uVar2 >> 4;
  if (uVar2 < 0x10) {
    uVar4 = uVar2;
  }
  uVar3 = uVar1 | 2;
  if (uVar4 < 4) {
    uVar3 = uVar1;
  }
  uVar2 = uVar4 >> 2;
  if (uVar4 < 4) {
    uVar2 = uVar4;
  }
  uVar1 = uVar3 | 1;
  if (uVar2 < 2) {
    uVar1 = uVar3;
  }
  uVar3 = uVar1 + 1;
  if ((param_1 & param_1 - 1) == 0) {
    uVar3 = uVar1;
  }
  return uVar3;
}

