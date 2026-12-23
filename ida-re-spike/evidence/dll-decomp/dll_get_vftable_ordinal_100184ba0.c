// requested: get_vftable_ordinal
// resolved: get_vftable_ordinal @ 100184ba0


undefined4 get_vftable_ordinal(ulonglong param_1)

{
  char cVar1;
  longlong *plVar2;
  longlong *plVar3;
  longlong *plVar4;
  
                    /* 0x184ba0  839  get_vftable_ordinal */
  plVar2 = *(longlong **)(*(longlong *)(lRam0000000101fddb40 + 0x720) + 0x10);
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
    return (int)plVar4[5];
  }
  return 0;
}

