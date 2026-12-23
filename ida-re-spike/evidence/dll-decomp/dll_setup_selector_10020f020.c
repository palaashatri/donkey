// requested: setup_selector
// resolved: setup_selector @ 10020f020


ulonglong setup_selector(ulonglong param_1)

{
  longlong lVar1;
  ulonglong uVar2;
  
                    /* 0x20f020  1711  setup_selector */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  if ((param_1 == (param_1 & 0xffff)) || (*(int *)(*(longlong *)(lVar1 + 0x10) + 4) != 0)) {
    return param_1;
  }
  uVar2 = FUN_100080990(lVar1);
  FUN_1000836b0(lVar1,uVar2,param_1);
  return uVar2;
}

