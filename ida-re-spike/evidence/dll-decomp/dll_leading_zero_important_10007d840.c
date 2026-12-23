// requested: leading_zero_important
// resolved: leading_zero_important @ 10007d840


bool leading_zero_important(undefined8 param_1,undefined4 param_2)

{
  uint uVar1;
  int iVar2;
  undefined8 uVar3;
  int iVar4;
  
                    /* 0x7d840  1050  leading_zero_important */
  uVar1 = *(uint *)(lRam0000000101fddb40 + 0x410);
  if ((uVar1 & 0x1c000) != 0x4000) {
    return false;
  }
  iVar4 = 10;
  if ((uVar1 & 0x3000) != 0) {
    iVar4 = 0;
  }
  if ((uVar1 & 0xe00) == 0x400) {
    iVar4 = 0x10;
  }
  else if ((uVar1 & 0x3000) != 0) {
    return false;
  }
  uVar1 = FUN_10006d8f0(*(undefined8 *)(lRam0000000101fddb40 + 0x668),param_1,4);
  if ((uVar1 & 0x600) == 0x200) {
    param_1 = FUN_100075170(*(undefined8 *)(lRam0000000101fddb40 + 0x668),param_1);
  }
  uVar3 = FUN_10006d8f0(*(undefined8 *)(lRam0000000101fddb40 + 0x668),param_1,0);
  iVar2 = FUN_10006e570(*(undefined8 *)(lRam0000000101fddb40 + 0x668),uVar3,param_2);
  return iVar2 == iVar4;
}

