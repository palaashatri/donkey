// requested: split_sreg_range
// resolved: split_sreg_range @ 10010d100


ulonglong split_sreg_range(undefined8 param_1,int param_2,undefined8 param_3,undefined1 param_4,
                          char param_5)

{
  ulonglong uVar1;
  
                    /* 0x10d100  1742  split_sreg_range */
  uVar1 = (*(undefined8 **)(lRam0000000101fddb40 + 0x668))[2];
  if (((*(int *)(uVar1 + 0x44) <= param_2) && (param_2 <= *(int *)(uVar1 + 0x48))) &&
     (param_2 != *(int *)(uVar1 + 0x50))) {
    uVar1 = FUN_100105090(**(undefined8 **)(lRam0000000101fddb40 + 0x668),param_1,param_2,param_3,
                          param_4,param_5);
    return uVar1;
  }
  if (param_5 == '\0') {
    uVar1 = FUN_10004c210(&UNK_101997c80);
  }
  return uVar1 & 0xffffffffffffff00;
}

