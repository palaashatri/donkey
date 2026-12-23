// requested: align_down_to_stack
// resolved: align_down_to_stack @ 1000a50d0


longlong align_down_to_stack(longlong param_1)

{
  longlong lVar1;
  longlong lVar2;
  ulonglong uVar3;
  uint uVar4;
  byte bVar5;
  
                    /* 0xa50d0  39  align_down_to_stack */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  lVar2 = FUN_10013ab00(lVar1 + 0x538,param_1);
  if (lVar2 == 0) {
    uVar4 = *(uint *)(*(longlong *)(lVar1 + 0x10) + 8);
    if ((uVar4 >> 0xd & 1) == 0) {
      bVar5 = (uVar4 & 0x2002) != 0;
    }
    else {
      bVar5 = 2;
    }
  }
  else {
    bVar5 = *(byte *)(lVar2 + 0x2b);
  }
  uVar4 = (2 << (bVar5 & 0x1f)) - 1U & (uint)param_1;
  lVar2 = (longlong)(int)uVar4;
  uVar3 = FUN_10006d8f0(lVar1,param_1,4);
  if ((uVar3 & 0x600) == 0) {
    while ((0 < (int)uVar4 &&
           (uVar3 = FUN_10006d8f0(lVar1,((ulonglong)uVar4 - 1) + (param_1 - lVar2),4),
           (uVar3 & 0x600) == 0))) {
      uVar4 = uVar4 - 1;
    }
  }
  return (longlong)(int)uVar4 + (param_1 - lVar2);
}

