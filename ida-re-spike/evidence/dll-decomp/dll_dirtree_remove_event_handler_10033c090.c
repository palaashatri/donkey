// requested: dirtree_remove_event_handler
// resolved: dirtree_remove_event_handler @ 10033c090


undefined8 dirtree_remove_event_handler(longlong param_1,longlong param_2)

{
  longlong *plVar1;
  longlong *plVar2;
  longlong *plVar3;
  
                    /* 0x33c090  362  dirtree_remove_event_handler */
  plVar1 = *(longlong **)(param_1 + 8) + *(longlong *)(param_1 + 0x10);
  plVar3 = *(longlong **)(param_1 + 8);
  do {
    plVar2 = plVar3;
    if (plVar2 == plVar1) {
      return 0;
    }
    plVar3 = plVar2 + 1;
  } while (param_2 != *plVar2);
  func_0x0001015f0dc6(plVar2,plVar2 + 1,((longlong)plVar1 - (longlong)plVar2 >> 3) * 8 + -8);
  *(longlong *)(param_1 + 0x10) = *(longlong *)(param_1 + 0x10) + -1;
  plVar1 = *(longlong **)(param_2 + 8) + *(longlong *)(param_2 + 0x10);
  plVar3 = *(longlong **)(param_2 + 8);
  do {
    plVar2 = plVar3;
    if (plVar2 == plVar1) {
      return 1;
    }
    plVar3 = plVar2 + 1;
  } while (param_1 != *plVar2);
  func_0x0001015f0dc6(plVar2,plVar2 + 1,((longlong)plVar1 - (longlong)plVar2 >> 3) * 8 + -8);
  *(longlong *)(param_2 + 0x10) = *(longlong *)(param_2 + 0x10) + -1;
  return 1;
}

