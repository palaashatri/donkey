// requested: next_chunk
// resolved: next_chunk @ 10007da20


ulonglong next_chunk(undefined8 param_1)

{
  longlong *plVar1;
  longlong lVar2;
  char cVar3;
  ulonglong uVar4;
  ulonglong uVar5;
  
                    /* 0x7da20  1230  next_chunk */
  plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  lVar2 = *(longlong *)(*plVar1 + 0x668);
  uVar4 = FUN_100429870(*(undefined8 *)(lVar2 + 0x318),param_1);
  uVar5 = rangeset_t_next_range(lVar2 + 0x380,param_1);
  if (uVar4 < uVar5) {
    uVar5 = uVar4;
  }
  cVar3 = func_0x0001000c07f0(plVar1);
  if (cVar3 != '\0') {
    uVar4 = FUN_1000bf180(plVar1,param_1);
    if (uVar5 == 0xffffffffffffffff) {
      return uVar4;
    }
    if (uVar4 < uVar5) {
      return uVar4;
    }
  }
  return uVar5;
}

