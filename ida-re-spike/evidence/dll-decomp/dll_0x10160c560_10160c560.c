// requested: 0x10160c560
// resolved: FUN_10160c560 @ 10160c560


void FUN_10160c560(longlong param_1,int *param_2,int param_3)

{
  code *pcVar1;
  longlong *plVar2;
  
  if (*param_2 != param_3) {
    FUN_10160c670(param_1,((longlong)param_2 + (-0x668 - param_1) >> 5) + 1);
  }
  if (*(longlong *)(param_2 + 2) == 0) {
    plVar2 = (longlong *)FUN_10160e9e0(param_1,param_3,1);
    if ((plVar2 == (longlong *)0x0) || ((short)plVar2[1] < 0)) {
      FUN_101606630();
      pcVar1 = (code *)swi(3);
      (*pcVar1)();
      return;
    }
    if (*(longlong *)(param_2 + 2) != 0) {
      if (under_debugger == '\0') {
        interr(0x344);
        pcVar1 = (code *)swi(3);
        (*pcVar1)();
        return;
      }
      pcVar1 = (code *)swi(3);
      (*pcVar1)();
      return;
    }
    *(longlong **)(param_2 + 2) = plVar2;
    *(longlong *)(param_2 + 4) = (longlong)*(short *)(*plVar2 + 4);
    *param_2 = *(int *)((longlong)plVar2 + 0xc);
    func_0x00010160e700(*(undefined8 *)(param_1 + 8),*plVar2);
  }
  return;
}

