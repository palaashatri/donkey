// requested: get_nlist_ea
// resolved: get_nlist_ea @ 10014db90


undefined8 get_nlist_ea(ulonglong param_1)

{
  longlong lVar1;
  
                    /* 0x14db90  717  get_nlist_ea */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x6a0);
  FUN_10014c2c0(lVar1);
  if (param_1 < (ulonglong)(*(longlong *)(lVar1 + 0x2a8) - *(longlong *)(lVar1 + 0x2a0) >> 2)) {
    return *(undefined8 *)
            (*(longlong *)(lVar1 + 0x70) +
            (ulonglong)*(uint *)(*(longlong *)(lVar1 + 0x2a0) + param_1 * 4) * 8);
  }
  return 0xffffffffffffffff;
}

