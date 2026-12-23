// requested: prev_head
// resolved: prev_head @ 10007e4e0


ulonglong prev_head(undefined8 param_1,ulonglong param_2)

{
  ulonglong uVar1;
  ulonglong uVar2;
  
                    /* 0x7e4e0  1302  prev_head */
  uVar1 = FUN_100075170(*(undefined8 *)(lRam0000000101fddb40 + 0x668),param_1);
  if ((uVar1 == 0xffffffffffffffff) || (uVar1 < param_2)) {
    return 0xffffffffffffffff;
  }
  uVar2 = FUN_10006d8f0(*(undefined8 *)(lRam0000000101fddb40 + 0x668),uVar1,4);
  if ((uVar2 >> 10 & 1) == 0) {
    uVar1 = FUN_100075390(*(undefined8 *)(lRam0000000101fddb40 + 0x668),uVar1,param_2,&UNK_10006b550
                          ,0);
    return uVar1;
  }
  return uVar1;
}

