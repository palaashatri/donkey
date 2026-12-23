// requested: set_noret_insn
// resolved: set_noret_insn @ 100224410


undefined8 set_noret_insn(undefined8 param_1,byte param_2)

{
  undefined8 uVar1;
  uint uVar2;
  
                    /* 0x224410  1660  set_noret_insn */
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  uVar2 = func_0x00010007c440();
  if (param_2 == ((byte)(uVar2 >> 0x16) & 1)) {
    return 0;
  }
  if (param_2 == 0) {
    func_0x00010007b9a0(param_1,0x400000);
  }
  else {
    func_0x00010007e680();
  }
  FUN_10021fab0(uVar1,param_1);
  return 1;
}

