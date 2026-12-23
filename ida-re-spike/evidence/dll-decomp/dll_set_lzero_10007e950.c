// requested: set_lzero
// resolved: set_lzero @ 10007e950


undefined8 set_lzero(ulonglong param_1,uint param_2)

{
  char cVar1;
  longlong *plVar2;
  longlong *plVar3;
  longlong *plVar4;
  uint uVar5;
  
                    /* 0x7e950  1653  set_lzero */
  param_2 = param_2 & 0xf;
  if (param_2 == 0) {
    func_0x000100077520();
    return 1;
  }
  if ((param_2 != 1) && (param_2 == 0xf)) {
    func_0x000100077520();
  }
  plVar2 = *(longlong **)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x4e8);
  plVar3 = (longlong *)plVar2[1];
  cVar1 = *(char *)((longlong)plVar3 + 0x19);
  plVar4 = plVar2;
  while (cVar1 == '\0') {
    if ((ulonglong)plVar3[4] < param_1) {
      plVar3 = plVar3 + 2;
    }
    else {
      plVar4 = plVar3;
    }
    plVar3 = (longlong *)*plVar3;
    cVar1 = *(char *)((longlong)plVar3 + 0x19);
  }
  if (((*(char *)((longlong)plVar4 + 0x19) == '\0') && ((ulonglong)plVar4[4] <= param_1)) &&
     (plVar4 != plVar2)) {
    uVar5 = *(uint *)(plVar4 + 5) | 0x20000;
    if (uVar5 == *(uint *)(plVar4 + 5)) {
      return 1;
    }
  }
  else {
    uVar5 = 0x20000;
  }
  set_aflags(param_1,uVar5);
  return 1;
}

