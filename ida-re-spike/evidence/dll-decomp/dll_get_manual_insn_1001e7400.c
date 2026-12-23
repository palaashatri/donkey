// requested: get_manual_insn
// resolved: get_manual_insn @ 1001e7400


undefined8 get_manual_insn(undefined8 param_1,undefined8 param_2)

{
  ulonglong uVar1;
  undefined8 uVar2;
  
                    /* 0x1e7400  686  get_manual_insn */
  uVar1 = get_aflags(param_2);
  if ((uVar1 & 0x20) == 0) {
    return 0xffffffffffffffff;
  }
  uVar2 = ea2node(param_2);
  uVar2 = netnode_qgetblob(uVar2,param_1,1,0x2000,0x453);
  return uVar2;
}

