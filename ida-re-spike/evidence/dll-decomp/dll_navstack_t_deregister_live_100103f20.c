// requested: navstack_t_deregister_live
// resolved: navstack_t_deregister_live @ 100103f20


void navstack_t_deregister_live(longlong param_1)

{
  longlong *plVar1;
  longlong *plVar2;
  longlong *plVar3;
  longlong *plStackX_8;
  
                    /* 0x103f20  1139  navstack_t_deregister_live */
  FUN_1000fa390(&plStackX_8);
  plVar1 = (longlong *)*plStackX_8 + plStackX_8[1];
  plVar3 = (longlong *)*plStackX_8;
  do {
    plVar2 = plVar3;
    if (plVar2 == plVar1) goto code_r0x000100103f7b;
    plVar3 = plVar2 + 1;
  } while (param_1 != *plVar2);
  func_0x0001015f0dc6(plVar2,plVar2 + 1,((longlong)plVar1 - (longlong)plVar2 >> 3) * 8 + -8);
  plStackX_8[1] = plStackX_8[1] + -1;
code_r0x000100103f7b:
  qmutex_unlock(plStackX_8[9]);
  return;
}

