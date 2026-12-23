// requested: find_selector
// resolved: find_selector @ 100084320


longlong find_selector(longlong param_1)

{
  longlong lVar1;
  longlong *plVar2;
  longlong *plVar3;
  
                    /* 0x84320  465  find_selector */
  lVar1 = *(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x6c0);
  plVar2 = *(longlong **)(lVar1 + 0x18);
  plVar3 = plVar2 + *(longlong *)(lVar1 + 0x20) * 2;
  while( true ) {
    if (plVar2 == plVar3) {
      return param_1;
    }
    if (plVar2[1] == param_1) break;
    plVar2 = plVar2 + 2;
  }
  return *plVar2;
}

