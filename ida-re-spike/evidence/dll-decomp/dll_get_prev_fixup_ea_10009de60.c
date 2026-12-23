// requested: get_prev_fixup_ea
// resolved: get_prev_fixup_ea @ 10009de60


ulonglong get_prev_fixup_ea(ulonglong param_1)

{
  char cVar1;
  code *pcVar2;
  longlong *plVar3;
  ulonglong uVar4;
  longlong *plVar5;
  longlong *plVar6;
  
                    /* 0x9de60  747  get_prev_fixup_ea */
  plVar5 = *(longlong **)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 2000);
  plVar3 = (longlong *)plVar5[1];
  cVar1 = *(char *)((longlong)plVar3 + 0x19);
  plVar6 = plVar5;
  while (cVar1 == '\0') {
    if ((ulonglong)plVar3[4] < param_1) {
      plVar3 = plVar3 + 2;
    }
    else {
      plVar6 = plVar3;
    }
    plVar3 = (longlong *)*plVar3;
    cVar1 = *(char *)((longlong)plVar3 + 0x19);
  }
  if (plVar6 == (longlong *)*plVar5) {
    uVar4 = 0xffffffffffffffff;
  }
  else {
    if (*(char *)((longlong)plVar6 + 0x19) == '\0') {
      plVar5 = (longlong *)*plVar6;
      if (*(char *)((longlong)plVar5 + 0x19) == '\0') {
        cVar1 = *(char *)(plVar5[2] + 0x19);
        plVar3 = (longlong *)plVar5[2];
        while (cVar1 == '\0') {
          cVar1 = *(char *)(plVar3[2] + 0x19);
          plVar5 = plVar3;
          plVar3 = (longlong *)plVar3[2];
        }
      }
      else {
        cVar1 = *(char *)(plVar6[1] + 0x19);
        plVar3 = (longlong *)plVar6[1];
        while ((plVar5 = plVar3, cVar1 == '\0' && (plVar6 == (longlong *)*plVar5))) {
          cVar1 = *(char *)(plVar5[1] + 0x19);
          plVar3 = (longlong *)plVar5[1];
          plVar6 = plVar5;
        }
        if (*(char *)((longlong)plVar6 + 0x19) != '\0') {
          plVar5 = plVar6;
        }
      }
    }
    else {
      plVar5 = (longlong *)plVar6[2];
    }
    uVar4 = plVar5[4];
    if (param_1 <= uVar4) {
      if (under_debugger == '\0') {
        interr(0x60c);
        pcVar2 = (code *)swi(3);
        uVar4 = (*pcVar2)();
        return uVar4;
      }
      pcVar2 = (code *)swi(3);
      uVar4 = (*pcVar2)();
      return uVar4;
    }
  }
  return uVar4;
}

