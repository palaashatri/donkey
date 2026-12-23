// requested: parse_reg_name
// resolved: parse_reg_name @ 10023efc0


undefined8 parse_reg_name(int *param_1,longlong param_2)

{
  undefined8 uVar1;
  int iVar2;
  int iVar3;
  uint uVar4;
  uint auStackX_8 [2];
  longlong lStackX_18;
  
                    /* 0x23efc0  1283  parse_reg_name */
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  if (param_1 == (int *)0x0) {
    return 0;
  }
  iVar2 = FUN_100229fa0(uVar1);
  if (iVar2 == -1) {
    return 0;
  }
  uVar4 = 0;
  auStackX_8[0] = 0;
  iVar3 = FUN_10004bce0(0x3f0,&lStackX_18,auStackX_8,param_2);
  if (iVar3 == 0) {
    iVar3 = str2reg(param_2);
    if (iVar3 == -1) {
      return 0;
    }
    auStackX_8[0] = 0;
  }
  else {
    param_2 = 0;
    uVar4 = auStackX_8[0] >> 0x10;
    if (iVar3 == 1) {
      param_2 = lStackX_18;
    }
  }
  if (param_2 == 0) {
    return 0;
  }
  *param_1 = iVar2;
  if (uVar4 == 0) {
    uVar4 = FUN_100190080(uVar1);
  }
  else {
    uVar4 = uVar4 + 7 >> 3;
  }
  param_1[1] = uVar4;
  return 1;
}

