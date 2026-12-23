// requested: get_custom_callcnv
// resolved: get_custom_callcnv @ 100140b00


longlong get_custom_callcnv(uint param_1)

{
  char cVar1;
  longlong *plVar2;
  longlong *plVar3;
  longlong *plVar4;
  
                    /* 0x140b00  551  get_custom_callcnv */
  plVar2 = (longlong *)**(longlong **)(lRam0000000101fddb40 + 0x5f8);
  plVar3 = (longlong *)plVar2[1];
  cVar1 = *(char *)((longlong)plVar3 + 0x19);
  plVar4 = plVar2;
  while (cVar1 == '\0') {
    if (*(uint *)(plVar3 + 4) < param_1) {
      plVar3 = plVar3 + 2;
    }
    else {
      plVar4 = plVar3;
    }
    plVar3 = (longlong *)*plVar3;
    cVar1 = *(char *)((longlong)plVar3 + 0x19);
  }
  if (((*(char *)((longlong)plVar4 + 0x19) == '\0') && (*(uint *)(plVar4 + 4) <= param_1)) &&
     (plVar4 != plVar2)) {
    return plVar4[5];
  }
  return 0;
}

