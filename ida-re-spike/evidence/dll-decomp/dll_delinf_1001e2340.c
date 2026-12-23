// requested: delinf
// resolved: delinf @ 1001e2340


undefined8 delinf(uint param_1)

{
  uint uVar1;
  code *pcVar2;
  char cVar3;
  undefined8 uVar4;
  longlong lStack_28;
  undefined8 uStack_20;
  undefined8 uStack_18;
  
                    /* 0x1e2340  320  delinf */
  cVar3 = func_0x00010009ef90();
  lStack_28 = 0;
  if (cVar3 != '\0') {
    lStack_28 = lRam0000000101fddb40;
  }
  uStack_20 = 0xffffffffffffffff;
  if (lStack_28 != 0) {
    uStack_20 = *(undefined8 *)(lStack_28 + 0x5d0);
  }
  uStack_18 = 0;
  if (99 < param_1) {
    if (under_debugger == '\0') {
      interr(0xa4d);
      pcVar2 = (code *)swi(3);
      uVar4 = (*pcVar2)();
      return uVar4;
    }
    pcVar2 = (code *)swi(3);
    uVar4 = (*pcVar2)();
    return uVar4;
  }
  uVar1 = *(uint *)(&UNK_1019a58f8 + (longlong)(int)param_1 * 0x40);
  if (((uVar1 & 8) != 0) && ((uVar1 >> 0xb & 1) != 0)) {
    if (under_debugger == '\0') {
      interr(0x7f9);
      pcVar2 = (code *)swi(3);
      uVar4 = (*pcVar2)();
      return uVar4;
    }
    pcVar2 = (code *)swi(3);
    uVar4 = (*pcVar2)();
    return uVar4;
  }
  if (((uVar1 & 0xf) != 0) && ((uVar1 >> 0xd & 1) == 0)) {
    cVar3 = FUN_1001db110(&lStack_28);
    if (cVar3 != '\0') {
      return 1;
    }
  }
  return 0;
}

