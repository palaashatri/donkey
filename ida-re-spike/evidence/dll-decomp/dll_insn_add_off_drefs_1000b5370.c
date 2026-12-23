// requested: insn_add_off_drefs
// resolved: insn_add_off_drefs @ 1000b5370


void insn_add_off_drefs(longlong param_1,undefined8 param_2,undefined4 param_3,undefined4 param_4)

{
  undefined8 *puVar1;
  undefined8 uVar2;
  
                    /* 0xb5370  954  insn_add_off_drefs */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  uVar2 = FUN_10006d8f0(puVar1,*(undefined8 *)(param_1 + 0x10),0);
  FUN_1000b0c50(*puVar1,param_1,param_2,*(undefined8 *)(param_1 + 0x10),uVar2,param_3,param_4);
  return;
}

