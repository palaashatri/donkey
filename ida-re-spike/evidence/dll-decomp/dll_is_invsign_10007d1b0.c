// requested: is_invsign
// resolved: is_invsign @ 10007d1b0


byte is_invsign(ulonglong param_1,ulonglong param_2,uint param_3)

{
  char cVar1;
  longlong *plVar2;
  longlong *plVar3;
  uint uVar4;
  longlong *plVar5;
  
                    /* 0x7d1b0  1004  is_invsign */
  if ((param_2 >> 0x11 & 1) == 0) {
    return 0;
  }
  if (((uint)param_2 & 0x600) != 0x600) {
    return 1;
  }
  plVar2 = *(longlong **)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x4e8);
  plVar3 = (longlong *)plVar2[1];
  cVar1 = *(char *)((longlong)plVar3 + 0x19);
  plVar5 = plVar2;
  while (cVar1 == '\0') {
    if ((ulonglong)plVar3[4] < param_1) {
      plVar3 = plVar3 + 2;
    }
    else {
      plVar5 = plVar3;
    }
    plVar3 = (longlong *)*plVar3;
    cVar1 = *(char *)((longlong)plVar3 + 0x19);
  }
  if (((*(char *)((longlong)plVar5 + 0x19) == '\0') && ((ulonglong)plVar5[4] <= param_1)) &&
     (plVar5 != plVar2)) {
    uVar4 = *(uint *)(plVar5 + 5);
  }
  else {
    uVar4 = 0;
  }
  param_3 = param_3 & 0xf;
  if (param_3 == 0) {
    return (byte)(uVar4 >> 0x14) & 1;
  }
  if ((param_3 == 1) || (param_3 != 0xf)) {
    return (byte)(uVar4 >> 0x15) & 1;
  }
  if (((uVar4 >> 0x14 & 1) == 0) && ((uVar4 >> 0x15 & 1) == 0)) {
    return 0;
  }
  return 1;
}

