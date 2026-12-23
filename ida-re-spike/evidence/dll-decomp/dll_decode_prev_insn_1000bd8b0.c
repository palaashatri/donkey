// requested: decode_prev_insn
// resolved: decode_prev_insn @ 1000bd8b0


longlong decode_prev_insn(longlong param_1,undefined8 param_2)

{
  code *pcVar1;
  uint uVar2;
  int iVar3;
  longlong lVar4;
  longlong lVar5;
  
                    /* 0xbd8b0  272  decode_prev_insn */
  if (param_1 == 0) {
    if (under_debugger == '\0') {
      interr(0x57f);
      pcVar1 = (code *)swi(3);
      lVar4 = (*pcVar1)();
      return lVar4;
    }
    pcVar1 = (code *)swi(3);
    lVar4 = (*pcVar1)();
    return lVar4;
  }
  lVar4 = func_0x00010007e590(param_2);
  if (lVar4 != -1) {
    uVar2 = func_0x00010007c630(lVar4,4);
    if ((uVar2 & 0x600) == 0x600) {
      iVar3 = FUN_1000b5d00(*(undefined8 *)(lRam0000000101fddb40 + 0x668),param_1,lVar4,0);
      lVar5 = -1;
      if (iVar3 != 0) {
        lVar5 = lVar4;
      }
      return lVar5;
    }
  }
  return -1;
}

