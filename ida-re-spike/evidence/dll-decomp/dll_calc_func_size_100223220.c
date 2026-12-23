// requested: calc_func_size
// resolved: calc_func_size @ 100223220


longlong calc_func_size(longlong param_1)

{
  longlong *plVar1;
  longlong lVar2;
  longlong *plStack_28;
  int iStack_20;
  
                    /* 0x223220  132  calc_func_size */
  lVar2 = 0;
  if (param_1 != 0) {
    FUN_100048a40(&plStack_28,param_1,0xffffffffffffffff);
    iStack_20 = -1;
    if (plStack_28 != (longlong *)0x0) {
      while( true ) {
        if ((iStack_20 < 0) || ((int)plStack_28[0x10] <= iStack_20)) {
          plVar1 = plStack_28;
        }
        else {
          plVar1 = (longlong *)((longlong)iStack_20 * 0x10 + plStack_28[0x11]);
        }
        lVar2 = lVar2 + (plVar1[1] - *plVar1);
        if ((int)plStack_28[0x10] <= iStack_20 + 1) break;
        iStack_20 = iStack_20 + 1;
      }
    }
    if (plStack_28 != (longlong *)0x0) {
      FUN_10013bc10(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x588);
    }
  }
  return lVar2;
}

