// requested: free_til
// resolved: free_til @ 1002850a0


void free_til(longlong param_1)

{
  int *piVar1;
  longlong *plVar2;
  longlong lVar3;
  longlong lVar4;
  code *pcVar5;
  longlong *plVar6;
  undefined8 uStack_28;
  undefined8 uStack_20;
  ulonglong uStack_18;
  ulonglong uStack_10;
  
                    /* 0x2850a0  499  free_til */
  lVar4 = **(longlong **)(lRam0000000101fddb40 + 0x668);
  lVar3 = *(longlong *)(lVar4 + 0x688);
  if (param_1 == 0) {
    param_1 = *(longlong *)(*(longlong *)(lVar4 + 0x668) + 8);
  }
  plVar6 = *(longlong **)(lVar3 + 8);
  plVar2 = plVar6 + *(longlong *)(lVar3 + 0x10);
  for (; plVar6 != plVar2; plVar6 = plVar6 + 1) {
    if (param_1 == *plVar6) {
      piVar1 = (int *)(param_1 + 0x50);
      *piVar1 = *piVar1 + -1;
      if (*piVar1 == 0) {
        func_0x0001015f0dc6(plVar6,plVar6 + 1,
                            ((*(longlong *)(lVar3 + 0x10) * 8 - (longlong)plVar6) +
                             *(longlong *)(lVar3 + 8) >> 3) * 8 + -8);
        *(longlong *)(lVar3 + 0x10) = *(longlong *)(lVar3 + 0x10) + -1;
        FUN_1000d40a0(lVar4,param_1);
        FUN_100278df0(lVar3,param_1,1);
        FUN_10027d730(lVar4,7,0,0,0);
        uStack_28 = 1;
        uStack_20 = 0;
        FUN_1003aea00(&uStack_18,&uStack_28,9);
        lVar3 = *(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x688);
        *(ulonglong *)(lVar3 + 0x20) = *(ulonglong *)(lVar3 + 0x20) | uStack_18;
        *(ulonglong *)(lVar3 + 0x28) = uStack_10 | *(ulonglong *)(lVar3 + 0x28);
      }
      return;
    }
  }
  if (under_debugger == '\0') {
    interr(0x61);
    pcVar5 = (code *)swi(3);
    (*pcVar5)();
    return;
  }
  pcVar5 = (code *)swi(3);
  (*pcVar5)();
  return;
}

