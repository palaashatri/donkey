// requested: unbind_event_handler_all
// resolved: unbind_event_handler_all @ 1003ca9c0


void unbind_event_handler_all(longlong param_1)

{
  longlong *plVar1;
  longlong *plVar2;
  longlong lVar3;
  longlong *plVar4;
  longlong *plVar5;
  longlong *plVar6;
  
                    /* 0x3ca9c0  1815  unbind_event_handler_all
                       0x3ca9c0  1816  unbind_event_source_all */
  plVar6 = *(longlong **)(param_1 + 8);
  plVar1 = plVar6 + *(longlong *)(param_1 + 0x10);
  do {
    if (plVar6 == plVar1) {
      return;
    }
    lVar3 = *plVar6;
    plVar2 = *(longlong **)(lVar3 + 8) + *(longlong *)(lVar3 + 0x10);
    plVar5 = *(longlong **)(lVar3 + 8);
    do {
      plVar4 = plVar5;
      if (plVar4 == plVar2) goto code_r0x0001003caa2f;
      plVar5 = plVar4 + 1;
    } while (param_1 != *plVar4);
    func_0x0001015f0dc6(plVar4,plVar4 + 1,((longlong)plVar2 - (longlong)plVar4 >> 3) * 8 + -8);
    *(longlong *)(lVar3 + 0x10) = *(longlong *)(lVar3 + 0x10) + -1;
code_r0x0001003caa2f:
    plVar6 = plVar6 + 1;
  } while( true );
}

