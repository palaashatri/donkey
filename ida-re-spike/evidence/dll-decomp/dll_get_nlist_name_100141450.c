// requested: get_nlist_name
// resolved: get_nlist_name @ 100141450


longlong get_nlist_name(ulonglong param_1)

{
  longlong lVar1;
  
                    /* 0x141450  719  get_nlist_name */
  lVar1 = *(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x6a0);
  FUN_10014c2c0(lVar1);
  if (param_1 < (ulonglong)(*(longlong *)(lVar1 + 0x2a8) - *(longlong *)(lVar1 + 0x2a0) >> 2)) {
    return *(longlong *)
            (*(longlong *)(lVar1 + 0xd0) +
            (ulonglong)
            *(uint *)(*(longlong *)(lVar1 + 0xf0) +
                     (ulonglong)*(uint *)(*(longlong *)(lVar1 + 0x2a0) + param_1 * 4) * 4) * 8) +
           *(longlong *)(lVar1 + 0xa0);
  }
  return 0;
}

