// requested: clr_lzero
// resolved: clr_lzero @ 10007b9c0


undefined8 clr_lzero(ulonglong param_1,uint param_2)

{
  char cVar1;
  longlong *plVar2;
  longlong *plVar3;
  longlong *plVar4;
  
                    /* 0x7b9c0  187  clr_lzero */
  param_2 = param_2 & 0xf;
  if (param_2 == 0) {
    func_0x000100067500();
  }
  else {
    if ((param_2 != 1) && (param_2 == 0xf)) {
      func_0x000100067500();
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
    if ((((*(char *)((longlong)plVar4 + 0x19) == '\0') && ((ulonglong)plVar4[4] <= param_1)) &&
        (plVar4 != plVar2)) && ((*(uint *)(plVar4 + 5) & 0xfffdffff) != *(uint *)(plVar4 + 5))) {
      set_aflags(param_1);
      return 1;
    }
  }
  return 1;
}

