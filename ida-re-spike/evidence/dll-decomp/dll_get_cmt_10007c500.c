// requested: get_cmt
// resolved: get_cmt @ 10007c500


undefined8 get_cmt(undefined8 param_1,undefined8 param_2,undefined1 param_3)

{
  uint uVar1;
  ulonglong uVar2;
  undefined8 uVar3;
  
                    /* 0x7c500  542  get_cmt */
  uVar3 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  uVar1 = FUN_10006d8f0(uVar3,param_2,4,param_3);
  if ((uVar1 & 0x600) == 0x200) {
    param_2 = FUN_100075170(uVar3,param_2);
  }
  uVar2 = FUN_10006d8f0(uVar3,param_2,4);
  if ((uVar2 >> 0xb & 1) == 0) {
    uVar3 = 0xffffffffffffffff;
  }
  else {
    uVar3 = FUN_100071ff0(param_1,param_2,param_3);
  }
  return uVar3;
}

