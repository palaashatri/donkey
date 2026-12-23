// requested: del_qatexit
// resolved: del_qatexit @ 1003af070


void del_qatexit(longlong param_1)

{
  longlong *plVar1;
  longlong *plVar2;
  longlong *plVar3;
  undefined8 uVar4;
  longlong *plVar5;
  
                    /* 0x3af070  296  del_qatexit */
  uVar4 = uRam0000000101fe60f0;
  qmutex_lock(uRam0000000101fe60f0);
  plVar3 = plRam0000000101fe60e8;
  if (plRam0000000101fe60e8 != (longlong *)0x0) {
    plVar1 = (longlong *)*plRam0000000101fe60e8 + plRam0000000101fe60e8[1];
    plVar5 = (longlong *)*plRam0000000101fe60e8;
    do {
      plVar2 = plVar5;
      if (plVar2 == plVar1) goto code_r0x0001003af0db;
      plVar5 = plVar2 + 1;
    } while (param_1 != *plVar2);
    func_0x0001015f0dc6(plVar2,plVar2 + 1,((longlong)plVar1 - (longlong)plVar2 >> 3) * 8 + -8);
    plVar3[1] = plVar3[1] + -1;
  }
code_r0x0001003af0db:
  qmutex_unlock(uVar4);
  return;
}

