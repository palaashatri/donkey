// requested: get_struct_operand
// resolved: get_struct_operand @ 1000978d0


int get_struct_operand(undefined8 *param_1,undefined8 *param_2,undefined8 param_3,undefined8 param_4
                      ,undefined4 param_5)

{
  longlong lVar1;
  
                    /* 0x978d0  808  get_struct_operand */
  lVar1 = *(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x698);
  *(undefined8 *)(lVar1 + 0x20) = param_3;
  *(undefined4 *)(lVar1 + 0x18) = 0;
  *(undefined4 *)(lVar1 + 0x1c) = param_5;
  *(undefined8 *)(lVar1 + 0x30) = 0;
  generate_disasm_line(0,param_4,0);
  *param_1 = *(undefined8 *)(lVar1 + 0x30);
  *param_2 = *(undefined8 *)(lVar1 + 0x38);
  *(undefined4 *)(lVar1 + 0x1c) = 0xfffffffb;
  *(undefined8 *)(lVar1 + 0x20) = 0;
  if (*(int *)(lVar1 + 0x18) == 0) {
    return 0;
  }
  return *(int *)(lVar1 + 0x28) + 1;
}

