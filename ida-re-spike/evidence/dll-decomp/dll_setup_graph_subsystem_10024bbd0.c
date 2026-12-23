// requested: setup_graph_subsystem
// resolved: setup_graph_subsystem @ 10024bbd0


void setup_graph_subsystem(longlong param_1,longlong param_2)

{
  longlong lVar1;
  
                    /* 0x24bbd0  1709  setup_graph_subsystem */
  lVar1 = *(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x638);
  if (param_1 != 0) {
    qstrncpy(lVar1 + 8,param_1,0x400);
  }
  if (param_2 != 0) {
    *(longlong *)(lVar1 + 0x408) = param_2;
  }
  return;
}

