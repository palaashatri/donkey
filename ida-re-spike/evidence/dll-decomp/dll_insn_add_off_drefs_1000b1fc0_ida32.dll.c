// requested: insn_add_off_drefs
// resolved: insn_add_off_drefs @ 1000b1fc0


void insn_add_off_drefs(longlong param_1,undefined8 param_2,undefined4 param_3,undefined4 param_4)

{
  undefined8 *puVar1;
  undefined8 uVar2;
  
                    /* 0xb1fc0  953  insn_add_off_drefs */
  puVar1 = *(undefined8 **)(lRam0000000101fc2c48 + 0x5a8);
  uVar2 = FUN_10006bbf0(puVar1,*(undefined4 *)(param_1 + 8),0);
  FUN_1000ad740(*puVar1,param_1,param_2,*(undefined4 *)(param_1 + 8),uVar2,param_3,param_4);
  return;
}

