// requested: dirtree_add_event_handler
// resolved: dirtree_add_event_handler @ 10033b8a0


ulonglong dirtree_add_event_handler(longlong param_1,longlong param_2)

{
  longlong *plVar1;
  longlong *plVar2;
  ulonglong uVar3;
  
                    /* 0x33b8a0  336  dirtree_add_event_handler */
  plVar1 = *(longlong **)(param_1 + 8);
  for (plVar2 = plVar1; plVar2 != plVar1 + *(longlong *)(param_1 + 0x10); plVar2 = plVar2 + 1) {
    if (param_2 == *plVar2) {
      return (ulonglong)plVar2 & 0xffffffffffffff00;
    }
  }
  uVar3 = *(longlong *)(param_1 + 0x10) + 1;
  if (*(ulonglong *)(param_1 + 0x18) < uVar3) {
    plVar1 = (longlong *)qvector_reserve(param_1 + 8,plVar1,uVar3,8);
    *(longlong **)(param_1 + 8) = plVar1;
  }
  plVar1[*(longlong *)(param_1 + 0x10)] = param_2;
  *(longlong *)(param_1 + 0x10) = *(longlong *)(param_1 + 0x10) + 1;
  plVar1 = *(longlong **)(param_2 + 8);
  for (plVar2 = plVar1; plVar2 != plVar1 + *(longlong *)(param_2 + 0x10); plVar2 = plVar2 + 1) {
    if (param_1 == *plVar2) goto code_r0x0001003ca85e;
  }
  uVar3 = *(longlong *)(param_2 + 0x10) + 1;
  if (*(ulonglong *)(param_2 + 0x18) < uVar3) {
    plVar1 = (longlong *)qvector_reserve(param_2 + 8,plVar1,uVar3,8);
    *(longlong **)(param_2 + 8) = plVar1;
  }
  plVar2 = *(longlong **)(param_2 + 0x10);
  plVar1[(longlong)plVar2] = param_1;
  *(longlong *)(param_2 + 0x10) = *(longlong *)(param_2 + 0x10) + 1;
code_r0x0001003ca85e:
  return CONCAT71((int7)((ulonglong)plVar2 >> 8),1);
}

