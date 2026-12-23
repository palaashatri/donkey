// requested: has_jump_or_flow_xref
// resolved: has_jump_or_flow_xref @ 1000af610


ulonglong has_jump_or_flow_xref(undefined8 param_1)

{
  undefined8 uVar1;
  uint uVar2;
  ulonglong uVar3;
  longlong lStack_18;
  char cStack_10;
  
                    /* 0xaf610  867  has_jump_or_flow_xref */
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  lStack_18 = -1;
  cStack_10 = '\0';
  uVar3 = FUN_1000b2aa0(uVar1,&lStack_18,param_1);
  while( true ) {
    if (lStack_18 == -1) {
      return uVar3 & 0xffffffffffffff00;
    }
    uVar2 = ((int)cStack_10 & 0x1fU) - 0x12;
    uVar3 = (ulonglong)uVar2;
    if (uVar2 == 0) break;
    uVar2 = ((int)cStack_10 & 0x1fU) - 0x13;
    uVar3 = (ulonglong)uVar2;
    if ((uVar2 == 0) || (uVar2 == 2)) break;
    uVar3 = FUN_1000b2d70(uVar1,&lStack_18,param_1);
  }
  return CONCAT71((int7)(uVar3 >> 8),1);
}

