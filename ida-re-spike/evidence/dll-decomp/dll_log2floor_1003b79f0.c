// requested: log2floor
// resolved: log2floor @ 1003b79f0


uint log2floor(ulonglong param_1)

{
  ulonglong uVar1;
  uint uVar2;
  ulonglong uVar3;
  uint uVar4;
  
                    /* 0x3b79f0  1098  log2floor */
  uVar1 = param_1 >> 0x20;
  if (param_1 < 0x100000000) {
    uVar1 = param_1;
  }
  uVar4 = 0x20;
  if (param_1 < 0x100000000) {
    uVar4 = 0;
  }
  if (0xffff < uVar1) {
    uVar1 = uVar1 >> 0x10;
    uVar4 = uVar4 | 0x10;
  }
  uVar3 = uVar1 >> 8;
  if (uVar1 < 0x100) {
    uVar3 = uVar1;
  }
  uVar2 = uVar4 | 8;
  if (uVar1 < 0x100) {
    uVar2 = uVar4;
  }
  uVar1 = uVar3 >> 4;
  if (uVar3 < 0x10) {
    uVar1 = uVar3;
  }
  uVar4 = uVar2 | 4;
  if (uVar3 < 0x10) {
    uVar4 = uVar2;
  }
  uVar2 = uVar4 | 2;
  if (uVar1 < 4) {
    uVar2 = uVar4;
  }
  uVar3 = uVar1 >> 2;
  if (uVar1 < 4) {
    uVar3 = uVar1;
  }
  uVar4 = uVar2 | 1;
  if (uVar3 < 2) {
    uVar4 = uVar2;
  }
  return uVar4;
}

