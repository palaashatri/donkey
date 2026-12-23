// requested: getinf_str
// resolved: getinf_str @ 1001e2770


void getinf_str(undefined8 param_1,uint param_2)

{
  code *pcVar1;
  char cVar2;
  longlong lStack_28;
  undefined8 uStack_20;
  longlong lStack_18;
  
                    /* 0x1e2770  851  getinf_str */
  cVar2 = func_0x00010009ef90();
  lStack_28 = 0;
  if (cVar2 != '\0') {
    lStack_28 = lRam0000000101fddb40;
  }
  cVar2 = func_0x00010009ef90();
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
  uStack_20 = 0xffffffffffffffff;
  lStack_18 = lRam0000000101fddb40 + 0x260;
  if (lStack_28 != 0) {
    uStack_20 = *(undefined8 *)(lStack_28 + 0x5d0);
  }
  if (param_2 < 100) {
    FUN_1001d9980(&lStack_28,&UNK_1019a58c0 + (longlong)(int)param_2 * 0x40,param_1);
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

