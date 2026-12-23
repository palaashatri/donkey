// requested: unregister_custom_callcnv
// resolved: unregister_custom_callcnv @ 100140d80


bool unregister_custom_callcnv(uint param_1)

{
  char cVar1;
  longlong *plVar2;
  longlong *plVar3;
  longlong *plVar4;
  longlong lVar5;
  longlong *plVar6;
  longlong *plVar7;
  
                    /* 0x140d80  1829  unregister_custom_callcnv */
  plVar6 = (longlong *)**(longlong **)(lRam0000000101fddb40 + 0x5f8);
  plVar3 = (longlong *)plVar6[1];
  cVar1 = *(char *)((longlong)plVar3 + 0x19);
  plVar7 = plVar6;
  plVar4 = plVar3;
  while (cVar1 == '\0') {
    if (*(uint *)(plVar4 + 4) < param_1) {
      plVar4 = plVar4 + 2;
    }
    else {
      if ((*(char *)((longlong)plVar6 + 0x19) != '\0') && (param_1 < *(uint *)(plVar4 + 4))) {
        plVar6 = plVar4;
      }
      plVar7 = plVar4;
    }
    plVar4 = (longlong *)*plVar4;
    cVar1 = *(char *)((longlong)plVar4 + 0x19);
  }
  if (*(char *)((longlong)plVar6 + 0x19) == '\0') {
    plVar3 = (longlong *)*plVar6;
  }
  cVar1 = *(char *)((longlong)plVar3 + 0x19);
  while (cVar1 == '\0') {
    if (param_1 < *(uint *)(plVar3 + 4)) {
      plVar4 = (longlong *)*plVar3;
      plVar6 = plVar3;
    }
    else {
      plVar4 = (longlong *)plVar3[2];
    }
    plVar3 = plVar4;
    cVar1 = *(char *)((longlong)plVar4 + 0x19);
  }
  lVar5 = 0;
  plVar3 = plVar7;
  while (plVar3 != plVar6) {
    plVar4 = (longlong *)plVar3[2];
    lVar5 = lVar5 + 1;
    if (*(char *)((longlong)plVar4 + 0x19) == '\0') {
      cVar1 = *(char *)(*plVar4 + 0x19);
      plVar3 = plVar4;
      plVar4 = (longlong *)*plVar4;
      while (cVar1 == '\0') {
        cVar1 = *(char *)(*plVar4 + 0x19);
        plVar3 = plVar4;
        plVar4 = (longlong *)*plVar4;
      }
    }
    else {
      cVar1 = *(char *)(plVar3[1] + 0x19);
      plVar2 = (longlong *)plVar3[1];
      plVar4 = plVar3;
      while ((plVar3 = plVar2, cVar1 == '\0' && (plVar4 == (longlong *)plVar3[2]))) {
        cVar1 = *(char *)(plVar3[1] + 0x19);
        plVar2 = (longlong *)plVar3[1];
        plVar4 = plVar3;
      }
    }
  }
  FUN_1000ab560(*(longlong **)(lRam0000000101fddb40 + 0x5f8),plVar7,plVar6);
  return lVar5 != 0;
}

