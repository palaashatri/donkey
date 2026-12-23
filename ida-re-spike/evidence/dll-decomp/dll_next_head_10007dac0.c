// requested: next_head
// resolved: next_head @ 10007dac0


ulonglong next_head(undefined8 param_1,ulonglong param_2)

{
  ulonglong uVar1;
  ulonglong uVar2;
  
                    /* 0x7dac0  1231  next_head */
  uVar1 = FUN_100073bc0(*(undefined8 *)(lRam0000000101fddb40 + 0x668),param_1);
  if (param_2 <= uVar1) {
    return 0xffffffffffffffff;
  }
  uVar2 = FUN_10006d8f0(*(undefined8 *)(lRam0000000101fddb40 + 0x668),uVar1,4);
  if ((uVar2 >> 10 & 1) == 0) {
    uVar1 = FUN_100073da0(*(undefined8 *)(lRam0000000101fddb40 + 0x668),uVar1,param_2,&UNK_10006b550
                          ,0);
    return uVar1;
  }
  return uVar1;
}

