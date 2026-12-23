// requested: stoa
// resolved: stoa @ 1000e3cd0


longlong stoa(longlong param_1,undefined8 param_2,ulonglong param_3)

{
  longlong lVar1;
  longlong lVar2;
  
                    /* 0xe3cd0  1744  stoa */
  lVar2 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  lVar1 = FUN_100080f70(lVar2,param_1,param_2,param_3,param_3);
  if (lVar1 < 0) {
    FUN_10002cc20(param_1,&UNK_1019907a8,
                  *(ulonglong *)(*(longlong *)(lVar2 + 0x18) + 0x10) & param_3);
  }
  lVar2 = *(longlong *)(param_1 + 8) + -1;
  if (*(longlong *)(param_1 + 8) == 0) {
    lVar2 = 0;
  }
  return lVar2;
}

