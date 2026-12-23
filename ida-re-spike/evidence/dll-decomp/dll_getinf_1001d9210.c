// requested: getinf
// resolved: getinf @ 1001d9210


void getinf(uint param_1)

{
  code *pcVar1;
  char cVar2;
  longlong lStack_28;
  undefined4 uStack_20;
  longlong lStack_18;
  
                    /* 0x1d9210  847  getinf */
  cVar2 = func_0x00010009beb0();
  lStack_28 = 0;
  if (cVar2 != '\0') {
    lStack_28 = lRam0000000101fc2c48;
  }
  cVar2 = func_0x00010009beb0();
  if (cVar2 == '\0') {
    if (under_debugger == '\0') {
      interr(0xc33);
      pcVar1 = (code *)swi(3);
      (*pcVar1)();
      return;
    }
    pcVar1 = (code *)swi(3);
    (*pcVar1)();
    return;
  }
  uStack_20 = 0xffffffff;
  lStack_18 = lRam0000000101fc2c48 + 0x208;
  if (lStack_28 != 0) {
    uStack_20 = *(undefined4 *)(lStack_28 + 0x514);
  }
  if (param_1 < 100) {
    FUN_1001d0890(&lStack_28,&UNK_10198cac0 + (longlong)(int)param_1 * 0x40,0);
    return;
  }
  if (under_debugger == '\0') {
    interr(0xa4d);
    pcVar1 = (code *)swi(3);
    (*pcVar1)();
    return;
  }
  pcVar1 = (code *)swi(3);
  (*pcVar1)();
  return;
}

