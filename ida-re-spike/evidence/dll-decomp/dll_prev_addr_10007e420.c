// requested: prev_addr
// resolved: prev_addr @ 10007e420


ulonglong prev_addr(longlong param_1)

{
  longlong lVar1;
  char cVar2;
  ulonglong uVar3;
  ulonglong uVar4;
  longlong lVar5;
  longlong lVar6;
  
                    /* 0x7e420  1300  prev_addr */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  uVar4 = 0xffffffffffffffff;
  lVar6 = 0x100000000;
  if (*(int *)(*(longlong *)(lVar1 + 0x18) + 0x18) == 8) {
    lVar6 = -1;
  }
  lVar5 = -1;
  if (param_1 != lVar6) {
    lVar5 = param_1;
  }
  cVar2 = func_0x0001000c07f0();
  if ((cVar2 != '\0') && (uVar4 = FUN_1000bf1b0(lVar1,lVar5), uVar4 == lVar5 - 1U)) {
    return uVar4;
  }
  uVar3 = rangeset_t_prev_addr(lVar1 + 0x330,lVar5);
  if (uVar4 != 0xffffffffffffffff) {
    if ((uVar3 != 0xffffffffffffffff) && (uVar4 < uVar3)) {
      uVar4 = uVar3;
    }
    uVar3 = uVar4;
  }
  return uVar3;
}

