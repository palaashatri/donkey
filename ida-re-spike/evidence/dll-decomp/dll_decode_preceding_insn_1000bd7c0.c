// requested: decode_preceding_insn
// resolved: decode_preceding_insn @ 1000bd7c0


ulonglong decode_preceding_insn(longlong param_1,ulonglong param_2,undefined1 *param_3)

{
  code *pcVar1;
  uint uVar2;
  int iVar3;
  ulonglong uVar4;
  undefined1 uVar5;
  
                    /* 0xbd7c0  271  decode_preceding_insn */
  if (param_1 == 0) {
    if (under_debugger == '\0') {
      interr(0x5bc);
      pcVar1 = (code *)swi(3);
      uVar4 = (*pcVar1)();
      return uVar4;
    }
    pcVar1 = (code *)swi(3);
    uVar4 = (*pcVar1)();
    return uVar4;
  }
  uVar5 = 1;
  uVar4 = get_first_fcref_to(param_2);
  if (param_2 <= uVar4) {
    uVar4 = func_0x00010007c630(param_2,4);
    if ((uVar4 >> 0x10 & 1) == 0) {
      return 0xffffffffffffffff;
    }
    do {
      param_2 = param_2 - 1;
      uVar2 = func_0x00010007c630(param_2,4);
    } while ((uVar2 & 0x600) == 0x200);
    uVar5 = 0;
    uVar4 = param_2;
  }
  iVar3 = FUN_1000b5d00(*(undefined8 *)(lRam0000000101fddb40 + 0x668),param_1,uVar4,0);
  if (iVar3 == 0) {
    return 0xffffffffffffffff;
  }
  if (param_3 != (undefined1 *)0x0) {
    *param_3 = uVar5;
  }
  return uVar4;
}

