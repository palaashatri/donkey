// requested: set_op_type
// resolved: set_op_type @ 10007ead0


undefined8 set_op_type(undefined8 param_1,undefined8 param_2,undefined4 param_3)

{
  undefined8 uVar1;
  char cVar2;
  uint uVar3;
  
                    /* 0x7ead0  1663  set_op_type */
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  uVar3 = FUN_10006d8f0(uVar1,param_1,4);
  if ((((uVar3 & 0x600) == 0x400) && ((uVar3 & 0xf0000000) == 0xd0000000)) ||
     (cVar2 = FUN_100077630(uVar1,param_1,param_2,param_3), cVar2 == '\0')) {
    return 0;
  }
  FUN_10006c370(0x11,param_1,param_3);
  return 1;
}

