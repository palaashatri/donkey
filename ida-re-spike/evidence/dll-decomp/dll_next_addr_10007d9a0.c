// requested: next_addr
// resolved: next_addr @ 10007d9a0


ulonglong next_addr(longlong param_1)

{
  longlong lVar1;
  char cVar2;
  ulonglong uVar3;
  ulonglong uVar4;
  
                    /* 0x7d9a0  1229  next_addr */
  uVar4 = 0xffffffffffffffff;
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  cVar2 = func_0x0001000c07f0(lVar1);
  if ((cVar2 != '\0') && (uVar4 = FUN_1000bf150(lVar1,param_1), uVar4 == param_1 + 1U)) {
    return uVar4;
  }
  uVar3 = rangeset_t_next_addr(lVar1 + 0x330,param_1);
  if (uVar3 < uVar4) {
    uVar4 = uVar3;
  }
  return uVar4;
}

