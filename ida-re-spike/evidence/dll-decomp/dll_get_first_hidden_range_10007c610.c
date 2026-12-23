// requested: get_first_hidden_range
// resolved: get_first_hidden_range @ 10007c610


undefined8 get_first_hidden_range(void)

{
  longlong lVar1;
  undefined8 uVar2;
  
                    /* 0x7c610  616  get_first_hidden_range */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  if (*(longlong *)(lVar1 + 0x4b8) == 0) {
    return 0;
  }
  uVar2 = 0;
  if (*(int *)(*(longlong *)(lVar1 + 0x4b8) + 8) != 0) {
    uVar2 = func_0x00010006fac0(lVar1 + 0x498,0);
    FUN_10013bf70(*(longlong *)(lVar1 + 0x4b8) + 0x40,lVar1 + 0x498,uVar2);
  }
  return uVar2;
}

