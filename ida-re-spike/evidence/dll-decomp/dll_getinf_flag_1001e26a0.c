// requested: getinf_flag
// resolved: getinf_flag @ 1001e26a0


undefined8 getinf_flag(uint param_1,ulonglong param_2)

{
  code *pcVar1;
  char cVar2;
  ulonglong uVar3;
  undefined8 uVar4;
  longlong lStack_28;
  undefined8 uStack_20;
  longlong lStack_18;
  
                    /* 0x1e26a0  850  getinf_flag */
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
      uVar4 = (*pcVar1)();
      return uVar4;
    }
    pcVar1 = (code *)swi(3);
    uVar4 = (*pcVar1)();
    return uVar4;
  }
  uStack_20 = 0xffffffffffffffff;
  lStack_18 = lRam0000000101fddb40 + 0x260;
  if (lStack_28 != 0) {
    uStack_20 = *(undefined8 *)(lStack_28 + 0x5d0);
  }
  if (param_1 < 100) {
    uVar3 = FUN_1001d9730(&lStack_28,&UNK_1019a58c0 + (longlong)(int)param_1 * 0x40,0);
    uVar3 = uVar3 & param_2 & 0xffffffff;
    return CONCAT71((int7)(uVar3 >> 8),uVar3 == (param_2 & 0xffffffff));
  }
  if (under_debugger == '\0') {
    interr(0xa4d);
    pcVar1 = (code *)swi(3);
    uVar4 = (*pcVar1)();
    return uVar4;
  }
  pcVar1 = (code *)swi(3);
  uVar4 = (*pcVar1)();
  return uVar4;
}

