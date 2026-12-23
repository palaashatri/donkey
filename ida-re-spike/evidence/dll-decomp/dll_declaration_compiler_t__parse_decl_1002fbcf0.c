// requested: declaration_compiler_t__parse_decl
// resolved: declaration_compiler_t__parse_decl @ 1002fbcf0


ulonglong declaration_compiler_t__parse_decl
                    (longlong param_1,undefined8 param_2,longlong param_3,undefined8 param_4,
                    uint param_5)

{
  longlong *plVar1;
  ulonglong uVar2;
  uint uVar3;
  uint uVar4;
  
                    /* 0x2fbcf0  265  declaration_compiler_t__parse_decl */
  plVar1 = *(longlong **)(param_1 + 0x20);
  *(ulonglong *)plVar1[1] = *(ulonglong *)plVar1[1] | 0x1000;
  if (param_3 == 0) {
    param_3 = *(longlong *)(*(longlong *)(*plVar1 + 0x668) + 8);
  }
  uVar4 = (param_5 & 2) << 10 | 0x420 | (param_5 & 0x1f0) << 8;
  uVar3 = uVar4 | 0x1000000;
  if ((param_5 >> 0x11 & 1) == 0) {
    uVar3 = uVar4;
  }
  uVar4 = uVar3 | 0x20000;
  if ((param_5 >> 10 & 1) == 0) {
    uVar4 = uVar3;
  }
  uVar3 = uVar4 | 0x40000;
  if ((param_5 >> 0xb & 1) == 0) {
    uVar3 = uVar4;
  }
  uVar4 = uVar3 | 0x80000;
  if ((param_5 >> 0xc & 1) == 0) {
    uVar4 = uVar3;
  }
  *(ulonglong *)plVar1[1] = *(ulonglong *)plVar1[1] & 0xfffffffffffffeff;
  FUN_1002da5e0(plVar1);
  parse_command_line(plVar1 + 9,0,&UNK_10198f3cf,0);
  uVar3 = uVar4 | 0x200000;
  if ((param_5 >> 0xe & 1) == 0) {
    uVar3 = uVar4;
  }
  uVar2 = FUN_1002cb980(plVar1,param_3,param_4,uVar3);
  if ((int)uVar2 == 0) {
    uVar2 = FUN_1002d5180(plVar1 + 0x34,param_2);
  }
  return uVar2 & 0xffffffffffffff00;
}

