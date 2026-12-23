// requested: get_first_seg
// resolved: get_first_seg @ 100084370


undefined8 get_first_seg(void)

{
  longlong lVar1;
  undefined8 uVar2;
  
                    /* 0x84370  617  get_first_seg */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  if (*(longlong *)(lVar1 + 0x558) == 0) {
    return 0;
  }
  uVar2 = 0;
  if (*(int *)(*(longlong *)(lVar1 + 0x558) + 8) != 0) {
    uVar2 = func_0x00010006fac0(lVar1 + 0x538,0);
    FUN_10013bf70(*(longlong *)(lVar1 + 0x558) + 0x40,lVar1 + 0x538,uVar2);
  }
  return uVar2;
}

